// https://refactoring.guru/design-patterns/strategy/cpp/example

#include <arpa/inet.h>
#include <netinet/in.h>
#include <string>

#include "persistance_stratagies.h"
#include "src/worker/worker.h"
#include "src/mercury/mercury_engine.h"
#include "src/logging/logger.h"

void PersistanceStrategy::send_data(Worker destination_worker, std::string message) {
    #ifdef DEBUG
        Log::log_message(LogLevel1, "GetInstance");
    #endif //DEBUG 
    Mercury_Engine::GetInstance()->run_my_rpc(destination_worker.server_ip_address, 12, message);
}
