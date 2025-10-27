

#include "persist_on_self.h"
#include "src/logging/logger.h"
#include "src/mercury/persistance_RPC.h"
#include "src/storage_hierarchy/storage_hierarchy.h"

#include <sys/types.h>
#include <vector>

int PersistOnSelf::close_checkpoint_fd(
    CloseFDOnTargetRPC*   close_fd_on_target_RPC,
    std::vector<Worker*>& worker_vector,
    int                   original_fd,
    int                   node_id,
    std::string&          path) {

#ifdef DEBUG
    Log::log_message(LogLevel3, "(persist on self) close_checkpoint_fd");
#endif // DEBUG

    return StorageHierarchy::getInstance().close_checkpoint_fd(original_fd, path.c_str());
}

ssize_t PersistOnSelf::persist(
    PersistanceRPC*       persistance_RPC,
    std::vector<Worker*>& worker_vector,
    CheckpointInfo*       checkpoint_info,
    void**                buffers,
    size_t*               sizes,
    int                   buffer_count,
    int                   original_fd,
    int                   node_id) {

    ssize_t bytes_writen;

    //shard id set to 0 to ensure flushing
    bytes_writen = StorageHierarchy::getInstance().store(
        buffers,
        sizes,
        buffer_count,
        original_fd,
        node_id,
        checkpoint_info->path.c_str(),
        checkpoint_info->flags,
        checkpoint_info->mode.c_str(),
        checkpoint_info->operation,
        0);

    return bytes_writen;
}
