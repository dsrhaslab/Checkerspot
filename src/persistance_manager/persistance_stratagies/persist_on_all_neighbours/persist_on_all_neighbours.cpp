#include "src/mercury/mercury_engine.h"
#include <arpa/inet.h>
#include <netinet/in.h>

#define SERVER_PORT 2000

#include "persist_on_all_neighbours.h"
#include "src/logging/logger.h"
#include "src/worker/worker.h"

void PersistOnAllNeighbours::persist(std::vector<Worker>& workers, const struct iovec* iov, int iovcnt, const char* path) {
    Log::log_message(LogLevel1, "sending message to workers");
    for (auto worker : workers) {
#ifdef DEBUG
        Log::log_message(LogLevel1, "sending message to worker");
#endif // DEBUG
        this->PersistanceStrategy::send_data(worker, "message");
    }
}
