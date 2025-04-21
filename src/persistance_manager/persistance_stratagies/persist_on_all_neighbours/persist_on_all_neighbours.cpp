#include <arpa/inet.h>
#include <netinet/in.h>

#define SERVER_PORT 2000

#include "src/worker/worker.h"
#include "src/logging/logger.h"
#include "persist_on_all_neighbours.h"

void PersistOnAllNeighbours::persist(std::vector<Worker>& workers, const struct iovec* iov, int iovcnt, const char* path) {
    for (auto worker : workers) {
        #ifdef DEBUG
            Log::log_message(LogLevel1, "sending message to worker");
        #endif //DEBUG 
        this->PersistanceStrategy::send_data(worker, "message");
    }
}

