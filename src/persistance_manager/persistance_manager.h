#ifndef PERSISTANCE_MANAGER_H
#define PERSISTANCE_MANAGER_H

#include "persistance_strategy/persistance_strategy.h"
#include "src/checkpoint_info/checkpoint_info.h"
#include "src/mercury/close_fd_on_target_RPC.h"
#include "src/mercury/mercury_engine.h"
#include "src/mercury/persistance_RPC.h"
#include "src/worker/worker.h"

#include <bits/types/struct_iovec.h>
#include <cstdlib>
#include <memory>
#include <string>
#include <sys/types.h>
#include <vector>

extern int total_workers;

class PersistanceManager {
  public:
    PersistanceManager();
    ~PersistanceManager();

    void    initialize_workers();
    ssize_t persist(
        CheckpointInfo* checkpoint_info,
        void**          data,
        size_t*         sizes,
        int             buffer_count,
        int             original_fd);
    void setPersistanceStrategy(std::unique_ptr<PersistanceStrategy>&& persistanceStrategy);
    int  close_checkpoint_fd(int original_fd, std::string& path);

  private:
    std::vector<Worker*>                 workers;
    uint                                 self_worker_index;
    std::unique_ptr<PersistanceStrategy> persistanceStrategy;
    Mercury_Engine*                      server_mercury_engine          = nullptr;
    Mercury_Engine*                      client_mercury_engine          = nullptr;
    PersistanceRPC*                      server_persistance_RPC         = nullptr;
    PersistanceRPC*                      client_persistance_RPC         = nullptr;
    CloseFDOnTargetRPC*                  server_close_checkpoint_fd_RPC = nullptr;
    CloseFDOnTargetRPC*                  client_close_checkpoint_fd_RPC = nullptr;

    void* server(void* args);
};

#endif // PERSISTANCE_MANAGER_H
