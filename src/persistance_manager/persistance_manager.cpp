#include <arpa/inet.h>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mercury_config.h>
#include <mercury_macros.h>
#include <mercury_types.h>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>

#include "persistance_manager.h"
#include "src/logging/logger.h"
#include "src/mercury/mercury_engine.h"

PersistanceManager::PersistanceManager() {
#ifdef DEBUG
    Log::log_message(LogLevel2, "PersistanceManager constructor");
#endif // DEBUG
    this->initialize_workers();

    char* self_worker_ip = this->workers[this->self_worker_index].server_ip_address;
    this->mercury_engine = new Mercury_Engine(self_worker_ip, HG_TRUE);
    this->persistance_rpc = new PersistanceRPC(this->mercury_engine);
}

PersistanceManager::~PersistanceManager() {
    delete this->persistance_rpc;
    delete this->mercury_engine;
}

ssize_t PersistanceManager::persist(const char* path, void* data, uint64_t size) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "persist");
#endif // DEBUG

    assert(this->persistanceStrategy);

    return this->persistanceStrategy->persist(
        this->persistance_rpc,
        this->workers,
        this->self_worker_index,
        path,
        data,
        size
    );
}

void PersistanceManager::setPersistanceStrategy(std::unique_ptr<PersistanceStrategy>&& persistanceStrategy) {

#ifdef DEBUG
    Log::log_message(LogLevel1, "setting persistance strategy");
#endif // DEBUG

    this->persistanceStrategy = std::move(persistanceStrategy);
}


void PersistanceManager::initialize_workers() {

    assert(getenv("WRKS_ADDRS"));
    assert(getenv("TASK_ID"));

    // I hate this name but im using it because it is the same used in DistMonarch
    char* workers = std::getenv("WRKS_ADDRS");

    char* worker_ip = strtok(workers, ",");

    while (worker_ip != NULL) {
        this->workers.push_back(Worker(worker_ip));
        worker_ip = strtok(NULL, ",");
    }

    this->self_worker_index = atoi(std::getenv("TASK_ID"));

    // for(char* worker_ip = strtok(workers, ","); worker_ip != NULL; worker_ip = strtok(NULL, ",")){
    //     this->workers.push_back(Worker(std::string(worker_ip)));
    // }

    // TODO check ip_address against pattern

#ifdef DEBUG

    Log::log_message(LogLevel2, "setting up workers");

    for (auto worker : this->workers) {
        Log::log_message(LogLevel3, "worker ip: %s", worker.server_ip_address);
    }

#endif // DEBUG
}
