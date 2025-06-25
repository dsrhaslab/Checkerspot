#include "src/checkpoint_info/checkpoint_info.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_self.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <map>
#include <mercury_config.h>
#include <mercury_types.h>
#include <set>
#include <string>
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

#ifdef DEBUG
    Log::log_message(LogLevel2, "(OptimizedPassthrough) close_fd called");
#endif // DEBUG

    int number_of_removed_elements = 0;

    {
        WriteLock lock(this->mutex);

#ifdef DEBUG
        Log::log_message(LogLevel3, "(OptimizedPassthrough) erasing fd: %d from set", fd);
#endif // DEBUG

        number_of_removed_elements = this->checkpoint_file_fd_set.erase(fd);

#ifdef DEBUG
        Log::log_message(LogLevel3, "(OptimizedPassthrough) erased %d elements from checkpoint_file_fd_set", number_of_removed_elements);
#endif // DEBUG

        if (number_of_removed_elements > 0) {

            auto checkpoint_info_it = this->checkpoint_info_map.find(fd);

            if (checkpoint_info_it == this->checkpoint_info_map.end()) {
#ifdef DEBUG
                Log::log_message(LogLevel3, "(OptimizedPassthrough) fd not in checkpoint_info_map");
#endif // DEBUG
            } else {
#ifdef DEBUG
                Log::log_message(LogLevel3, "(OptimizedPassthrough) fd in checkpoint_info_map");
#endif // DEBUG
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

#ifdef DEBUG
    Log::log_message(LogLevel2, "(OptimizedPassthrough) looking for fd: %d in set of size: %d", fd, this->checkpoint_file_fd_set.size());
#endif // DEBUG

    bool fd_is_checkpoint = this->checkpoint_file_fd_set.find(fd) != this->checkpoint_file_fd_set.end();

    if (fd_is_checkpoint) {

#ifdef DEBUG
        Log::log_message(LogLevel2, "(OptimizedPassthrough) found fd: %d in set", fd);
#endif // DEBUG

        return this->checkpoint_info_map.find(fd)->second;
    } else {

#ifdef DEBUG
        Log::log_message(LogLevel2, "(OptimizedPassthrough) did not find fd in set");
#endif // DEBUG

        return NULL;
    }
}

ssize_t OptimizedPassthrough::persist_checkpoint_data(
    CheckpointInfo* checkpoint_info,
    void*           data,
    size_t          size,
    int             original_fd) {

#ifdef DEBUG
    Log::log_message(LogLevel2, "(OptimizedPassthrough) Persistance request with size: [%d] from pid [%d] and path: %s", size, getpid(), checkpoint_info->path.c_str());
#endif // DEBUG

    return this->PassthroughStrategy::persistance_manager->persist(
        checkpoint_info,
        data,
        size,
        original_fd);
}

void OptimizedPassthrough::check_and_assign_checkpoint_fd(CheckpointInfo* checkpoint_info, int fd) {

#ifdef DEBUG
    Log::log_message(LogLevel2, "(OptimizedPassthrough) checking for checkpoint file: %s", checkpoint_info->path.c_str());
#endif // DEBUG

    if (strstr(checkpoint_info->path.c_str(), this->pattern)) {

#ifdef DEBUG
        Log::log_message(LogLevel3, "(OptimizedPassthrough) found checkpoint");
        Log::log_message(LogLevel3, "(OptimizedPassthrough) inserting into fd: %d set", fd);
#endif // DEBUG
        {
            WriteLock lock(this->mutex);

            this->checkpoint_file_fd_set.insert(fd);
            this->checkpoint_info_map.insert({
                fd,
                checkpoint_info,
            });
        }
#ifdef DEBUG
        Log::log_message(LogLevel3, "(OptimizedPassthrough) checkpoint_file_fd_set size: [%d]", this->checkpoint_file_fd_set.size());
#endif // DEBUG

    }
#ifdef DEBUG
    else {
        Log::log_message(LogLevel2, "(OptimizedPassthrough) did not find checkpoint");
    }
#endif // DEBUG
}
int OptimizedPassthrough::passthrough_open(const char* path, int flags) {
    int fd = ((libc_open_t)dlsym(RTLD_NEXT, "open"))(path, flags);

#ifdef DEBUG
    Log::log_message(LogLevel1, "(OptimizedPassthrough) passthrough open");
#endif // DEBUG

    this->check_and_assign_checkpoint_fd(new CheckpointInfo(path, flags), fd);

    return fd;
}

int OptimizedPassthrough::passthrough_open_variadic(const char* path, int flags, mode_t mode) {
    int fd = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(path, flags, mode);

#ifdef DEBUG
    Log::log_message(LogLevel1, "(OptimizedPassthrough) passthrough open variadic");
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
    Log::log_message(LogLevel1, "(OptimizedPassthrough) passthrough write with count [%zu]", count);
#endif // DEBUG

    // check for writes to stdin/out/err
    if (fd == 0 || fd == 1 || fd == 2) {
        return ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);
    }

    CheckpointInfo* checkpoint_info = this->check_and_return_checkpoint_info(fd);

    if (checkpoint_info != NULL) {

#ifdef DEBUG
        Log::log_message(LogLevel3, "(OptimizedPassthrough) persisting data from write");
#endif // DEBUG

        ssize_t per = this->persist_checkpoint_data(checkpoint_info, (void*)buf, count, fd);
        // ssize_t per_ = ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);
        /*

        #ifdef DEBUG
            Log::log_message(LogLevel3, "per: %zd == per_: %zd", per, per_);
        #endif //DEBUG
        //*/

        return per;
    } else {
#ifdef DEBUG
        Log::log_message(LogLevel3, "(OptimizedPassthrough) writing buffer with fd: %d, pointer: %zu, and count: %d: ", fd, buf, count);
#endif // DEBUG
        return ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);
    }
}

ssize_t OptimizedPassthrough::passthrough_writev(int fd, const struct iovec* iov, int iovcnt) {

#ifdef DEBUG
    Log::log_message(LogLevel1, "(OptimizedPassthrough) passthrough writev");
#endif // DEBUG

    // check for writes to stdin/out/err
    if (fd == 0 || fd == 1 || fd == 2) {
        return ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);
    }

    CheckpointInfo* checkpoint_info = this->check_and_return_checkpoint_info(fd);

    if (checkpoint_info != NULL) {

#ifdef DEBUG
        Log::log_message(LogLevel3, "(OptimizedPassthrough) persisting data from writev");
#endif // DEBUG

        ssize_t per = 0;
        for (int i = 0; i < iovcnt; i++) {
            // per += this->persist_checkpoint_data(checkpoint_info, iov[i].iov_base, iov[i].iov_len, fd);
        }

        ssize_t per_ = ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);
        /*

#ifdef DEBUG
        Log::log_message(LogLevel3, "(OptimizedPassthrough) per: %zd == per_: %zd", per, per_);
#endif // DEBUG
        //*/

        return per;
    } else {
        return ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);
    }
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
