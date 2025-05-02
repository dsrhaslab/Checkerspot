#include "src/interface/headers.h"
#include <dlfcn.h>
#include "simple_passthrough.h"

SimplePassthrough::SimplePassthrough(){
}

SimplePassthrough::~SimplePassthrough(){
}

int SimplePassthrough::passthrough_open(const char* path, int flags){
    return ((libc_open_t)dlsym(RTLD_NEXT, "open"))(path, flags);
}

int SimplePassthrough::passthrough_open_variadic(const char* path, int flags, mode_t mode) {
    return ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(path, flags, mode);
}

int SimplePassthrough::passthrough_open64(const char* path, int flags) {
    return ((libc_open64_t)dlsym(RTLD_NEXT, "open64"))(path, flags);
}

int SimplePassthrough::passthrough_open64_variadic(const char* path, int flags, mode_t mode) {
    return ((libc_open64_variadic_t)dlsym(RTLD_NEXT, "open64"))(path, flags, mode);
}

FILE* SimplePassthrough::passthrough_fopen(const char* pathname, const char* mode) {
    return ((libc_fopen_t)dlsym(RTLD_NEXT, "fopen"))(pathname, mode);
}

FILE* SimplePassthrough::passthrough_fopen64(const char* pathname, const char* mode) {
    return ((libc_fopen64_t)dlsym(RTLD_NEXT, "fopen64"))(pathname, mode);
}

ssize_t SimplePassthrough::passthrough_write(int fd, const void* buf, size_t count) {
    return ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);
}

ssize_t SimplePassthrough::passthrough_writev(int fd, const struct iovec* iov, int iovcnt) {
    return ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);
}

int SimplePassthrough::passthrough_close(int fd) {
    return ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd);
}

int SimplePassthrough::passthrough_fclose(FILE* stream) {
    return ((libc_fclose_t)dlsym(RTLD_NEXT, "fclose"))(stream);
}
