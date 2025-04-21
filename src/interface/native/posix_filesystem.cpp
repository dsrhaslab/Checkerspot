//
// Created by dantas on 17/07/21.
//
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <sys/types.h>

#include "src/interface/passthrough/passthrough_handler.h"
#include "src/logging/logger.h"

Passthrough passthrough;

static __attribute__((constructor)) void init_method() {
#ifdef DEBUG
    Log::log_message(LogLevel1, "Constructor");
#endif // DEBUG
    passthrough.initialize();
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

extern "C" int open(const char* path, int flags, ...) {
    if (flags & O_CREAT) {
        va_list args;

        va_start(args, flags);
        mode_t mode = va_arg(args, int);
        va_end(args);

        return passthrough.passthrough_open_variadic(path, flags, mode);
    } else {
        return passthrough.passthrough_open(path, flags);
    }
}

extern "C" int open64(const char* path, int flags, ...) {
    if (flags & O_CREAT) {
        va_list args;

        va_start(args, flags);
        mode_t mode = va_arg(args, int);
        va_end(args);

        return passthrough.passthrough_open64_variadic(path, flags, mode);
    } else {
        return passthrough.passthrough_open64(path, flags);
    }
}

extern "C" FILE* fopen(const char* pathname, const char* mode) {
    return passthrough.passthrough_fopen(pathname, mode);
}

extern "C" FILE* fopen64(const char* pathname, const char* mode) {
    return passthrough.passthrough_fopen(pathname, mode);
}

extern "C" ssize_t write(int fd, const void* buf, size_t count) {
    return passthrough.passthrough_write(fd, buf, count);
}

extern "C" ssize_t writev(int fd, const struct iovec* iov, int iovcnt) {
    return passthrough.passthrough_writev(fd, iov, iovcnt);
}

// close call. (...)
extern "C" int close(int fd) {
    return passthrough.passthrough_close(fd);
}

extern "C" int fclose(FILE* stream) {
    return passthrough.passthrough_fclose(stream);
}
