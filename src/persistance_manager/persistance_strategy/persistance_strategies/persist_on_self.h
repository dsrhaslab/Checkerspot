#include "src/mercury/close_fd_on_target_RPC.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategy.h"

class PersistOnSelf : public PersistanceStrategy {

  public:
    PersistOnSelf() = default;

    ssize_t persist(
        PersistanceRPC*       persistance_RPC,
        std::vector<Worker*>& worker_vector,
        uint                  self_worker_index,
        CheckpointInfo*       checkpoint_info,
        void**                buffers,
        size_t*               size,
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
