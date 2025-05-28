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
#include "src/checkpoint_info/checkpoint_info.h"
#include "src/logging/logger.h"
#include "src/mercury/mercury_engine.h"

PersistanceManager::PersistanceManager() {
#ifdef DEBUG
    Log::log_message(LogLevel2, "PersistanceManager constructor");
#endif // DEBUG
    this->initialize_workers();

    char* self_worker_ip = this->workers[this->self_worker_index].worker_ip_address;
    // this->mercury_engine  = new Mercury_Engine(self_worker_ip, HG_TRUE);
    // this->persistance_RPC = new PersistanceRPC(this->mercury_engine);
}

PersistanceManager::~PersistanceManager() {
    // delete this->mercury_engine;
    // delete this->persistance_RPC;
}

int PersistanceManager::close_checkpoint_fd(int original_fd) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "close close_checkpoint_fd");
#endif // DEBUG

    assert(this->persistanceStrategy);

    return this->persistanceStrategy->close_checkpoint_fd(
        this->close_checkpoint_fd_RPC,
        this->workers,
        this->self_worker_index,
        original_fd,
        this->self_worker_index);
}

ssize_t PersistanceManager::persist(
    CheckpointInfo* checkpoint_info,
    void*           data,
    uint64_t        size,
    int             original_fd) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "persist");
#endif // DEBUG

    assert(this->persistanceStrategy);

    return this->persistanceStrategy->persist(
        this->persistance_RPC,
        this->workers,
        this->self_worker_index,
        checkpoint_info,
        data,
        size,
        original_fd,
        this->self_worker_index);
}

void PersistanceManager::setPersistanceStrategy(std::unique_ptr<PersistanceStrategy>&& persistanceStrategy) {

#ifdef DEBUG
    Log::log_message(LogLevel1, "setting persistance strategy");
#endif // DEBUG

    this->persistanceStrategy = std::move(persistanceStrategy);
}

void PersistanceManager::initialize_workers() {

#ifdef DEBUG
    Log::log_message(LogLevel2, "Current state of Env Vars:");
    Log::log_message(LogLevel3, "WRKS_ADDRS:%s", getenv("WRKS_ADDRS"));
    Log::log_message(LogLevel3, "TASK_ID:%s", getenv("TASK_ID"));
#endif // DEBUG

    const char* separator = " ";

    assert(getenv("WRKS_ADDRS"));
    assert(getenv("TASK_ID"));

    // I hate this name but im using it because it is the same used in DistMonarch
    char* workers = std::getenv("WRKS_ADDRS");

    char* worker_ip = strtok(workers, separator);

    while (worker_ip != NULL) {
        this->workers.push_back(Worker(worker_ip));
        worker_ip = strtok(NULL, separator);
    }

    this->self_worker_index = atoi(std::getenv("TASK_ID"));

    setenv("WRKS_ADDRS", workers, true);

    // for(char* worker_ip = strtok(workers, ","); worker_ip != NULL; worker_ip = strtok(NULL, ",")){
    //     this->workers.push_back(Worker(std::string(worker_ip)));
    // }

#ifdef DEBUG

    Log::log_message(LogLevel2, "setting up workers");

    for (auto worker : this->workers) {
        Log::log_message(LogLevel3, "worker ip: %s", worker.worker_ip_address);
    }

#endif // DEBUG
}
