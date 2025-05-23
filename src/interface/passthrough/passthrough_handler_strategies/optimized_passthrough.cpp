#include "src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_self.h"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <map>
#include <mercury_config.h>
#include <mercury_types.h>
#include <set>
#include <unistd.h>
#define _UNIX03_SOURCE
#include <stdlib.h>

#include "src/interface/headers.h"
#include "src/interface/passthrough/passthrough_handler_strategies/optimized_passthrough.h"
#include "src/logging/logger.h"

#include "src/persistance_manager/persistance_manager.h"

int mercury_has_started = 0;

OptimizedPassthrough::OptimizedPassthrough() {

    assert(getenv("CHECKPOINT_PATTERN"));
    this->pattern = getenv("CHECKPOINT_PATTERN");

    this->checkpoint_file_fd_set = new std::set<int>();
    this->checkpoint_name_map    = new std::map<int, const char*>();
}

OptimizedPassthrough::~OptimizedPassthrough() {}

int OptimizedPassthrough::close_fd(int fd) {
    WriteLock lock(this->mutex);
    return this->checkpoint_file_fd_set->erase(fd);
}

const char* OptimizedPassthrough::check_and_return_checkpoint_path(int fd, bool* fd_is_checkpoint) {

#ifdef DEBUG
    Log::log_message(LogLevel2, "looking for fd: %d in set", fd);
#endif // DEBUG

    const char* path;
    {
        ReadLock lock(this->mutex);

        *fd_is_checkpoint = this->checkpoint_file_fd_set->find(fd) != this->checkpoint_file_fd_set->end();

        if (*fd_is_checkpoint) {

#ifdef DEBUG
            Log::log_message(LogLevel2, "found fd: %d in set", fd);
#endif // DEBUG

            path = this->checkpoint_name_map->find(fd)->second;
        }
#ifdef DEBUG
        else {
            Log::log_message(LogLevel2, "did not find fd in set");
        }
#endif // DEBUG
    }

    return path;
}

ssize_t OptimizedPassthrough::persist_checkpoint_data(const char* path, void* data, size_t size) {

#ifdef DEBUG
    Log::log_message(LogLevel1, "Persistance request with size: [%d] from pid [%d]", size, getpid());
#endif // DEBUG

#ifdef DEBUG
    Log::log_message(LogLevel1, "State of mercury_has_started: [%d]", mercury_has_started);
#endif // DEBUG

    if (!mercury_has_started) {
        this->persistance_manager = new PersistanceManager();
        this->persistance_manager->setPersistanceStrategy(std::make_unique<PersistOnSelf>());
        mercury_has_started = 1;
    }

    return this->PassthroughStrategy::persistance_manager->persist(
        path,
        data,
        size);
}

void OptimizedPassthrough::check_and_assign_checkpoint_fd(const char* path, const char* pattern, int fd) {

#ifdef DEBUG
    Log::log_message(LogLevel2, "checking for checkpoint file: %s", path);
#endif // DEBUG

    if (strstr(path, pattern)) {

#ifdef DEBUG
        Log::log_message(LogLevel3, "found checkpoint");
        Log::log_message(LogLevel3, "inserting into fd: %d set", fd);
#endif // DEBUG
        {
            WriteLock lock(this->mutex);

#ifdef DEBUG
            Log::log_message(LogLevel3, "checkpoint_file_fd_set size: [%d]", this->checkpoint_file_fd_set->size());
#endif // DEBUG

            auto ret = this->checkpoint_file_fd_set->insert(fd);

#ifdef DEBUG
            Log::log_message(LogLevel3, "checkpoint_file_fd_set size: [%d]", this->checkpoint_file_fd_set->size());
#endif // DEBUG
       // this->checkpoint_name_map.insert({fd, path});
        }
    }
#ifdef DEBUG
    else {
        Log::log_message(LogLevel2, "did not find checkpoint");
    }
#endif // DEBUG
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
    Log::log_message(LogLevel1, "passthrough write with count [%zu]", count);
#endif // DEBUG

    // check for writes to stdin/out/err
    if (fd == 0 || fd == 1 || fd == 2) {
        return ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);
    }

    ssize_t bytes_writen;

    bool        fd_is_checkpoint;
    const char* path = this->check_and_return_checkpoint_path(fd, &fd_is_checkpoint);

    if (fd_is_checkpoint) {
        void* data = calloc(count, 1);

        memcpy(data, buf, count);

        bytes_writen = this->persist_checkpoint_data(path, data, count);
    } else {
        bytes_writen = ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);
    }

    return bytes_writen;
}

ssize_t OptimizedPassthrough::passthrough_writev(int fd, const struct iovec* iov, int iovcnt) {

#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough writev");
#endif // DEBUG

    // check for writes to stdin/out/err
    if (fd == 0 || fd == 1 || fd == 2) {
        return ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);
    }

    bool        fd_is_checkpoint;
    const char* path = this->check_and_return_checkpoint_path(fd, &fd_is_checkpoint);

    ssize_t bytes_writen = 0;

    if (fd_is_checkpoint) {

        // /*
        uint64_t size = 0;

        for (int i = 0; i < iovcnt; i++) {
            size += iov[i].iov_len;
        }

#ifdef DEBUG
        Log::log_message(LogLevel2, "Allocating buffer of size: [%d]", size);
#endif // DEBUG

        // buffer allocated on write operation will be released when rpc transfer is completed
        char* checkpoint_data = (char*)calloc(sizeof(char), size);

        assert(checkpoint_data != NULL);

        uint32_t offset = 0;

        for (int i = 0; i < iovcnt; i++) {
            memcpy(checkpoint_data + offset, iov[i].iov_base, iov[i].iov_len);
            offset += iov[i].iov_len;
        }

        bytes_writen = this->persist_checkpoint_data(path, checkpoint_data, size);
        // bytes_writen = ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);

        // free(checkpoint_data);
    } else {
        bytes_writen = ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);
    }

    return bytes_writen;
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
