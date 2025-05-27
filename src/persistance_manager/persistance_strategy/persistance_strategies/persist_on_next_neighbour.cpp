#include <arpa/inet.h>
#include <cstdint>
#include <cstdlib>
#include <netinet/in.h>
#include <sys/types.h>

#include "persist_on_next_neighbour.h"
#include "src/logging/logger.h"
#include "src/worker/worker.h"

ssize_t PersistOnNextNeighbour::persist(
    PersistanceRPC*      persistance_RPC,
    std::vector<Worker>& worker_vector,
    uint                 self_worker_index,
    CheckpointInfo*       checkpoint_info,
    void*                data,
    uint64_t             size) {

    int next_worker_index = (self_worker_index + 1) % worker_vector.size();

#ifdef DEBUG
    Log::log_message(LogLevel1, "Sending data to next worker");
#endif // DEBUG

#ifdef DEBUG
    Log::log_message(LogLevel2, "sending data to worker with ip: %s", next_worker_index);
#endif // DEBUG

    ssize_t ret = this->PersistanceStrategy::send_data(
        persistance_RPC,
        worker_vector[next_worker_index],
        checkpoint_info->path,
        data,
        size);

    return ret;
}
