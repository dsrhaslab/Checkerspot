// https://refactoring.guru/design-patterns/strategy/cpp/example

#include <arpa/inet.h>
#include <netinet/in.h>
#include <string>

#include "persistance_stratagies.h"
#include "src/persistance_manager/persistance_manager.h"
#include "src/worker/worker.h"

void PersistanceStrategy::send_data(Worker destination_worker, std::string message) {
    int client = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (client < 0) {
        perror("error creating socket - send_exchange_request");
        return;
    }

    struct sockaddr_in server_addr;

    server_addr.sin_family      = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(destination_worker.server_ip_address);
    server_addr.sin_port        = htons(SERVER_PORT);

    char* buffer = (char*)malloc(sizeof(int) * 2 + 10 + 12);

    int x = 10;

    char* integer = static_cast<char*>(static_cast<void*>(&x));

    buffer[0] = integer[0];
    buffer[1] = integer[1];
    buffer[2] = integer[2];
    buffer[3] = integer[3];
    buffer[4] = integer[4];
    buffer[5] = integer[5];
    buffer[6] = integer[6];
    buffer[7] = integer[7];

    x = 12;

    integer = static_cast<char*>(static_cast<void*>(&x));

    buffer[8]  = integer[8];
    buffer[9]  = integer[9];
    buffer[10] = integer[10];
    buffer[11] = integer[11];
    buffer[12] = integer[12];
    buffer[13] = integer[13];
    buffer[14] = integer[14];
    buffer[15] = integer[15];

    char path[10]    = "aaaaaaaaa";
    char content[12] = "bbbbbbbbbbb";

    for (int i = 0; i < 10; i++) {
        buffer[16 + i] = path[i];
    }

    for (int i = 0; i < 11; i++) {
        buffer[16 + 10 + i] = content[i];
    }

    if (connect(client, (struct sockaddr*)&server_addr, sizeof(server_addr)) == 0) {

        send(client, message.c_str(), message.size(), 0);
    };
}
