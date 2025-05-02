#ifndef __PASSTHROUGH_STRATEGY__
#define __PASSTHROUGH_STRATEGY__

#include "src/persistance_manager/persistance_manager.h"

class PassthroughStrategy {
public:
    PassthroughStrategy();

    void initialize();

    virtual ~PassthroughStrategy() = 0;

    virtual int   passthrough_open(const char* path, int flags) = 0;
    virtual int   passthrough_open_variadic(const char* path, int flags, mode_t mode) = 0;
    virtual int   passthrough_open64(const char* path, int flags) = 0;
    virtual int   passthrough_open64_variadic(const char* path, int flags, mode_t mode) = 0;
    virtual FILE* passthrough_fopen(const char* pathname, const char* mode) = 0;
    virtual FILE* passthrough_fopen64(const char* pathname, const char* mode) = 0;

    virtual ssize_t passthrough_write(int fd, const void* buf, size_t count) = 0;
    virtual ssize_t passthrough_writev(int fd, const struct iovec* iov, int iovcnt) = 0;

    virtual int passthrough_close(int fd) = 0;
    virtual int passthrough_fclose(FILE* stream) = 0;

    PersistanceManager*        persistance_manager;

private:
};

#endif // __PASSTHROUGH_STRATEGY__





