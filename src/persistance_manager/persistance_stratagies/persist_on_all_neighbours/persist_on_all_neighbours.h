#ifndef PERSIST_ON_ALL_NEIGHBOURS_H
#define PERSIST_ON_ALL_NEIGHBOURS_H

#include "src/persistance_manager/persistance_stratagies/persistance_stratagies.h"

#include <cstdint>
#include <sys/types.h>

class PersistOnAllNeighbours : public PersistanceStrategy {

  public:
    PersistOnAllNeighbours() = default;
    ssize_t persist(
        Mercury_Engine*      mercury_engine,
        std::vector<Worker>& worker_vector,
        uint                 self_worker_index,
        const char*          path,
        void*                data,
        uint64_t             size
        ) override;
};

#endif // !PERSIST_ON_ALL_NEIGHBOURS_H
