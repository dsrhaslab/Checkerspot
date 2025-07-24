#include "src/checkpoint_info/checkpoint_info.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_self.h"
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <map>
#include <mercury_config.h>
#include <mercury_types.h>
#include <set>
#include <string>
#include <sys/types.h>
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

    this->checkpoint_file_fd_set = std::set<int>();
    this->checkpoint_info_map    = std::map<int, CheckpointInfo*>();
}

OptimizedPassthrough::~OptimizedPassthrough() {}

int OptimizedPassthrough::close_fd(int fd) {

    LOG(LogLevel2, "(OptimizedPassthrough) close_fd called")

    int number_of_removed_elements = 0;

    {
        WriteLock lock(this->mutex);

        LOG(LogLevel3, "(OptimizedPassthrough) erasing fd: %d from set", fd)

        number_of_removed_elements = this->checkpoint_file_fd_set.erase(fd);

        LOG(LogLevel3, "(OptimizedPassthrough) erased %d elements from checkpoint_file_fd_set", number_of_removed_elements)

        if (number_of_removed_elements > 0) {

            auto checkpoint_info_it = this->checkpoint_info_map.find(fd);

            if (checkpoint_info_it == this->checkpoint_info_map.end()) {

                LOG(LogLevel3, "(OptimizedPassthrough) fd not in checkpoint_info_map")

            } else {

                LOG(LogLevel3, "(OptimizedPassthrough) fd in checkpoint_info_map")

                CheckpointInfo* checkpoint_info = checkpoint_info_it->second;
                delete checkpoint_info;
            }

            this->checkpoint_info_map.erase(fd);
        }
    }

    if (number_of_removed_elements > 0) {
        this->persistance_manager->close_checkpoint_fd(fd);
    }

    return number_of_removed_elements;
}

CheckpointInfo* OptimizedPassthrough::check_and_return_checkpoint_info(int fd) {

    ReadLock lock(this->mutex);

    LOG(LogLevel2, "(OptimizedPassthrough) looking for fd: %d in set of size: %d", fd, this->checkpoint_file_fd_set.size())

    bool fd_is_checkpoint = this->checkpoint_file_fd_set.find(fd) != this->checkpoint_file_fd_set.end();

    if (fd_is_checkpoint) {

        LOG(LogLevel2, "(OptimizedPassthrough) found fd: %d in set", fd)

        return this->checkpoint_info_map.find(fd)->second;
    } else {

        LOG(LogLevel2, "(OptimizedPassthrough) did not find fd in set")

        return NULL;
    }
}

ssize_t OptimizedPassthrough::persist_checkpoint_data(
    CheckpointInfo* checkpoint_info,
    void*           data,
    size_t          size,
    int             original_fd) {

    LOG(LogLevel2, "(OptimizedPassthrough) Persistance request with size: [%d] from pid [%d] and path: %s", size, getpid(), checkpoint_info->path.c_str());

    return this->PassthroughStrategy::persistance_manager->persist(
        checkpoint_info,
        data,
        size,
        original_fd);
}

void OptimizedPassthrough::check_and_assign_checkpoint_fd(CheckpointInfo* checkpoint_info, int fd) {

    LOG(LogLevel2, "(OptimizedPassthrough) checking for checkpoint file: %s", checkpoint_info->path.c_str());

    if (strstr(checkpoint_info->path.c_str(), this->pattern)) {

        LOG(LogLevel3, "(OptimizedPassthrough) found checkpoint")
        LOG(LogLevel3, "(OptimizedPassthrough) inserting into fd: %d set", fd) {
            WriteLock lock(this->mutex);

            this->checkpoint_file_fd_set.insert(fd);
            this->checkpoint_info_map.insert({
                fd,
                checkpoint_info,
            });
        }
        LOG(LogLevel3, "(OptimizedPassthrough) checkpoint_file_fd_set size: [%d]", this->checkpoint_file_fd_set.size());

    }
#ifdef DEBUG
    else {
        Log::log_message(LogLevel2, "(OptimizedPassthrough) did not find checkpoint");
    }
#endif // DEBUG
}
int OptimizedPassthrough::passthrough_open(const char* path, int flags) {
    int fd = ((libc_open_t)dlsym(RTLD_NEXT, "open"))(path, flags);

    LOG(LogLevel1, "(OptimizedPassthrough) passthrough open")

    this->check_and_assign_checkpoint_fd(new CheckpointInfo(path, flags), fd);

    return fd;
}

