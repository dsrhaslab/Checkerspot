#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <sys/types.h>
#include <tuple>

#include "src/checkpoint_info/checkpoint_info.h"

// https://stackoverflow.com/a/6450579
// typedef std::shared_mutex      Lock;
// typedef std::unique_lock<Lock> WriteLock; // C++ 11
// typedef std::shared_lock<Lock> ReadLock;  // C++ 14

extern int total_workers;

struct checkpoint_info {
    size_t total_size;
    int    shard_id;
    int    node_id;
};

class StorageHierarchy {

  public:
    // std::shared_mutex mutex;

    static StorageHierarchy& getInstance();

    ~StorageHierarchy();

    ssize_t store(
        void**        buffers,
        size_t*       sizes,
        int           buffer_count,
        int           original_fd,
        int           node_id,
        const char*   original_path,
        int           flags,
        const char*   mode,
        OperationType optype,
        int           shard_id = -1);

    int close_checkpoint_fd(int original_fd, const std::string& path);

  private:
    StorageHierarchy();

    // associates pair {original_fd, node_id} with fd of checkpoint file on target node
    // std::map<TargetCheckpointId, int, TargetCheckpointIdCompare> open_checkpoints_map;
    std::map<std::tuple<int, std::string>, int> open_checkpoints_map;

    // std::map<std::string, size_t> checkpoints;
    std::map<std::filesystem::path, struct checkpoint_info> checkpoints;

    int flush_checkpoints_separate();
    int flush_checkpoints_bulk();

    ssize_t store(
        void**      buffers,
        size_t*     sizes,
        int         buffer_count,
        int         original_fd,
        int         node_id,
        const char* original_path,
        const char* mode,
        int         shard_id);
    ssize_t store(
        void**      buffers,
        size_t*     sizes,
        int         buffer_count,
        int         original_fd,
        int         node_id,
        const char* original_path,
        int         flags,
        int         shard_id);

    ssize_t save_data(
        void**             buffers,
        size_t*            sizes,
        int                buffer_count,
        int                node_local_fd,
        const std::string& path);
    std::filesystem::path get_checkpoint_local_disk_path(const char* original_path);

    StorageHierarchy(const StorageHierarchy&) = delete;
    void operator=(const StorageHierarchy&)   = delete;
};
