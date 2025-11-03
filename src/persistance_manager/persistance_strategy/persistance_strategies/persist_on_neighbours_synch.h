#ifndef PERSIST_ON_NEIGHBOURS_SYNCH_H
#define PERSIST_ON_NEIGHBOURS_SYNCH_H

#include "src/checkpoint_info/checkpoint_info.h"
#include "src/mercury/close_fd_on_target_RPC.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategy.h"

#include <sys/types.h>

class PersistOnNeighboursSynch : public PersistanceStrategy {

  public:
    PersistOnNeighboursSynch() = default;
    ssize_t persist(
        PersistanceRPC*       persistance_RPC,
        std::vector<Worker*>& worker_vector,
        CheckpointInfo*       checkpoint_info,
        void**                buffers,
        size_t*               sizes,
        int                   buffer_count,
        int                   original_fd,
        int                   self_node_id) override;
    int close_checkpoint_fd(
        CloseFDOnTargetRPC*   close_fd_on_target_RPC,
        std::vector<Worker*>& worker_vector,
        int                   original_fd,
        int                   self_node_id,
        std::string&          path) override;
};

#endif // !PERSIST_ON_NEIGHBOURS_SYNCH_H
