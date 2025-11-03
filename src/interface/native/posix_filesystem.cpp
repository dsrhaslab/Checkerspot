//
// Created by dantas on 17/07/21.
//
#include "src/interface/native/posix_filesystem.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <fcntl.h>
#include <mercury_types.h>
#include <sys/types.h>
#include <unistd.h>

#include "src/interface/headers.h"
#include "src/interface/passthrough/passthrough_handler_strategies/optimized_passthrough.h"
#include "src/interface/passthrough/passthrough_handler_strategies/analysis_passthrough.h"
#include "src/interface/passthrough/passthrough_handler_strategy.h"
#include "src/logging/logger.h"
#include "src/storage_hierarchy/storage_hierarchy.h"

#include "src/interface/passthrough/passthrough_handler_strategies/simple_passthrough.h"

// PassthroughStrategy* passthrough = new SimplePassthrough();
// PassthroughStrategy* passthrough = new OptimizedPassthrough();
PassthroughStrategy* passthrough = new AnalysisPassthrough();

extern "C" {

static __attribute__((constructor)) void init_method() {
#ifdef DEBUG
    Log::log_message(LogLevel1, "Constructor");
#endif // DEBUG
}

/**
 * destroy_method: destructor of the PosixFileSystem.
 * This method will execute once the main process (main ()) has returned or
 * exit() is called.
 */
static __attribute__((destructor)) void destroy_method() {
#ifdef DEBUG
    Log::log_message(LogLevel1, "Destructor");
#endif // DEBUG
}

int open(const char* path, int flags, ...) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "open called");
#endif // DEBUG
    if (flags & O_CREAT) {
        va_list args;

        va_start(args, flags);
        mode_t mode = va_arg(args, int);
        va_end(args);

        if (!passthrough)
            return ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(path, flags, mode);

        return passthrough->passthrough_open_variadic(path, flags, mode);
    } else {

        if (!passthrough)
            return ((libc_open_t)dlsym(RTLD_NEXT, "open"))(path, flags);

        return passthrough->passthrough_open(path, flags);
    }
}

int open64(const char* path, int flags, ...) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "open64 called");
#endif // DEBUG
    if (flags & O_CREAT) {
        va_list args;

        va_start(args, flags);
        mode_t mode = va_arg(args, int);
        va_end(args);

        if (!passthrough)
            return ((libc_open64_variadic_t)dlsym(RTLD_NEXT, "open64"))(path, flags, mode);

        return passthrough->passthrough_open64_variadic(path, flags, mode);
    } else {

        if (!passthrough)
            return ((libc_open64_t)dlsym(RTLD_NEXT, "open64"))(path, flags);

        return passthrough->passthrough_open64(path, flags);
    }
}

FILE* fopen(const char* pathname, const char* mode) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "fopen called");
#endif // DEBUG
    if (!passthrough)
        return ((libc_fopen_t)dlsym(RTLD_NEXT, "fopen"))(pathname, mode);
    return passthrough->passthrough_fopen(pathname, mode);
}

FILE* fopen64(const char* pathname, const char* mode) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "fopen64 called");
#endif // DEBUG
    if (!passthrough)
        return ((libc_fopen64_t)dlsym(RTLD_NEXT, "fopen64"))(pathname, mode);
    return passthrough->passthrough_fopen(pathname, mode);
}

ssize_t write(int fd, const void* buf, size_t count) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "write called with count: [%zu]", count);
#endif // DEBUG
    if (!passthrough)
        return ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);
    // check for writes to stdin/out/err
    if (fd == 0 || fd == 1 || fd == 2) {
        return ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);
    }

    // return ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);
    return passthrough->passthrough_write(fd, buf, count);
}

ssize_t writev(int fd, const struct iovec* iov, int iovcnt) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "writev called");
#endif // DEBUG
    if (!passthrough)
        return ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);
    // check for writes to stdin/out/err
    if (fd == 0 || fd == 1 || fd == 2) {
        return ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);
    }
    // return ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);
    return passthrough->passthrough_writev(fd, iov, iovcnt);
}

// close call. (...)
int close(int fd) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "close called");
#endif // DEBUG
    if (!passthrough)
        return ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd);
    // return ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd);
    return passthrough->passthrough_close(fd);
}

int fclose(FILE* stream) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "fclose called");
#endif // DEBUG
    if (!passthrough)
        return ((libc_fclose_t)dlsym(RTLD_NEXT, "fclose"))(stream);
    // return ((libc_fclose_t)dlsym(RTLD_NEXT, "fclose"))(stream);
    return passthrough->passthrough_fclose(stream);
}
}
