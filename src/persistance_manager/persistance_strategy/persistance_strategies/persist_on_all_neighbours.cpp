#include "src/checkpoint_info/checkpoint_info.h"
#include "src/mercury/close_fd_on_target_RPC.h"
#include "src/storage_hierarchy/storage_hierarchy.h"
#include <arpa/inet.h>
#include <cstdint>
#include <cstdlib>
#include <netinet/in.h>
#include <sys/types.h>

#define SERVER_PORT 2000

#include "persist_on_all_neighbours.h"
#include "src/logging/logger.h"
#include "src/worker/worker.h"

int PersistOnAllNeighbours::close_checkpoint_fd(
    CloseFDOnTargetRPC*   close_fd_on_target_RPC,
    std::vector<Worker*>& worker_vector,
    uint                  self_worker_index,
    int                   original_fd,
    int                   node_id) {

    for (uint i = 0; i < worker_vector.size(); i++) {

        if (i == self_worker_index) {
            continue;
        }

        close_fd_on_target_RPC->run_close_checkpoint_on_target_RPC(
            worker_vector[i]->worker_ip_address.c_str(),
            original_fd,
            node_id);

    }
    return StorageHierarchy::getInstance().close_checkpoint_fd(original_fd, node_id);
}

ssize_t PersistOnAllNeighbours::persist(
    PersistanceRPC*       persistance_RPC,
    std::vector<Worker*>& worker_vector,
    uint                  self_worker_index,
    CheckpointInfo*       checkpoint_info,
    void*                 data,
    uint64_t              size,
    int                   original_fd,
    int                   node_id) {

    ssize_t bytes_writen;

#ifdef DEBUG
    Log::log_message(LogLevel1, "sending data to all workers");
#endif // DEBUG

    for (uint i = 0; i < worker_vector.size(); i++) {

        if (i == self_worker_index) {
            continue;
        }

#ifdef DEBUG
        Log::log_message(LogLevel2, "sending data to worker with ip: %s", worker_vector[i]->worker_ip_address.c_str());
        Log::log_message(LogLevel3, "checkpoint path: %s", checkpoint_info->path.c_str());
#endif // DEBUG

        ssize_t ret = persistance_RPC->run_persistance_RPC(
            worker_vector[i]->worker_ip_address.c_str(),
            checkpoint_info->path.c_str(),
            data,
            size,
            original_fd,
            node_id,
            checkpoint_info->flags,
            checkpoint_info->mode.c_str(),
            checkpoint_info->operation,
            false);
    }

    if (checkpoint_info->operation == FOPEN) {
        bytes_writen = StorageHierarchy::getInstance().store(
            data,
            size,
            original_fd,
            node_id,
            checkpoint_info->path.c_str(),
            checkpoint_info->mode.c_str());
    } else if (checkpoint_info->operation == OPEN) {
        bytes_writen = StorageHierarchy::getInstance().store(
            data,
            size,
            original_fd,
            node_id,
            checkpoint_info->path.c_str(),
            checkpoint_info->flags);
    }

    return bytes_writen;
}
