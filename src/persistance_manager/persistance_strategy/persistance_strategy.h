// https://refactoring.guru/design-patterns/strategy/cpp/example

#ifndef PERSISTANCE_STRATEGY_H
#define PERSISTANCE_STRATEGY_H

#include <sys/types.h>
#include <vector>

#include "src/checkpoint_info/checkpoint_info.h"
#include "src/mercury/close_fd_on_target_RPC.h"
#include "src/mercury/persistance_RPC.h"
#include "src/worker/worker.h"

#define SENDER_PORT 2000

class PersistanceStrategy {

  public:
    virtual ~PersistanceStrategy() = default;

    virtual int close_checkpoint_fd(
        CloseFDOnTargetRPC*   close_fd_on_target_RPC,
        std::vector<Worker*>& worker_vector,
        uint                  self_worker_index,
        int                   original_fd,
        int                   node_id) = 0; // TODO add stuff for the rpc call

    virtual ssize_t persist(
        PersistanceRPC*       persistance_RPC,
        std::vector<Worker*>& worker_vector,
        uint                  self_worker_index,
        CheckpointInfo*       checkpoint_info,
        void**                buffers,
        size_t*               sizes,
        int                   buffer_count,
        int                   original_fd,
        int                   node_id) = 0;
};

#endif // !PERSISTANCE_STRATEGY_H
