

#include "persist_on_self.h"
#include "src/logging/logger.h"
#include "src/mercury/persistance_RPC.h"
#include "src/storage_hierarchy/storage_hierarchy.h"

#include <sys/types.h>
#include <vector>

int PersistOnSelf::close_checkpoint_fd(
    CloseFDOnTargetRPC*   close_fd_on_target_RPC,
    std::vector<Worker*>& worker_vector,
    uint                  self_worker_index,
    int                   original_fd,
    int                   node_id) {

#ifdef DEBUG
    Log::log_message(LogLevel3, "(persist on self) close_checkpoint_fd");
#endif // DEBUG

    return StorageHierarchy::getInstance().close_checkpoint_fd(original_fd, node_id);
}

ssize_t PersistOnSelf::persist(
    PersistanceRPC*       persistance_RPC,
    std::vector<Worker*>& worker_vector,
    uint                  self_worker_index,
    CheckpointInfo*       checkpoint_info,
    void**                buffers,
    size_t*               sizes,
    int                   buffer_count,
    int                   original_fd,
    int                   node_id) {

    ssize_t bytes_writen;

    if (checkpoint_info->operation == FOPEN) {
        bytes_writen = StorageHierarchy::getInstance().store(
            buffers,
            sizes,
            buffer_count,
            original_fd,
            node_id,
            checkpoint_info->path.c_str(),
            checkpoint_info->mode.c_str());
    } else if (checkpoint_info->operation == OPEN) {
        bytes_writen = StorageHierarchy::getInstance().store(
            buffers,
            sizes,
            buffer_count,
            original_fd,
            node_id,
            checkpoint_info->path.c_str(),
            checkpoint_info->flags);
    }

    return bytes_writen;
}
