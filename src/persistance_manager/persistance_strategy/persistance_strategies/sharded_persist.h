#ifndef __SHARDED_PERSIST__
#define __SHARDED_PERSIST__

#include "src/persistance_manager/persistance_strategy/persistance_strategy.h"

#include <cstddef>
#include <sys/types.h>

class ShardedPersist : public PersistanceStrategy {

  public:
    ShardedPersist() = default;
    ssize_t persist(
        PersistanceRPC*       persistance_RPC,
        std::vector<Worker*>& worker_vector,
        CheckpointInfo*       checkpoint_info,
        void**                data,
        size_t*               sizes,
        int                   buffer_count,
        int                   original_fd,
        int                   node_id) override;

    int close_checkpoint_fd(
        CloseFDOnTargetRPC*   close_fd_on_target_RPC,
        std::vector<Worker*>& worker_vector,
        int                   original_fd,
        int                   node_id,
        std::string&          path) override;
};

#endif // !__SHARDED_PERSIST__
