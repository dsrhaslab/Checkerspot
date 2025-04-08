//
// Created by dantas on 17/07/21.
//
#include <cstdarg>
#include <cstring>
#include <fcntl.h>
#include <sys/types.h>
#include <cstdio>

#include "src/interface/passthrough/passthrough_handler.cpp"

Passthrough passthrough;

int open(const char* path, int flags, ...) {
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

int open64(const char* path, int flags, ...) {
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

ssize_t write(int fd, const void* buf, size_t count){
    return passthrough.passthrough_write(fd, buf, count);
}

ssize_t writev(int fd, const struct iovec *iov, int iovcnt){
    return passthrough.passthrough_writev(fd, iov, iovcnt);
}


// close call. (...)
int close(int fd) { 
    return passthrough.passthrough_close(fd); 
}

int fclose(FILE *stream) { 
    return passthrough.passthrough_fclose(stream);
}




