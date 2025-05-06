// https://refactoring.guru/design-patterns/strategy/cpp/example

#include <arpa/inet.h>
#include <cstdint>
#include <cstdio>
#include <netinet/in.h>
#include <string>

#include "persistance_stratagies.h"
#include "src/logging/logger.h"
#include "src/mercury/mercury_engine.h"
#include "src/worker/worker.h"

ssize_t PersistanceStrategy::send_data(
    Mercury_Engine* mercury_engine,
    Worker&         destination_worker,
    const char*     file_path,
    void*           data,
    uint64_t        size) {

#ifdef DEBUG
    Log::log_message(LogLevel1, "GetInstance");
#endif // DEBUG

    return mercury_engine->run_my_rpc(
        destination_worker.server_ip_address,
        file_path,
        data,
        size
    );
}
