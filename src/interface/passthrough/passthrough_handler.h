#include "src/persistance_manager/persistance_manager.h"
#include <cstdio>
#include <fcntl.h>
#include <map>
#include <mutex>
#include <set>
#include <shared_mutex>

// https://stackoverflow.com/a/6450579
typedef std::shared_mutex      Lock;
typedef std::unique_lock<Lock> WriteLock; // C++ 11
typedef std::shared_lock<Lock> ReadLock;  // C++ 14

class Passthrough {

  public:
    Passthrough();
    ~Passthrough();

    void initialize();

    int   passthrough_open(const char* path, int flags);
    int   passthrough_open_variadic(const char* path, int flags, mode_t mode);
    int   passthrough_open64(const char* path, int flags);
    int   passthrough_open64_variadic(const char* path, int flags, mode_t mode);
    FILE* passthrough_fopen(const char* pathname, const char* mode);
    FILE* passthrough_fopen64(const char* pathname, const char* mode);

    ssize_t passthrough_write(int fd, const void* buf, size_t count);
    ssize_t passthrough_writev(int fd, const struct iovec* iov, int iovcnt);

    int passthrough_close(int fd);
    int passthrough_fclose(FILE* stream);

    std::shared_mutex mutex;


  private:
    char                       pattern[11] = "checkpoint";
    std::set<int>              checkpoint_file_fds;
    PersistanceManager*        persistance_manager;
    std::map<int, const char*> checkpoint_name_map;

    void    check_and_assign_checkpoint_fd(const char* path, const char* pattern, int& fd);
    int     close_fd(int fd);
    ssize_t persist_checkpoint_data(int fd, const struct iovec* iov, int iovcnt);
};
