#ifndef PERSIST_ON_ALL_NEIGHBOURS_H
#define PERSIST_ON_ALL_NEIGHBOURS_H

#include "src/persistance_manager/persistance_stratagies/persistance_stratagies.h"

class PersistOnAllNeighbours: public PersistanceStrategy {

public:
    PersistOnAllNeighbours() = default;
    void persist(std::vector<Worker>& workers, const struct iovec* iov, int iovcnt) const override;
};

#endif // !PERSIST_ON_ALL_NEIGHBOURS_H

