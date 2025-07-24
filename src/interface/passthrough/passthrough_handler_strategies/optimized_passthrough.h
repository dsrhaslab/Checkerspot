#include "src/checkpoint_info/checkpoint_info.h"
#include "src/interface/passthrough/passthrough_handler_strategy.h"

#include <cstdio>
#include <fcntl.h>
#include <map>
#include <mutex>
#include <set>
#include <shared_mutex>

#ifndef __OPTIMIZED_PASSTHROUGH__
#define __OPTIMIZED_PASSTHROUGH__

// https://stackoverflow.com/a/6450579
typedef std::shared_mutex      Lock;
typedef std::unique_lock<Lock> WriteLock; // C++ 11
typedef std::shared_lock<Lock> ReadLock;  // C++ 14

// singleton class to avoid issues with static initialization
class OptimizedPassthrough : public PassthroughStrategy {

  public:
    OptimizedPassthrough();
    ~OptimizedPassthrough();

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

    std::shared_mutex mutex;

  private:
    const char*                    pattern;
    std::set<int>                  checkpoint_file_fd_set;
    std::map<int, CheckpointInfo*> checkpoint_info_map;

    CheckpointInfo* check_and_return_checkpoint_info(int fd);
    void            check_and_assign_checkpoint_fd(CheckpointInfo* checkpoint_info, int fd);
    int             close_fd(int fd);
    ssize_t         persist_checkpoint_data(
                CheckpointInfo* checkpoint_info,
                void**          buffers,
                size_t*         sizes,
                int             buffer_count,
                int             original_fd);
};
#endif // __OPTIMIZED_PASSTHROUGH__
