
#include <arpa/inet.h>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <netdb.h>
#include <string>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

#include "persistance_manager.h"
#include "src/logging/logger.h"

#define UPDATER_PORT 5000

PersistanceManager::PersistanceManager() {
}

PersistanceManager::~PersistanceManager() {
}

void PersistanceManager::persist(const struct iovec* iov, int iovcnt){
    this->persistanceStrategy->persist(this->workers, iov, iovcnt);
}

void PersistanceManager::setPersistanceStrategy(std::unique_ptr<PersistanceStrategy>&& persistanceStrategy){
    this->persistanceStrategy = std::move(persistanceStrategy);
}


void PersistanceManager::storage_server_loop() {

    int server_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (server_socket == -1) {
        std::cerr << "Failed to create socket descriptor" << std::endl;
        return;
    }

#ifdef DEBUG
    Log::log_message("created socket", LogLevel2);
#endif // DEBUG

    struct sockaddr_in client_address;
    int                c_size = sizeof(client_address);
    struct sockaddr_in address;

    address.sin_family      = AF_INET;
    address.sin_addr.s_addr = inet_addr("127.0.0.1"); // TODO maybe cant be localhost because it needs to be the exposed one
    address.sin_port        = htons(UPDATER_PORT);

    if (bind(server_socket, (struct sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "Failed to bind socket! " << strerror(errno) << std::endl;
        return;
    }

    if (listen(server_socket, 100) < 0) {
        std::cerr << "Failed to listen on socket! " << strerror(errno) << std::endl;
        exit(EXIT_FAILURE);
    }

#ifdef DEBUG
    Log::log_message("listen running", LogLevel2);
#endif // DEBUG

    while (true) {
        int client_socket = accept(server_socket, (struct sockaddr*)&client_address, (socklen_t*)&c_size);

#ifdef DEBUG
        Log::log_message("accepted client", LogLevel2);
#endif // DEBUG

        // TODO simply printing received message

        char buffer[1024];

        int received_size = recv(client_socket, buffer, sizeof(char) * 1024, 0);

        std::string message(buffer);

        fprintf(stderr, "%s\n", message.c_str());
    }
}

bool PersistanceManager::storage_server_start() {

    #ifdef DEBUG
        Log::log_message("Starting storage server thread", LogLevel2);
    #endif //DEBUG 

    this->storage_server_thread = std::thread(this->storage_server_loop);

    this->storage_server_thread.detach();

    return true;
}

void PersistanceManager::initialize_workers() {
    // I hate this name but im using it because it is the same used in DistMonarch
    char* workers = std::getenv("WRKS_ADDRS");

    char* worker_ip = strtok(workers, ",");
    
    while (worker_ip != NULL) {
        this->workers.push_back(Worker(std::string(worker_ip)));
        worker_ip = strtok(NULL, ",");
    }

    // for(char* worker_ip = strtok(workers, ","); worker_ip != NULL; worker_ip = strtok(NULL, ",")){
    //     this->workers.push_back(Worker(std::string(worker_ip)));
    // }

    //TODO check ip_address against pattern

#ifdef DEBUG

    for(auto worker : this->workers) {
        Log::log_message("%s", LogLevel3, worker.get_ip());
    }

#endif // DEBUG
}
