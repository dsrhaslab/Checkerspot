#include "src/interface/headers.h"
#include <dlfcn.h>
#include "simple_passthrough.h"
#include "src/logging/logger.h"

SimplePassthrough::SimplePassthrough(){
}

SimplePassthrough::~SimplePassthrough(){
}

int SimplePassthrough::passthrough_open(const char* path, int flags){
#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough_open");
#endif //DEBUG
    return ((libc_open_t)dlsym(RTLD_NEXT, "open"))(path, flags);
}

int SimplePassthrough::passthrough_open_variadic(const char* path, int flags, mode_t mode) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough_open_variadic");
#endif //DEBUG
    return ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(path, flags, mode);
}

int SimplePassthrough::passthrough_open64(const char* path, int flags) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough_open64");
#endif //DEBUG
    return ((libc_open64_t)dlsym(RTLD_NEXT, "open64"))(path, flags);
}

int SimplePassthrough::passthrough_open64_variadic(const char* path, int flags, mode_t mode) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough_open64_variadic");
#endif //DEBUG
    return ((libc_open64_variadic_t)dlsym(RTLD_NEXT, "open64"))(path, flags, mode);
}

FILE* SimplePassthrough::passthrough_fopen(const char* pathname, const char* mode) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough_fopen");
#endif //DEBUG
    return ((libc_fopen_t)dlsym(RTLD_NEXT, "fopen"))(pathname, mode);
}

FILE* SimplePassthrough::passthrough_fopen64(const char* pathname, const char* mode) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough_fopen64");
#endif //DEBUG
    return ((libc_fopen64_t)dlsym(RTLD_NEXT, "fopen64"))(pathname, mode);
}

ssize_t SimplePassthrough::passthrough_write(int fd, const void* buf, size_t count) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough_write");
#endif //DEBUG
    return ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd, buf, count);
}

ssize_t SimplePassthrough::passthrough_writev(int fd, const struct iovec* iov, int iovcnt) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough_writev");
#endif //DEBUG
    return ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(fd, iov, iovcnt);
}

int SimplePassthrough::passthrough_close(int fd) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough_close");
#endif //DEBUG
    return ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd);
}

int SimplePassthrough::passthrough_fclose(FILE* stream) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "passthrough_fclose");
#endif //DEBUG
    return ((libc_fclose_t)dlsym(RTLD_NEXT, "fclose"))(stream);
}
