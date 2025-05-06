// https://refactoring.guru/design-patterns/strategy/cpp/example

#ifndef PERSISTANCE_STRATEGY_H
#define PERSISTANCE_STRATEGY_H

#include <cstdint>
#include <sys/types.h>
#include <vector>

#include "src/mercury/persistance_rpc.h"
#include "src/worker/worker.h"

#define SENDER_PORT 2000

class PersistanceStrategy {

  public:
    virtual ~PersistanceStrategy() = default;
    virtual ssize_t persist(
        PersistanceRPC*      persistance_rpc,
        std::vector<Worker>& worker_vector,
        uint                 self_worker_index,
        const char*          path,
        void*                data,
        uint64_t             size) = 0;

    virtual ssize_t send_data(
        PersistanceRPC*      persistance_rpc,
        Worker&         destination_worker,
        const char*     file_path,
        void*           data,
        uint64_t        size);
};

#endif // !PERSISTANCE_STRATEGY_H
