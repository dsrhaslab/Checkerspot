// https://refactoring.guru/design-patterns/strategy/cpp/example

#include <arpa/inet.h>
#include <netinet/in.h>
#include <string>

#include "persistance_stratagies.h"
#include "src/worker/worker.h"

#define SENDER_PORT 2000

void PersistanceStrategy::send_data(Worker destination_worker, std::string message) {
        int client = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

        if (client < 0) {
            perror("error creating socket - send_exchange_request");
            return;
        }

        struct sockaddr_in server_addr;

        server_addr.sin_family      = AF_INET;
        server_addr.sin_addr.s_addr = inet_addr(destination_worker.get_ip().c_str());
        server_addr.sin_port        = htons(SENDER_PORT);

        if (connect(client, (struct sockaddr*)&server_addr, sizeof(server_addr)) == 0) {

            send(client, message.c_str(), message.size(), 0);
        };
    }

