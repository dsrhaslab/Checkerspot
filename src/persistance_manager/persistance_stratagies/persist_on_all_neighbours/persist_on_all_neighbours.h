#ifndef PERSIST_ON_ALL_NEIGHBOURS_H
#define PERSIST_ON_ALL_NEIGHBOURS_H

#include "src/mercury/mercury_engine.h"
#include "src/persistance_manager/persistance_stratagies/persistance_stratagies.h"

void send_data(Worker destination_worker, std::string message);

class PersistOnAllNeighbours: public PersistanceStrategy {

public:
    PersistOnAllNeighbours() = default;
    void persist(std::vector<Worker>& workers, const struct iovec* iov, int iovcnt, const char* path) override;
};

#endif // !PERSIST_ON_ALL_NEIGHBOURS_H

