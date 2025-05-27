#ifndef PERSIST_ON_ALL_NEIGHBOURS_H
#define PERSIST_ON_ALL_NEIGHBOURS_H

#include "src/checkpoint_info/checkpoint_info.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategy.h"

#include <cstdint>
#include <sys/types.h>

class PersistOnNextNeighbour : public PersistanceStrategy {

  public:
    PersistOnNextNeighbour() = default;
    ssize_t persist(
        PersistanceRPC*      persistance_RPC,
        std::vector<Worker>& worker_vector,
        uint                 self_worker_index,
        CheckpointInfo*       checkpoint_info,
        void*                data,
        uint64_t             size) override;
};

#endif // !PERSIST_ON_ALL_NEIGHBOURS_H
