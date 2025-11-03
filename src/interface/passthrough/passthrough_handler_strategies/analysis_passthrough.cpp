#include "src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_self.h"
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <mercury_config.h>
#include <mercury_types.h>
#include <sys/types.h>
#include <unistd.h>

#define _UNIX03_SOURCE

#include <stdlib.h>

#include "src/interface/headers.h"
#include "src/interface/passthrough/passthrough_handler_strategies/analysis_passthrough.h"
#include "src/logging/logger.h"
#include "src/operation_counter/operation_counter.h"

AnalysisPassthrough::AnalysisPassthrough() {

    assert(getenv("CHECKPOINT_PATTERN"));
    this->pattern = getenv("CHECKPOINT_PATTERN");

    this->checkpoint_info_map = std::set<int>();
}

AnalysisPassthrough::~AnalysisPassthrough() {}

int AnalysisPassthrough::close_fd(int fd) {

    LOG(LogLevel2, "(AnalysisPassthrough) close_fd called")

    {
        WriteLock lock(this->mutex);

        if (this->checkpoint_info_map.find(fd) != this->checkpoint_info_map.end()) {
            this->checkpoint_info_map.erase(fd);
        }
    }

    return 0;
}

bool AnalysisPassthrough::check_checkpoint(int fd) {

    ReadLock lock(this->mutex);

    LOG(LogLevel2, "(AnalysisPassthrough) looking for fd: %d in set of size: %d", fd, this->checkpoint_info_map.size())

    return this->checkpoint_info_map.find(fd) != this->checkpoint_info_map.end();
}

void AnalysisPassthrough::check_and_assign_checkpoint_fd(const char* path, int fd) {

    if (strstr(path, this->pattern)) {

        LOG(LogLevel3, "(AnalysisPassthrough) found checkpoint")
        LOG(LogLevel3, "(AnalysisPassthrough) inserting into fd: %d set", fd)

        {
            WriteLock lock(this->mutex);

            this->checkpoint_info_map.insert(fd);
        }
        LOG(LogLevel3, "(AnalysisPassthrough) checkpoint_file_fd_set size: [%d]", this->checkpoint_info_map.size());

    }
#ifdef DEBUG
    else {
        Log::log_message(LogLevel2, "(AnalysisPassthrough) did not find checkpoint");
    }
#endif // DEBUG
}
int AnalysisPassthrough::passthrough_open(const char* path, int flags) {
    int fd = ((libc_open_t)dlsym(RTLD_NEXT, "open"))(path, flags);

    LOG(LogLevel1, "(AnalysisPassthrough) passthrough open")

    this->check_and_assign_checkpoint_fd(path, fd);

    return fd;
}

int AnalysisPassthrough::passthrough_open_variadic(const char* path, int flags, mode_t mode) {
    int fd = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(path, flags, mode);

    LOG(LogLevel1, "(AnalysisPassthrough) passthrough open variadic")

    // TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(path, fd);

    return fd;
}

int AnalysisPassthrough::passthrough_open64(const char* path, int flags) {
    int fd = ((libc_open64_t)dlsym(RTLD_NEXT, "open64"))(path, flags);

    this->check_and_assign_checkpoint_fd(path, fd);

    return fd;
}

int AnalysisPassthrough::passthrough_open64_variadic(const char* path, int flags, mode_t mode) {
    int fd = ((libc_open64_variadic_t)dlsym(RTLD_NEXT, "open64"))(path, flags, mode);

    // TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(path, fd);

    return fd;
}

FILE* AnalysisPassthrough::passthrough_fopen(const char* pathname, const char* mode) {
    FILE* stream = ((libc_fopen_t)dlsym(RTLD_NEXT, "fopen"))(pathname, mode);

    if (stream == NULL) {
        return NULL;
    }

    int fd = fileno(stream);

    this->check_and_assign_checkpoint_fd(pathname, fd);

    return stream;
}

FILE* AnalysisPassthrough::passthrough_fopen64(const char* pathname, const char* mode) {

    FILE* stream = ((libc_fopen64_t)dlsym(RTLD_NEXT, "fopen64"))(pathname, mode);

    if (stream == NULL) {
        return NULL;
    }

    int fd = fileno(stream);

    this->check_and_assign_checkpoint_fd(pathname, fd);

    return stream;
}

ssize_t AnalysisPassthrough::passthrough_write(int fd, const void* buf, size_t count) {

    LOG(LogLevel1, "(AnalysisPassthrough) passthrough write with count [%zu]", count)

    bool is_checkpoint = this->check_checkpoint(fd);

    if (is_checkpoint) {

        LOG(LogLevel3, "(AnalysisPassthrough) persisting data from write");

        ssize_t bytes_writen = ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);

        OperationCounter::getInstance().register_operation(PFS, bytes_writen);

        return bytes_writen;
    } else {
        LOG(LogLevel3, "(AnalysisPassthrough) natively writing buffer with fd: %d, pointer: %zu, and count: %d: ", fd, buf, count)
        return ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);
    }
}

ssize_t AnalysisPassthrough::passthrough_writev(int fd, const struct iovec* iov, int iovcnt) {

    LOG(LogLevel1, "(AnalysisPassthrough) passthrough writev")

    bool is_checkpoint = this->check_checkpoint(fd);

    if (is_checkpoint) {

        LOG(LogLevel3, "(AnalysisPassthrough) persisting data from writev")

        ssize_t bytes_writen = ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);

        OperationCounter::getInstance().register_operation(PFS, bytes_writen);

        return bytes_writen;
    } else {
        LOG(LogLevel3, "(AnalysisPassthrough) natively writing buffer with fd: %d: ", fd)
        return ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);
    }
}

int AnalysisPassthrough::passthrough_close(int fd) {

    this->close_fd(fd);

    return ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd);
}

int AnalysisPassthrough::passthrough_fclose(FILE* stream) {

    this->close_fd(fileno(stream));

    return ((libc_fclose_t)dlsym(RTLD_NEXT, "fclose"))(stream);
}
