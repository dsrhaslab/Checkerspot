#include <arpa/inet.h>
#include <cstdlib>
#include <netinet/in.h>
#include <sys/types.h>

#include "persist_on_all_neighbours.h"
#include "src/checkpoint_info/checkpoint_info.h"
#include "src/logging/logger.h"
#include "src/mercury/close_fd_on_target_RPC.h"
#include "src/storage_hierarchy/storage_hierarchy.h"
#include "src/worker/worker.h"

int PersistOnAllNeighbours::close_checkpoint_fd(
    CloseFDOnTargetRPC*   close_fd_on_target_RPC,
    std::vector<Worker*>& worker_vector,
    int                   original_fd,
    int                   node_id,
    std::string&          path) {

    for (uint i = 0; i < worker_vector.size(); i++) {

        if (i == node_id) {
            StorageHierarchy::getInstance().close_checkpoint_fd(original_fd, path.c_str());
        } else {

            close_fd_on_target_RPC->run_close_checkpoint_on_target_RPC(
                worker_vector[i]->worker_server_address.c_str(),
                original_fd,
                path.c_str());
        }
    }
    return 0;
}

ssize_t PersistOnAllNeighbours::persist(
    PersistanceRPC*       persistance_RPC,
    std::vector<Worker*>& worker_vector,
    CheckpointInfo*       checkpoint_info,
    void**                buffers,
    size_t*               sizes,
    int                   buffer_count,
    int                   original_fd,
    int                   node_id) {

    ssize_t bytes_writen;

#ifdef DEBUG
    Log::log_message(LogLevel1, "sending data to all workers");
#endif // DEBUG

    for (uint i = 0; i < worker_vector.size(); i++) {

        if (i == node_id) {
            bytes_writen = StorageHierarchy::getInstance().store(
                buffers,
                sizes,
                buffer_count,
                original_fd,
                node_id,
                checkpoint_info->path.c_str(),
                checkpoint_info->flags,
                checkpoint_info->mode.c_str(),
                checkpoint_info->operation);
        } else {

            LOG(LogLevel2, "sending data to worker with ip: %s", worker_vector[i]->worker_server_address.c_str())
            LOG(LogLevel3, "checkpoint path: %s", checkpoint_info->path.c_str())

            ssize_t ret = persistance_RPC->run_persistance_RPC(
                worker_vector[i]->worker_server_address.c_str(),
                checkpoint_info->path.c_str(),
                buffers,
                sizes,
                buffer_count,
                original_fd,
                node_id,
                checkpoint_info->flags,
                checkpoint_info->mode.c_str(),
                checkpoint_info->operation,
                -1,
                false);
        }
    }

    return bytes_writen;
}
