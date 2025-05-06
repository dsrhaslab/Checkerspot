#ifndef PERSISTANCE_MANAGER_H
#define PERSISTANCE_MANAGER_H 

#include "src/mercury/mercury_engine.h"
#include "src/worker/worker.h"
#include "persistance_stratagies/persistance_stratagies.h"

#include <bits/types/struct_iovec.h>
#include <cstdlib>
#include <memory>
#include <sys/types.h>
#include <thread>
#include <vector>

#define SERVER_PORT 5000


class PersistanceManager {
public:
    PersistanceManager();
    ~PersistanceManager();

    bool storage_server_start();
    void initialize_workers();
    void persist(const char* path, void* data, uint64_t size);
    void setPersistanceStrategy(std::unique_ptr<PersistanceStrategy>&& persistanceStrategy);

private:

    std::vector<Worker> workers;
    std::thread storage_server_thread;
    std::unique_ptr<PersistanceStrategy> persistanceStrategy;
    Mercury_Engine* mercury_engine = nullptr;

    uint self_worker_index;



    static void storage_server_loop();

};

#endif  // PERSISTANCE_MANAGER_H
