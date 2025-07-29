#include <arpa/inet.h>
#include <cstdint>
#include <netinet/in.h>
#include <sys/types.h>

#include "persist_on_next_neighbour.h"
#include "src/logging/logger.h"
#include "src/mercury/close_fd_on_target_RPC.h"
#include "src/worker/worker.h"

int PersistOnNextNeighbour::close_checkpoint_fd(
    CloseFDOnTargetRPC*   close_fd_on_target_RPC,
    std::vector<Worker*>& worker_vector,
    uint                  self_worker_index,
    int                   original_fd,
    int                   node_id) {

    int next_worker_index = (self_worker_index + 1) % worker_vector.size();

    Log::log_message(LogLevel2, "(PersistOnNextNeighbour) Sending close RPC to worker with ip: %s", worker_vector[next_worker_index]->worker_server_address.c_str());

    return close_fd_on_target_RPC->run_close_checkpoint_on_target_RPC(
        worker_vector[next_worker_index]->worker_server_address.c_str(),
        original_fd,
        node_id);
}

ssize_t PersistOnNextNeighbour::persist(
    PersistanceRPC*       persistance_RPC,
    std::vector<Worker*>& worker_vector,
    uint                  self_worker_index,
    CheckpointInfo*       checkpoint_info,
    void**                buffers,
    uint64_t*             sizes,
    int                   buffer_count,
    int                   original_fd,
    int                   node_id) {

    int next_worker_index = (self_worker_index + 1) % worker_vector.size();

#ifdef DEBUG
    Log::log_message(LogLevel1, "(PersistOnNextNeighbour) self_worker_index: %d", self_worker_index);
    Log::log_message(LogLevel1, "(PersistOnNextNeighbour) Sending data to next worker");
    Log::log_message(LogLevel2, "(PersistOnNextNeighbour) Sending data to worker with ip: %s", worker_vector[next_worker_index]->worker_server_address.c_str());
#endif // DEBUG

    return persistance_RPC->run_persistance_RPC(
        worker_vector[next_worker_index]->worker_server_address.c_str(),
        checkpoint_info->path.c_str(),
        buffers,
        sizes,
        buffer_count,
        original_fd,
        node_id,
        checkpoint_info->flags,
        checkpoint_info->mode.c_str(),
        checkpoint_info->operation);
}
