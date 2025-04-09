#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <unistd.h>

#include "src/persistance_manager/persistance_manager.h"
#include "src/interface/passthrough/passthrough_handler.h"
#include "src/interface/headers.h"
#include "src/logging/logger.h"

Passthrough::Passthrough() {
    PersistanceManager p;

    p.launch_listener_thread();
}

Passthrough::~Passthrough() {
}

void Passthrough::check_and_assign_checkpoint_fd(const char* path, const char* pattern, int& fd){

#ifdef DEBUG
    Log::log_message("checking for checkpoint file", LogLevel1);
#endif // DEBUG

    if(strcmp(path, pattern) == 0){

#ifdef DEBUG
        Log::log_message("found checkpoint", LogLevel1);
#endif // DEBUG

        this->checkpoint_file_fd = fd;
    }
}

int Passthrough::passthrough_open(const char* path, int flags){

    int fd = ((libc_open_t)dlsym(RTLD_NEXT, "open")) (path, flags);

    //TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(path, "checkpoint", fd);

    return fd;
}

int Passthrough::passthrough_open_variadic(const char* path, int flags, mode_t mode){
    int fd = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open")) (path, flags, mode);

    #ifdef DEBUG
        Log::log_message("passthrough open variadic", LogLevel1);
    #endif //DEBUG 

    //TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(path, "checkpoint", fd);

    return fd;
}

int Passthrough::passthrough_open64(const char* path, int flags){
    int fd = ((libc_open64_t)dlsym(RTLD_NEXT, "open64")) (path, flags);

    //TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(path, "checkpoint", fd);

    return fd;
}

int Passthrough::passthrough_open64_variadic(const char* path, int flags, mode_t mode){
    int fd = ((libc_open64_variadic_t)dlsym(RTLD_NEXT, "open64")) (path, flags, mode);

    //TODO hardcoded pattern
    this->check_and_assign_checkpoint_fd(path, "checkpoint", fd);

    return fd;
}

ssize_t Passthrough::passthrough_write(int fd, const void *buf, size_t count){
    int size = ((libc_write_t)dlsym(RTLD_NEXT, "write")) (fd, buf, count);

    //TODO implement persistence

    return size;
}

ssize_t Passthrough::passthrough_writev(int fd, const struct iovec *iov, int iovcnt){
    int size = ((libc_writev_t)dlsym(RTLD_NEXT, "writev")) (fd, iov, iovcnt);

    //TODO implement persistence

    return size;
}

int Passthrough::passthrough_close(int fd){
    int ret = ((libc_close_t)dlsym(RTLD_NEXT, "close")) (fd);
    //TODO implement fd invalidation logic

    return ret;
}

int Passthrough::passthrough_fclose(FILE* stream){
    int ret = ((libc_fclose_t)dlsym(RTLD_NEXT, "fclose")) (stream);
    //TODO implement fd invalidation logic

    return ret;
}

