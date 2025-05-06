#ifndef PERSISTANCE_MANAGER_H
#define PERSISTANCE_MANAGER_H

#include "persistance_stratagies/persistance_stratagies.h"
#include "src/mercury/mercury_engine.h"
#include "src/mercury/persistance_rpc.h"
#include "src/worker/worker.h"

#include <bits/types/struct_iovec.h>
#include <cstdlib>
#include <memory>
#include <sys/types.h>
#include <vector>

#define SERVER_PORT 5000

class PersistanceManager {
  public:
    PersistanceManager();
    ~PersistanceManager();

    void    initialize_workers();
    ssize_t persist(const char* path, void* data, uint64_t size);
    void    setPersistanceStrategy(std::unique_ptr<PersistanceStrategy>&& persistanceStrategy);

  private:
    std::vector<Worker>                  workers;
    uint                                 self_worker_index;
    std::unique_ptr<PersistanceStrategy> persistanceStrategy;
    Mercury_Engine*                      mercury_engine  = nullptr;
    PersistanceRPC*                      persistance_rpc = nullptr;
};

#endif // PERSISTANCE_MANAGER_H
