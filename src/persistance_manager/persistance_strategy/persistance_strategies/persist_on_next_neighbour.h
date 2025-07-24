#ifndef PERSIST_ON_NEXT_NEIGHBOURS_H
#define PERSIST_ON_NEXT_NEIGHBOURS_H

#include "src/checkpoint_info/checkpoint_info.h"
#include "src/mercury/close_fd_on_target_RPC.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategy.h"

#include <sys/types.h>

class PersistOnNextNeighbour : public PersistanceStrategy {

  public:
    PersistOnNextNeighbour() = default;
    ssize_t persist(
        PersistanceRPC*       persistance_RPC,
        std::vector<Worker*>& worker_vector,
        uint                  self_worker_index,
        CheckpointInfo*       checkpoint_info,
        void**                buffers,
        size_t*               sizes,
        int                   buffer_count,
        int                   original_fd,
        int                   node_id) override;
    int close_checkpoint_fd(
        CloseFDOnTargetRPC*   close_fd_on_target_RPC,
        std::vector<Worker*>& worker_vector,
        uint                  self_worker_index,
        int                   original_fd,
        int                   node_id) override;
};

#endif // !PERSIST_ON_NEXT_NEIGHBOURS_H
