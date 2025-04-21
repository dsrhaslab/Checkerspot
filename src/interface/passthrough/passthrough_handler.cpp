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

Passthrough::Passthrough() {}

Passthrough::~Passthrough() {}

void Passthrough::initialize(){

    this->persistance_manager = new PersistanceManager();

    this->persistance_manager->storage_server_start();
    this->persistance_manager->initialize_workers();
    this->persistance_manager->setPersistanceStrategy(std::make_unique<PersistOnAllNeighbours>());
}

void Passthrough::check_and_assign_checkpoint_fd(const char* path, const char* pattern, int& fd) {

#ifdef DEBUG
    Log::log_message(LogLevel2, "checking for checkpoint file");
#endif // DEBUG

    if (strcmp(path, pattern) == 0) {

#ifdef DEBUG
        Log::log_message(LogLevel3, "found checkpoint");
        Log::log_message(LogLevel3, "inserting into fd: %d set", fd);
#endif // DEBUG
        {
            WriteLock lock(this->mutex);
            this->checkpoint_file_fds.insert(fd);
            this->checkpoint_name_map.insert({fd, path});
        }
    }
}

int Passthrough::close_fd(int fd) {
    return this->checkpoint_file_fds.erase(fd);
}

ssize_t Passthrough::persist_checkpoint_data(int fd, const struct iovec* iov, int iovcnt){

    #ifdef DEBUG
        Log::log_message(LogLevel1, "looking for fd: %d in set", fd);
    #endif //DEBUG 

    if(this->checkpoint_file_fds.find(fd) != this->checkpoint_file_fds.end()){
        #ifdef DEBUG
            Log::log_message(LogLevel2, "found fd: %d in set", fd);
        #endif //DEBUG 
        const char* path;
        {
            ReadLock lock(this->mutex);
            path = this->checkpoint_name_map.find(fd)->second;
        }
        this->persistance_manager->persist(iov, iovcnt, path);
    }
    #ifdef DEBUG
    else Log::log_message(LogLevel2, "did not find fd: %d in set", fd);
    #endif //DEBUG 
    return 0; //TODO return correct value
}


int Passthrough::passthrough_open(const char* path, int flags) {

    int fd = ((libc_open_t)dlsym(RTLD_NEXT, "open"))(path, flags);

#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough open");
#endif // DEBUG

    // TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(path, this->pattern, fd);

    return fd;
}

int Passthrough::passthrough_open_variadic(const char* path, int flags, mode_t mode) {
    int fd = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(path, flags, mode);

#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough open variadic");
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
    Log::log_message(LogLevel1, "passthrough write");
#endif // DEBUG

    // TODO implement persistence
    // this->persist_checkpoint_data(fd, iov, iovcnt);

    return size;
}

ssize_t Passthrough::passthrough_writev(int fd, const struct iovec* iov, int iovcnt) {
    int size = ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);

#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough writev");
#endif // DEBUG

    // TODO implement persistence
    this->persist_checkpoint_data(fd, iov, iovcnt);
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
