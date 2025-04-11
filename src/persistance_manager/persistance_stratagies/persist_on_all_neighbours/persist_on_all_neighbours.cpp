#include "src/logging/logger.h"
#include "persist_on_all_neighbours.h"

void PersistOnAllNeighbours::persist(std::vector<Worker>& workers, const struct iovec* iov, int iovcnt) const {
    for (auto worker : workers) {
#ifdef DEBUG
        Log::log_message(worker.get_ip(), LogLevel1);
#endif // DEBUG
        // this->send_data(worker, "sender message");
    }
}
