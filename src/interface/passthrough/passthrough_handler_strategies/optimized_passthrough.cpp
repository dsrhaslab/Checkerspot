#include <cassert>
#include <cstdint>
#include <cstdio>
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
#include "src/persistance_manager/persistance_stratagies/persist_on_all_neighbours/persist_on_all_neighbours.h"

// Passthrough* Passthrough::passthrough_ = nullptr;
// std::mutex   Passthrough::singleton_mutex;
//
// Passthrough* Passthrough::GetInstance() {
// #ifdef DEBUG
//     Log::log_message(LogLevel1, "getting lock");
// #endif // DEBUG
//         // singleton_mutex.lock();
//         if (passthrough_ == nullptr) {
// #ifdef DEBUG
//             Log::log_message(LogLevel3, "Creating new Passthrough object");
// #endif // DEBUG
//             passthrough_ = new Passthrough();
//         }
//         // singleton_mutex.unlock();
// #ifdef DEBUG
//         Log::log_message(LogLevel1, "released lock");
// #endif // DEBUG
//         return passthrough_;
// }

OptimizedPassthrough::OptimizedPassthrough() {
}

OptimizedPassthrough::~OptimizedPassthrough() {}

int OptimizedPassthrough::close_fd(int fd) {
    return this->checkpoint_file_fds.erase(fd);
}

ssize_t OptimizedPassthrough::persist_checkpoint_data(int fd, void* data, uint64_t size) {

#ifdef DEBUG
    Log::log_message(LogLevel1, "Persistance request of data: {%s}", (char*)data);
#endif // DEBUG

#ifdef DEBUG
    Log::log_message(LogLevel1, "looking for fd: %d in set", fd);
#endif // DEBUG

    if (this->checkpoint_file_fds.find(fd) != this->checkpoint_file_fds.end()) {

#ifdef DEBUG
        Log::log_message(LogLevel2, "found fd: %d in set", fd);
#endif // DEBUG

        const char* path;
        {
            ReadLock lock(this->mutex);
            path = this->checkpoint_name_map.find(fd)->second;
        }
        this->PassthroughStrategy::persistance_manager->persist(path, data, size);
    }
#ifdef DEBUG
    else
        Log::log_message(LogLevel2, "did not find fd: %d in set", fd);
#endif        // DEBUG
    return 0; // TODO return correct value
}

void OptimizedPassthrough::check_and_assign_checkpoint_fd(const char* path, const char* pattern, int& fd) {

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
    printf("fopen not from mercury\n");
    FILE* stream = ((libc_fopen_t)dlsym(RTLD_NEXT, "fopen"))(pathname, mode);

    int fd = fileno(stream);

    this->check_and_assign_checkpoint_fd(pathname, this->pattern, fd);

    return stream;
}

FILE* OptimizedPassthrough::passthrough_fopen64(const char* pathname, const char* mode) {
    FILE* stream = ((libc_fopen64_t)dlsym(RTLD_NEXT, "fopen64"))(pathname, mode);

    int fd = fileno(stream);

    this->check_and_assign_checkpoint_fd(pathname, this->pattern, fd);

    return stream;
}

ssize_t OptimizedPassthrough::passthrough_write(int fd, const void* buf, size_t count) {
    int size = ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);

#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough write");
#endif // DEBUG

    // TODO implement persistence
    // this->persist_checkpoint_data(fd, iov, iovcnt);

    return size;
}

ssize_t OptimizedPassthrough::passthrough_writev(int fd, const struct iovec* iov, int iovcnt) {
    int ret = ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);

#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough writev");
#endif // DEBUG

    uint64_t size = 0;

    for (int i = 0; i < iovcnt; i++) {
        size += iov[i].iov_len;
    }

    // buffer allocated on write operation will be released when rpc transfer is completed
    char* checkpoint_data = (char*)calloc(sizeof(char), size);

    uint32_t offset = 0;

    for (int i = 0; i < iovcnt; i++) {
        memcpy(checkpoint_data + offset, iov[i].iov_base, iov->iov_len);
        offset += iov[i].iov_len;
    }

    // TODO implement persistence
    this->persist_checkpoint_data(fd, checkpoint_data, size);
    return ret;
}

int OptimizedPassthrough::passthrough_close(int fd) {
    // int ret = ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd);

    this->close_fd(fd);

    return 0; // ret;
}

int OptimizedPassthrough::passthrough_fclose(FILE* stream) {
    int ret = ((libc_fclose_t)dlsym(RTLD_NEXT, "fclose"))(stream);

    this->close_fd(fileno(stream));

    return ret;
}
