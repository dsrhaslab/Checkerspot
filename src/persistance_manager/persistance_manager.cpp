#include <arpa/inet.h>
#include <bits/stdc++.h>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <fcntl.h>
#include <memory>
#include <mercury_config.h>
#include <mercury_macros.h>
#include <mercury_types.h>
#include <netdb.h>
#include <pthread.h>
#include <string>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "persistance_manager.h"
#include "src/checkpoint_info/checkpoint_info.h"
#include "src/interface/headers.h"
#include "src/logging/logger.h"
#include "src/mercury/close_fd_on_target_RPC.h"
#include "src/mercury/mercury_engine.h"
#include "src/mercury/persistance_RPC.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategy.h"

struct args {
    PersistanceRPC* persistance_RPC;
    const char*     worker_ip_address;
};

PersistanceManager::PersistanceManager() {
#ifdef DEBUG
    Log::log_message(LogLevel2, "PersistanceManager constructor");
#endif // DEBUG

    this->initialize_workers();

    if (!getenv("__IS_FIRST_PROCESS__")) {

        std::string self_worker_ip           = this->workers[this->self_worker_index]->worker_ip_address;
        this->server_mercury_engine          = new Mercury_Engine(self_worker_ip.c_str(), HG_TRUE);
        this->server_persistance_RPC         = new PersistanceRPC(this->server_mercury_engine);
        this->server_close_checkpoint_fd_RPC = new CloseFDOnTargetRPC(this->server_mercury_engine);

        setenv("__IS_FIRST_PROCESS__", "YES", 0);
    }
}

PersistanceManager::~PersistanceManager() {
    if (this->server_mercury_engine)
        delete this->server_mercury_engine;
    if (this->server_persistance_RPC)
        delete this->server_persistance_RPC;
}

int PersistanceManager::close_checkpoint_fd(int original_fd) {
#ifdef DEBUG
    Log::log_message(LogLevel1, "close close_checkpoint_fd");
#endif // DEBUG

    if (!this->client_mercury_engine) {
        this->client_mercury_engine          = new Mercury_Engine("ofi+tcp", HG_FALSE);
        this->client_persistance_RPC         = new PersistanceRPC(this->client_mercury_engine);
        this->client_close_checkpoint_fd_RPC = new CloseFDOnTargetRPC(this->client_mercury_engine);
    }

    assert(this->persistanceStrategy);

    return this->persistanceStrategy->close_checkpoint_fd(
        this->client_close_checkpoint_fd_RPC,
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

    if (!this->client_mercury_engine) {
        this->client_mercury_engine          = new Mercury_Engine("ofi+tcp", HG_FALSE);
        this->client_persistance_RPC         = new PersistanceRPC(this->client_mercury_engine);
        this->client_close_checkpoint_fd_RPC = new CloseFDOnTargetRPC(this->client_mercury_engine);
    }

    assert(this->persistanceStrategy);

    return this->persistanceStrategy->persist(
        this->client_persistance_RPC,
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

    // I hate this name but im using it because it is the same used in DistMonarch
    assert(getenv("WRKS_ADDRS"));
    assert(getenv("TASK_ID"));

    // Tokenizing a string using stringstream

    char* workers_string = std::getenv("WRKS_ADDRS");

    int i = 0;

    while(workers_string[i] != '\0'){
        i++;
    }

    #ifdef DEBUG
        Log::log_message(LogLevel1, "%d", i);
    #endif //DEBUG

    char* workers_string_copy = (char*)malloc(i);
    strcpy(workers_string_copy, workers_string);

    char* worker_ip = strtok(workers_string_copy, separator);
    while (worker_ip != NULL) {
        this->workers.push_back(new Worker(worker_ip));
        worker_ip = strtok(NULL, separator);
    }

    free(workers_string_copy);

    this->self_worker_index = atoi(std::getenv("TASK_ID"));

    // for(char* worker_ip = strtok(workers, ","); worker_ip != NULL; worker_ip = strtok(NULL, ",")){
    //     this->workers.push_back(Worker(std::string(worker_ip)));
    // }

#ifdef DEBUG

    Log::log_message(LogLevel2, "setting up workers");

    for (auto worker : this->workers) {
        Log::log_message(LogLevel3, "worker ip: %s", worker->worker_ip_address.c_str());
    }

    Log::log_message(LogLevel3, "local ip address: %s", this->workers[this->self_worker_index]->worker_ip_address.c_str());

#endif // DEBUG
}
