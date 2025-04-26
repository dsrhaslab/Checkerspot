#ifndef PERSISTANCE_MANAGER_H
#define PERSISTANCE_MANAGER_H 

#include "src/worker/worker.h"
#include "persistance_stratagies/persistance_stratagies.h"
#include "src/mercury/mercury_engine.h"

#include <bits/types/struct_iovec.h>
#include <cstdlib>
#include <memory>
#include <thread>
#include <vector>

#define SERVER_PORT 5000

class PersistanceManager {
public:
    PersistanceManager();
    PersistanceManager(PersistanceManager &&) = default;
    PersistanceManager &operator=(PersistanceManager &&) = default;
    ~PersistanceManager();

    bool storage_server_start();
    void initialize_workers();
    void persist(const struct iovec* iov, int iovcnt, const char* path);
    void setPersistanceStrategy(std::unique_ptr<PersistanceStrategy>&& persistanceStrategy);

private:

    std::vector<Worker> workers;
    std::thread storage_server_thread;
    std::unique_ptr<PersistanceStrategy> persistanceStrategy;

    static void storage_server_loop();

    // MercuryEngine mercury_engine;

};

#endif  // PERSISTANCE_MANAGER_H
