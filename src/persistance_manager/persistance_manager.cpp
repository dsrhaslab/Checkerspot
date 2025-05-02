
#include <arpa/inet.h>
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <mercury_config.h>
#include <mercury_types.h>
#include <netdb.h>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
#include <mercury_macros.h>

#include "persistance_manager.h"
#include "src/logging/logger.h"
#include "src/mercury/mercury_engine.h"

PersistanceManager::PersistanceManager() {
    #ifdef DEBUG
        Log::log_message(LogLevel2, "PersistanceManager constructor");
    #endif //DEBUG 
    // this->mercury_engine = new Mercury_Engine("tcp", HG_FALSE);

    Mercury_Engine::GetInstance()->hg_engine_print_self_addr();
    // this->mercury_engine = new Mercury_Engine("tcp", HG_FALSE);
    // this->mercury_engine->hg_engine_print_self_addr();
}

PersistanceManager::~PersistanceManager() {
}

void PersistanceManager::persist(const struct iovec* iov, int iovcnt, const char* path) {
    #ifdef DEBUG
        Log::log_message(LogLevel1, "persist");
    #endif //DEBUG 

    assert(this->persistanceStrategy);
    this->persistanceStrategy->persist(this->workers, iov, iovcnt, path);
}

void PersistanceManager::setPersistanceStrategy(std::unique_ptr<PersistanceStrategy>&& persistanceStrategy) {

#ifdef DEBUG
    Log::log_message(LogLevel1, "setting persistance strategy");
#endif // DEBUG

    this->persistanceStrategy = std::move(persistanceStrategy);
}

void PersistanceManager::storage_server_loop() {

    int server_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (server_socket == -1) {
        std::cerr << "Failed to create socket descriptor" << std::endl;
        return;
    }

#ifdef DEBUG
    Log::log_message(LogLevel2, "created socket");
#endif // DEBUG

    struct sockaddr_in client_address;
    int                c_size = sizeof(client_address);
    struct sockaddr_in address;

    address.sin_family      = AF_INET;
    address.sin_addr.s_addr = inet_addr("127.0.0.1"); // TODO maybe cant be localhost because it needs to be the exposed one
    address.sin_port        = htons(SERVER_PORT);

    if (bind(server_socket, (struct sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "Failed to bind socket! " << strerror(errno) << std::endl;
        return;
    }

    if (listen(server_socket, 100) < 0) {
        std::cerr << "Failed to listen on socket! " << strerror(errno) << std::endl;
        exit(EXIT_FAILURE);
    }

#ifdef DEBUG
    Log::log_message(LogLevel2, "Running accept on socket %d", server_socket);
#endif // DEBUG

    while (true) {
        int client_socket = accept(server_socket, (struct sockaddr*)&client_address, (socklen_t*)&c_size);

#ifdef DEBUG
        Log::log_message(LogLevel2, "accepted client");
#endif // DEBUG

        // TODO simply printing received message

        int* path_size;
        int* content_size;

        #ifdef DEBUG
            Log::log_message(LogLevel1, "trying to read");
        #endif //DEBUG 

        if (recv(client_socket, path_size, sizeof(int), 0) <= 0){
            // receive path size
            perror("error receiving path size"); 
            return;
        }
        if (recv(client_socket, content_size, sizeof(int), 0) <= 0){
            // receive path size
            perror("error receiving content size"); 
            return;
        }

        char* path = (char*)malloc(sizeof(char) * *path_size);
        char* content = (char*)malloc(sizeof(char) * *content_size);

        fprintf(stderr, "%d,%d,%s,%s\n", *path_size,*content_size,path,content);
    }
}

bool PersistanceManager::storage_server_start() {

#ifdef DEBUG
    Log::log_message(LogLevel2, "Starting storage server thread");
#endif // DEBUG

    this->storage_server_thread = std::thread(this->storage_server_loop);

    this->storage_server_thread.detach();

    return true;
}

void PersistanceManager::initialize_workers() {
    // I hate this name but im using it because it is the same used in DistMonarch
    char* workers = std::getenv("WRKS_ADDRS");

    char* worker_ip = strtok(workers, ",");

    while (worker_ip != NULL) {
        this->workers.push_back(Worker(worker_ip));
        worker_ip = strtok(NULL, ",");
    }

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
