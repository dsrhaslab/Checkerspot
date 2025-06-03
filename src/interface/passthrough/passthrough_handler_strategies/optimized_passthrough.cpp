#include "src/checkpoint_info/checkpoint_info.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_next_neighbour.h"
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
    this->checkpoint_info_map    = new std::map<int, CheckpointInfo*>();
}

OptimizedPassthrough::~OptimizedPassthrough() {}

int OptimizedPassthrough::close_fd(int fd) {

#ifdef DEBUG
    Log::log_message(LogLevel2, "close_fd called");
#endif // DEBUG

    int number_of_removed_elements;

    const char* path;

    {
        WriteLock lock(this->mutex);

        number_of_removed_elements = this->checkpoint_file_fd_set->erase(fd);

#ifdef DEBUG
        Log::log_message(LogLevel3, "erased %d elements from checkpoint_file_fd_set", number_of_removed_elements);
#endif // DEBUG

        if (number_of_removed_elements > 0) {

#ifdef DEBUG
            Log::log_message(LogLevel3, "removed more than zero elements");
#endif // DEBUG

            CheckpointInfo* checkpoint_info = this->checkpoint_info_map->find(fd)->second;
            path                            = checkpoint_info->path;

            delete checkpoint_info;
            this->checkpoint_info_map->erase(fd);
        }
    }

    if (number_of_removed_elements > 0) {
        this->persistance_manager->close_checkpoint_fd(fd);
    }

    return number_of_removed_elements;
}

CheckpointInfo* OptimizedPassthrough::check_and_return_checkpoint_info(int fd) {

#ifdef DEBUG
    Log::log_message(LogLevel2, "looking for fd: %d in set", fd);
#endif // DEBUG
    ReadLock lock(this->mutex);

    bool fd_is_checkpoint = this->checkpoint_file_fd_set->find(fd) != this->checkpoint_file_fd_set->end();

    if (fd_is_checkpoint) {

#ifdef DEBUG
        Log::log_message(LogLevel2, "found fd: %d in set", fd);
#endif // DEBUG

        return this->checkpoint_info_map->find(fd)->second;
    }
#ifdef DEBUG
    else {
        Log::log_message(LogLevel2, "did not find fd in set");
    }
#endif // DEBUG
    return NULL;
}

ssize_t OptimizedPassthrough::persist_checkpoint_data(
    CheckpointInfo* checkpoint_info,
    void*           data,
    size_t          size,
    int             original_fd) {

#ifdef DEBUG
    Log::log_message(LogLevel1, "Persistance request with size: [%d] from pid [%d]", size, getpid());
#endif // DEBUG

#ifdef DEBUG
    Log::log_message(LogLevel1, "State of mercury_has_started: [%d]", mercury_has_started);
#endif // DEBUG

    return this->PassthroughStrategy::persistance_manager->persist(
        checkpoint_info,
        data,
        size,
        original_fd);
}

void OptimizedPassthrough::check_and_assign_checkpoint_fd(CheckpointInfo* checkpoint_info, int fd) {

#ifdef DEBUG
    Log::log_message(LogLevel2, "checking for checkpoint file: %s", checkpoint_info->path);
#endif // DEBUG

    if (strstr(checkpoint_info->path, this->pattern)) {

#ifdef DEBUG
        Log::log_message(LogLevel3, "found checkpoint");
        Log::log_message(LogLevel3, "inserting into fd: %d set", fd);
#endif // DEBUG
        {
            WriteLock lock(this->mutex);

#ifdef DEBUG
            Log::log_message(LogLevel3, "checkpoint_file_fd_set size: [%d]", this->checkpoint_file_fd_set->size());
#endif // DEBUG

            this->checkpoint_file_fd_set->insert(fd);
            this->checkpoint_info_map->insert({
                fd,
                checkpoint_info,
            });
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

    this->check_and_assign_checkpoint_fd(new CheckpointInfo(path, flags), fd);

    return fd;
}

int OptimizedPassthrough::passthrough_open_variadic(const char* path, int flags, mode_t mode) {
    int fd = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(path, flags, mode);

#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough open variadic");
#endif // DEBUG

    // TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(new CheckpointInfo(path, flags), fd);

    return fd;
}

int OptimizedPassthrough::passthrough_open64(const char* path, int flags) {
    int fd = ((libc_open64_t)dlsym(RTLD_NEXT, "open64"))(path, flags);

    this->check_and_assign_checkpoint_fd(new CheckpointInfo(path, flags), fd);

    return fd;
}

int OptimizedPassthrough::passthrough_open64_variadic(const char* path, int flags, mode_t mode) {
    int fd = ((libc_open64_variadic_t)dlsym(RTLD_NEXT, "open64"))(path, flags, mode);

    // TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(new CheckpointInfo(path, flags), fd);

    return fd;
}

FILE* OptimizedPassthrough::passthrough_fopen(const char* pathname, const char* mode) {
    FILE* stream = ((libc_fopen_t)dlsym(RTLD_NEXT, "fopen"))(pathname, mode);

    if (stream == NULL) {
        return NULL;
    }

    int fd = fileno(stream);

    this->check_and_assign_checkpoint_fd(new CheckpointInfo(pathname, mode), fd);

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

    this->check_and_assign_checkpoint_fd(new CheckpointInfo(pathname, mode), fd);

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

    CheckpointInfo* checkpoint_info = this->check_and_return_checkpoint_info(fd);

    if (checkpoint_info) {
        void* data = calloc(count, 1);

        memcpy(data, buf, count);

        bytes_writen = this->persist_checkpoint_data(checkpoint_info, data, count, fd);
        bytes_writen = ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);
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

    CheckpointInfo* checkpoint_info = this->check_and_return_checkpoint_info(fd);

    ssize_t bytes_writen = 0;

    if (checkpoint_info) {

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

        bytes_writen = this->persist_checkpoint_data(checkpoint_info, checkpoint_data, size, fd);
        // bytes_writen = ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);
        bytes_writen = ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, checkpoint_data, size);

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
