
#include <arpa/inet.h>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <netdb.h>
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

void PersistanceManager::task() {

    int server_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (server_socket == -1) {
        std::cerr << "Failed to create socket descriptor" << std::endl;
        return;
    }

#ifdef DEBUG
    Log::log_message("created socket", LogLevel1);
#endif // DEBUG

    struct sockaddr_in client_address;
    int                c_size = sizeof(client_address);
    struct sockaddr_in address;

    address.sin_family      = AF_INET;
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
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
    Log::log_message("listen running", LogLevel1);
#endif // DEBUG

    while (true) {
        int client = accept(server_socket, (struct sockaddr*)&client_address, (socklen_t*)&c_size);

#ifdef DEBUG
        Log::log_message("accepted client", LogLevel1);
#endif // DEBUG

        //TODO simply printing received message

        char buffer[1024];

        int received_size = recv(client, buffer, sizeof(char) * 1024, 0);

        std::string message(buffer);

        fprintf(stderr, "%s\n", message.c_str());
    }
}

bool PersistanceManager::launch_listener_thread() {

    this->listener_thread = std::thread(this->task);

    this->listener_thread.detach();

    return true;
}
