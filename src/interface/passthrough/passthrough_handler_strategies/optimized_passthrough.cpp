#include "src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_all_neighbours.h"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <mercury_config.h>
#include <mercury_types.h>
#include <unistd.h>
#define _UNIX03_SOURCE
#include <stdlib.h>

#include "src/interface/headers.h"
#include "src/interface/passthrough/passthrough_handler_strategies/optimized_passthrough.h"
#include "src/logging/logger.h"

#include "src/persistance_manager/persistance_manager.h"

OptimizedPassthrough::OptimizedPassthrough() {
    assert(getenv("CHECKPOINT_PATTERN"));
    this->pattern = getenv("CHECKPOINT_PATTERN");
}

OptimizedPassthrough::~OptimizedPassthrough() {}

int OptimizedPassthrough::close_fd(int fd) {
    WriteLock lock(this->mutex);
    return this->checkpoint_file_fd_set.erase(fd);
}

bool OptimizedPassthrough::persist_checkpoint_data(int fd, void* data, uint64_t size, ssize_t* bytes_writen) {

#ifdef DEBUG
    Log::log_message(LogLevel1, "Persistance request with size: [%d]", size);
#endif // DEBUG

#ifdef DEBUG
    Log::log_message(LogLevel1, "looking for fd: %d in set", fd);
#endif // DEBUG

    bool fd_is_checkpoint;

    const char* path;
    {
        ReadLock lock(this->mutex);
        fd_is_checkpoint = this->checkpoint_file_fd_set.find(fd) != this->checkpoint_file_fd_set.end();

#ifdef DEBUG
        Log::log_message(LogLevel2, "found fd: %d in set", fd);
#endif // DEBUG
        if (fd_is_checkpoint) {
            path = this->checkpoint_name_map.find(fd)->second;
        }
    }

    if (fd_is_checkpoint) {

        this->persistance_manager = new PersistanceManager();
        this->persistance_manager->setPersistanceStrategy(std::make_unique<PersistOnAllNeighbours>());

        *bytes_writen = this->PassthroughStrategy::persistance_manager->persist(
            path,
            data,
            size);

        return true;
    } else {
        return false;
    }
}

void OptimizedPassthrough::check_and_assign_checkpoint_fd(const char* path, const char* pattern, int& fd) {

#ifdef DEBUG
    Log::log_message(LogLevel2, "checking for checkpoint file: %s", path);
#endif // DEBUG

    if (strcmp(path, pattern) == 0) {

#ifdef DEBUG
        Log::log_message(LogLevel3, "found checkpoint");
        Log::log_message(LogLevel3, "inserting into fd: %d set", fd);
#endif // DEBUG
        {
            WriteLock lock(this->mutex);
            this->checkpoint_file_fd_set.insert(fd);
            this->checkpoint_name_map.insert({fd, path});
        }
    }
}
int OptimizedPassthrough::passthrough_open(const char* path, int flags) {

    int fd = ((libc_open_t)dlsym(RTLD_NEXT, "open"))(path, flags);

#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough open");
#endif // DEBUG

    // TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(path, this->pattern, fd);

    return fd;
}

int OptimizedPassthrough::passthrough_open_variadic(const char* path, int flags, mode_t mode) {
    int fd = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(path, flags, mode);

#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough open variadic");
#endif // DEBUG

    // TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(path, this->pattern, fd);

    return fd;
}

int OptimizedPassthrough::passthrough_open64(const char* path, int flags) {
    int fd = ((libc_open64_t)dlsym(RTLD_NEXT, "open64"))(path, flags);

    // TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(path, this->pattern, fd);

    return fd;
}

int OptimizedPassthrough::passthrough_open64_variadic(const char* path, int flags, mode_t mode) {
    int fd = ((libc_open64_variadic_t)dlsym(RTLD_NEXT, "open64"))(path, flags, mode);

    // TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(path, this->pattern, fd);

    return fd;
}

FILE* OptimizedPassthrough::passthrough_fopen(const char* pathname, const char* mode) {
    FILE* stream = ((libc_fopen_t)dlsym(RTLD_NEXT, "fopen"))(pathname, mode);

    if (stream == NULL) {
        return NULL;
    }

    int fd = fileno(stream);

    this->check_and_assign_checkpoint_fd(pathname, this->pattern, fd);

    return stream;
}

FILE* OptimizedPassthrough::passthrough_fopen64(const char* pathname, const char* mode) {

#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough fopen64");
#endif // DEBUG

    FILE* stream = ((libc_fopen64_t)dlsym(RTLD_NEXT, "fopen64"))(pathname, mode);

    if (stream == NULL) {
        return NULL;
    }

    int fd = fileno(stream);

    this->check_and_assign_checkpoint_fd(pathname, this->pattern, fd);

    return stream;
}

ssize_t OptimizedPassthrough::passthrough_write(int fd, const void* buf, size_t count) {

#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough write");
#endif // DEBUG

    //check for writes to stdin/out/err
    if (fd == 0 || fd == 1 || fd == 2){
        return ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);
    }

    ssize_t bytes_writen;

    bool persisted = this->persist_checkpoint_data(fd, (void*)buf, count, &bytes_writen);

    if (persisted) {
        return bytes_writen;
    } else {
        return ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);
    }
}

ssize_t OptimizedPassthrough::passthrough_writev(int fd, const struct iovec* iov, int iovcnt) {

#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough writev");
#endif // DEBUG

    //check for writes to stdin/out/err
    if (fd == 0 || fd == 1 || fd == 2){
        return ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);
    }

    // /*
    uint64_t size = 0;

    for (int i = 0; i < iovcnt; i++) {
        size += iov[i].iov_len;
    }

    #ifdef DEBUG
        Log::log_message(LogLevel2, "Allocating buffer of size: [%d]", size);
    #endif //DEBUG

    // buffer allocated on write operation will be released when rpc transfer is completed
    char* checkpoint_data = (char*)calloc(sizeof(char), size);

    assert(checkpoint_data != NULL);

    uint32_t offset = 0;

    for (int i = 0; i < iovcnt; i++) {
        memcpy(checkpoint_data + offset, iov[i].iov_base, iov[i].iov_len);
        offset += iov[i].iov_len;
    }

    ssize_t bytes_writen;

    // bool persisted = this->persist_checkpoint_data(fd, checkpoint_data, size, &bytes_writen);
    bool persisted = false;

    if (persisted) {
        return bytes_writen;
    } else {
        return ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);
    }
    //*/
        return ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);
}

int OptimizedPassthrough::passthrough_close(int fd) {
    int ret = ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd);

    this->close_fd(fd);

    return ret; // ret;
}

int OptimizedPassthrough::passthrough_fclose(FILE* stream) {
    int ret = ((libc_fclose_t)dlsym(RTLD_NEXT, "fclose"))(stream);

    this->close_fd(fileno(stream));

    return ret;
}
