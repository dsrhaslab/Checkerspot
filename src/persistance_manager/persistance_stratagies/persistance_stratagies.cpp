// https://refactoring.guru/design-patterns/strategy/cpp/example

#include <arpa/inet.h>
#include <cstdint>
#include <cstdio>
#include <netinet/in.h>
#include <string>

#include "persistance_stratagies.h"
#include "src/logging/logger.h"
#include "src/worker/worker.h"

ssize_t PersistanceStrategy::send_data(
    PersistanceRPC* persistance_rpc,
    Worker&         destination_worker,
    const char*     file_path,
    void*           data,
    uint64_t        size) {

#ifdef DEBUG
    Log::log_message(LogLevel1, "GetInstance");
#endif // DEBUG

    return persistance_rpc->run_persist_data_RPC(
        destination_worker.server_ip_address,
        file_path,
        data,
        size
    );
}
