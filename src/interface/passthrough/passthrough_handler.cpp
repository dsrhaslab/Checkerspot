#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <memory>
#include <unistd.h>

#include "src/interface/headers.h"
#include "src/interface/passthrough/passthrough_handler.h"
#include "src/logging/logger.h"
#include "src/persistance_manager/persistance_manager.h"
#include "src/persistance_manager/persistance_stratagies/persist_on_all_neighbours/persist_on_all_neighbours.h"

Passthrough::Passthrough() {
    this->persistance_manager = new PersistanceManager();

    this->persistance_manager->storage_server_start();
    this->persistance_manager->initialize_workers();
    this->persistance_manager->setPersistanceStrategy(std::make_unique<PersistOnAllNeighbours>());

#ifdef DEBUG
    Log::log_message("setting persistance strategy", LogLevel1);
#endif // DEBUG
}

Passthrough::~Passthrough() {
}

void Passthrough::check_and_assign_checkpoint_fd(const char* path, const char* pattern, int& fd) {

#ifdef DEBUG
    Log::log_message("checking for checkpoint file", LogLevel2);
#endif // DEBUG

    if (strcmp(path, pattern) == 0) {

#ifdef DEBUG
        Log::log_message("found checkpoint", LogLevel3);
        Log::log_message("inserting into fd set", LogLevel3);
#endif // DEBUG

        this->checkpoint_file_fds.insert(fd);
    }
}

int Passthrough::close_fd(int fd) {
    return this->checkpoint_file_fds.erase(fd);
}

int Passthrough::passthrough_open(const char* path, int flags) {

    int fd = ((libc_open_t)dlsym(RTLD_NEXT, "open"))(path, flags);

#ifdef DEBUG
    Log::log_message("passthrough open", LogLevel1);
#endif // DEBUG

    // TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(path, this->pattern, fd);

    return fd;
}

int Passthrough::passthrough_open_variadic(const char* path, int flags, mode_t mode) {
    int fd = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(path, flags, mode);

#ifdef DEBUG
    Log::log_message("passthrough open variadic", LogLevel1);
#endif // DEBUG

    // TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(path, this->pattern, fd);

    return fd;
}

int Passthrough::passthrough_open64(const char* path, int flags) {
    int fd = ((libc_open64_t)dlsym(RTLD_NEXT, "open64"))(path, flags);

    // TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(path, this->pattern, fd);

    return fd;
}

int Passthrough::passthrough_open64_variadic(const char* path, int flags, mode_t mode) {
    int fd = ((libc_open64_variadic_t)dlsym(RTLD_NEXT, "open64"))(path, flags, mode);

    // TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(path, this->pattern, fd);

    return fd;
}

FILE* Passthrough::passthrough_fopen(const char* pathname, const char* mode) {
    FILE* stream = ((libc_fopen_t)dlsym(RTLD_NEXT, "fopen"))(pathname, mode);

    int fd = fileno(stream);

    this->check_and_assign_checkpoint_fd(pathname, this->pattern, fd);

    return stream;
}

FILE* Passthrough::passthrough_fopen64(const char* pathname, const char* mode) {
    FILE* stream = ((libc_fopen64_t)dlsym(RTLD_NEXT, "fopen64"))(pathname, mode);

    int fd = fileno(stream);

    this->check_and_assign_checkpoint_fd(pathname, this->pattern, fd);

    return stream;
}

ssize_t Passthrough::passthrough_write(int fd, const void* buf, size_t count) {
    int size = ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);

    #ifdef DEBUG
        Log::log_message("passthrough_write", LogLevel1);
    #endif //DEBUG 

    // TODO implement persistence

    return size;
}

ssize_t Passthrough::passthrough_writev(int fd, const struct iovec* iov, int iovcnt) {
    int size = ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);

#ifdef DEBUG
    Log::log_message("passthrough writev", LogLevel1);
#endif // DEBUG

    // TODO implement persistence
    this->persistance_manager->persist(iov, iovcnt);
    return size;
}

int Passthrough::passthrough_close(int fd) {
    int ret = ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd);

    this->close_fd(fd);

    return ret;
}

int Passthrough::passthrough_fclose(FILE* stream) {
    int ret = ((libc_fclose_t)dlsym(RTLD_NEXT, "fclose"))(stream);

    this->close_fd(fileno(stream));

    return ret;
}
