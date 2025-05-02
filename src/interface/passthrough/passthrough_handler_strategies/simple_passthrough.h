#include "src/interface/passthrough/passthrough_handler_strategy.h"
#include <cstdio>
#include <sys/types.h>
#define _UNIX03_SOURCE


class SimplePassthrough: public PassthroughStrategy{
public:

    SimplePassthrough();
    ~SimplePassthrough();

    int   passthrough_open(const char* path, int flags) override;
    int   passthrough_open_variadic(const char* path, int flags, mode_t mode) override;
    int   passthrough_open64(const char* path, int flags) override;
    int   passthrough_open64_variadic(const char* path, int flags, mode_t mode) override;
    FILE* passthrough_fopen(const char* pathname, const char* mode) override;
    FILE* passthrough_fopen64(const char* pathname, const char* mode) override;

    ssize_t passthrough_write(int fd, const void* buf, size_t count) override;
    ssize_t passthrough_writev(int fd, const struct iovec* iov, int iovcnt) override;

    int passthrough_close(int fd) override;
    int passthrough_fclose(FILE* stream) override;
};
