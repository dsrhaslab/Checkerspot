#include "src/persistance_manager/persistance_manager.h"
#include <cstdio>
#include <fcntl.h>
#include <set>

class Passthrough{

public:

    Passthrough();
    Passthrough(Passthrough &&) = default;
    Passthrough(const Passthrough &) = default;
    Passthrough &operator=(Passthrough &&) = default;
    Passthrough &operator=(const Passthrough &) = default;
    ~Passthrough();

    int passthrough_open(const char* path, int flags);
    int passthrough_open_variadic(const char* path, int flags, mode_t mode);
    int passthrough_open64(const char* path, int flags);
    int passthrough_open64_variadic(const char* path, int flags, mode_t mode);
    FILE* passthrough_fopen(const char* pathname, const char* mode);
    FILE* passthrough_fopen64(const char* pathname, const char* mode);

    ssize_t passthrough_write(int fd, const void *buf, size_t count);
    ssize_t passthrough_writev(int fd, const struct iovec *iov, int iovcnt);

    int passthrough_close(int fd);
    int passthrough_fclose(FILE* stream);

private:

    char pattern[11] = "checkpoint";
    std::set<int> checkpoint_file_fds;
    PersistanceManager* persistance_manager;

    void check_and_assign_checkpoint_fd(const char* path, const char* pattern, int& fd);
    int close_fd(int fd);
    
};