int OptimizedPassthrough::passthrough_open_variadic(const char* path, int flags, mode_t mode) {
    int fd = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(path, flags, mode);

    LOG(LogLevel1, "(OptimizedPassthrough) passthrough open variadic")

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

    FILE* stream = ((libc_fopen64_t)dlsym(RTLD_NEXT, "fopen64"))(pathname, mode);

    if (stream == NULL) {
        return NULL;
    }

    int fd = fileno(stream);

    this->check_and_assign_checkpoint_fd(new CheckpointInfo(pathname, mode), fd);

    return stream;
}

ssize_t OptimizedPassthrough::passthrough_write(int fd, const void* buf, size_t count) {

    LOG(LogLevel1, "(OptimizedPassthrough) passthrough write with count [%zu]", count)

    CheckpointInfo* checkpoint_info = this->check_and_return_checkpoint_info(fd);

    if (checkpoint_info != NULL) {

        LOG(LogLevel3, "(OptimizedPassthrough) persisting data from write")

        ssize_t bytes_writen = this->persist_checkpoint_data(checkpoint_info, (void*)buf, count, fd);

#ifdef DO_NATIVE_OPERATION
        ssize_t bytes_writen_native = ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);

        LOG(LogLevel3, "persisted: %zd == native: %zd", bytes_writen, bytes_writen_native)
#endif

        return bytes_writen;
    } else {
        LOG(LogLevel3, "(OptimizedPassthrough) natively writing buffer with fd: %d, pointer: %zu, and count: %d: ", fd, buf, count)
        return ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);
    }
}

ssize_t OptimizedPassthrough::passthrough_writev(int fd, const struct iovec* iov, int iovcnt) {

    LOG(LogLevel1, "(OptimizedPassthrough) passthrough writev")

    CheckpointInfo* checkpoint_info = this->check_and_return_checkpoint_info(fd);

    if (checkpoint_info != NULL) {

        LOG(LogLevel3, "(OptimizedPassthrough) persisting data from writev")

        ssize_t bytes_writen = 0;
        //
        // size_t total_size = 0;
        // for (int i = 0; i < iovcnt; i++) {
        //     total_size += iov[i].iov_len;
        // }
        //
        // char* checkpoint_data_buffer[total_size];
        //
        // size_t memory_offset = 0;
        // for (int i = 0; i < iovcnt; i++) {
        //     memcpy(checkpoint_data_buffer + memory_offset, (char*)iov[i].iov_base, iov[i].iov_len);
        //     memory_offset += iov[i].iov_len;
        // }
        //
        // bytes_writen = this->persist_checkpoint_data(checkpoint_info, checkpoint_data_buffer, total_size, fd);

        for (int i = 0; i < iovcnt; i++) {
            bytes_writen += this->persist_checkpoint_data(checkpoint_info, iov[i].iov_base, iov[i].iov_len, fd);
        }

#ifdef DO_NATIVE_OPERATION
        ssize_t bytes_writen_native = ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);

        LOG(LogLevel3, "(OptimizedPassthrough) persisted: %zd == native: %zd", bytes_writen, bytes_writen_native)

#endif // !DEBUG

        return bytes_writen;
    } else {
        LOG(LogLevel3, "(OptimizedPassthrough) natively writing buffer with fd: %d: ", fd)
        return ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);
    }
}

int OptimizedPassthrough::passthrough_close(int fd) {

    this->close_fd(fd);

    return ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd);
}

int OptimizedPassthrough::passthrough_fclose(FILE* stream) {

    this->close_fd(fileno(stream));

    return ((libc_fclose_t)dlsym(RTLD_NEXT, "fclose"))(stream);
}
