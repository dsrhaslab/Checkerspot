#include "src/persistance_manager/persistance_strategy/persistance_strategy.h"

class PersistOnSelf : public PersistanceStrategy {

  public:

    PersistOnSelf() = default;

    ssize_t persist(
        PersistanceRPC*      persistance_RPC,
        std::vector<Worker>& worker_vector,
        uint                 self_worker_index,
        CheckpointInfo*      checkpoint_info,
        void*                data,
        uint64_t             size) override;

    int close_checkpoint_fd(const char* path) override;
};
