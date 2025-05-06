#include "src/mercury/mercury_engine.h"
#include <arpa/inet.h>
#include <cstdint>
#include <cstdlib>
#include <netinet/in.h>

#define SERVER_PORT 2000

#include "persist_on_all_neighbours.h"
#include "src/logging/logger.h"
#include "src/worker/worker.h"

void PersistOnAllNeighbours::persist(
    Mercury_Engine*      mercury_engine,
    std::vector<Worker>& worker_vector,
    uint                 self_worker_index,
    const char*          path,
    void*                data,
    uint64_t             size

) {

#ifdef DEBUG
    Log::log_message(LogLevel1, "sending data to all workers");
#endif // DEBUG

    for (uint i = 0; i < worker_vector.size(); i++) {

        if (i == self_worker_index) {
            continue;
        }

#ifdef DEBUG
        Log::log_message(LogLevel2, "sending data to worker with ip: %s", worker_vector[i].server_ip_address);
#endif // DEBUG

        this->PersistanceStrategy::send_data(
            mercury_engine,
            worker_vector[i],
            path,
            data,
            size);
    }
}
