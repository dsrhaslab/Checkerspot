#include <arpa/inet.h>
#include <cstddef>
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
    int                   original_fd,
    int                   node_id,
    std::string&          path) {

    int next_worker_index = (node_id + 1) % worker_vector.size();

    LOG(LogLevel2, "(PersistOnNextNeighbour) Sending close RPC to worker with ip: %s", worker_vector[next_worker_index]->worker_server_address.c_str());
    LOG(LogLevel2, "(PersistOnNextNeighbour) Sending path: %s", path.c_str());

    return close_fd_on_target_RPC->run_close_checkpoint_on_target_RPC(
        worker_vector[next_worker_index]->worker_server_address.c_str(),
        original_fd,
        path.c_str());
}

ssize_t PersistOnNextNeighbour::persist(
    PersistanceRPC*       persistance_RPC,
    std::vector<Worker*>& worker_vector,
    CheckpointInfo*       checkpoint_info,
    void**                buffers,
    uint64_t*             sizes,
    int                   buffer_count,
    int                   original_fd,
    int                   node_id) {

    int next_worker_index = (node_id + 1) % worker_vector.size();

#ifdef DEBUG
    Log::log_message(LogLevel1, "(PersistOnNextNeighbour) self_worker_index: %d", node_id);
    Log::log_message(LogLevel1, "(PersistOnNextNeighbour) Sending data to next worker");
    Log::log_message(LogLevel2, "(PersistOnNextNeighbour) Sending data to worker with ip: %s", worker_vector[next_worker_index]->worker_server_address.c_str());
#endif // DEBUG

    size_t bytes_writen = persistance_RPC->run_persistance_RPC(
        worker_vector[next_worker_index]->worker_server_address.c_str(),
        checkpoint_info->path.c_str(),
        buffers,
        sizes,
        buffer_count,
        original_fd,
        node_id,
        checkpoint_info->flags,
        checkpoint_info->mode.c_str(),
        checkpoint_info->operation
        );

    LOG(LogLevel1, "(PersistOnNextNeighbour) returning")

    return bytes_writen;
}
