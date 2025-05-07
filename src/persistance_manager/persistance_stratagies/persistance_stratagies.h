// https://refactoring.guru/design-patterns/strategy/cpp/example

#ifndef PERSISTANCE_STRATEGY_H
#define PERSISTANCE_STRATEGY_H

#include <cstdint>
#include <sys/types.h>
#include <vector>

#include "src/mercury/mercury_engine.h"
#include "src/worker/worker.h"

#define SENDER_PORT 2000

class PersistanceStrategy {

  public:
    virtual ~PersistanceStrategy() = default;
    virtual ssize_t persist(
        Mercury_Engine*      mercury_engine,
        std::vector<Worker>& worker_vector,
        uint                 self_worker_index,
        const char*          path,
        void*                data,
        uint64_t             size) = 0;

    virtual ssize_t send_data(
        Mercury_Engine* mercury_engine,
        Worker&         destination_worker,
        const char*     file_path,
        void*           data,
        uint64_t        size);
};

#endif // !PERSISTANCE_STRATEGY_H
