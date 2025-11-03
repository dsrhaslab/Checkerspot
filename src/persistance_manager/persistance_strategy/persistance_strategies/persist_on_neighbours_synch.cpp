#include <arpa/inet.h>
#include <cassert>
#include <cstdint>
#include <netinet/in.h>
#include <sys/types.h>
#include <thread>

#include "persist_on_neighbours_synch.h"
#include "src/logging/logger.h"
#include "src/mercury/close_fd_on_target_RPC.h"
#include "src/worker/worker.h"

#define REPLICATION_FACTOR 2

int PersistOnNeighboursSynch::close_checkpoint_fd(
    CloseFDOnTargetRPC*   close_fd_on_target_RPC,
    std::vector<Worker*>& worker_vector,
    int                   original_fd,
    int                   node_id,
    std::string&          path) {

    for (int i = 0; i < REPLICATION_FACTOR; i++) {
        if (i == node_id)
            continue;
        LOG(LogLevel2, "(PersistOnNeighboursSynch) Sending close RPC to worker with ip: %s", worker_vector[i]->worker_server_address.c_str());
        LOG(LogLevel2, "(PersistOnNeighboursSynch) Sending path: %s", path.c_str());

        close_fd_on_target_RPC->run_close_checkpoint_on_target_RPC(
            worker_vector[i]->worker_server_address.c_str(),
            original_fd,
            path.c_str());
    }
    return 0;
}

ssize_t PersistOnNeighboursSynch::persist(
    PersistanceRPC*       persistance_RPC,
    std::vector<Worker*>& worker_vector,
    CheckpointInfo*       checkpoint_info,
    void**                buffers,
    uint64_t*             sizes,
    int                   buffer_count,
    int                   original_fd,
    int                   node_id) {

    std::thread threads[REPLICATION_FACTOR];

    LOG(LogLevel1, "(PersistOnNeighboursSynch) launching %d threads", REPLICATION_FACTOR)

    int worker = (node_id + 1) % worker_vector.size();

    for (int i = 0; i < REPLICATION_FACTOR; i++) {

        LOG(LogLevel2, "(PersistOnNeighboursSynch) launching thread %d to send to worker %d", i, worker)
        threads[i] = std::thread{[&, worker]() -> void {
            persistance_RPC->run_persistance_RPC(
                worker_vector[worker]->worker_server_address.c_str(),
                checkpoint_info->path.c_str(),
                buffers,
                sizes,
                buffer_count,
                original_fd,
                node_id,
                checkpoint_info->flags,
                checkpoint_info->mode.c_str(),
                checkpoint_info->operation);
            LOG(LogLevel3, "(PersistOnNeighboursSynch) returning")
            return;
        }};

        worker = (worker + 1) % worker_vector.size();
    }

    ssize_t bytes_written = 0;

    for (int i = 0; i < buffer_count; i++) {
        bytes_written += sizes[i];
    }

    LOG(LogLevel1, "(PersistOnNeighboursSynch) joining threads")
    for (int i = 0; i < REPLICATION_FACTOR; i++) {
        LOG(LogLevel2, "(PersistOnNeighboursSynch) joining thread %d thats is joinable: %d", i, threads[i].joinable())
        threads[i].join();
        LOG(LogLevel2, "(PersistOnNeighboursSynch) joined thread %d", i)
    }

    LOG(LogLevel1, "(PersistOnNeighboursSynch) returning bytes_written: %zd", bytes_written)

    return bytes_written;
}
