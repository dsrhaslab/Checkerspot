#include "src/interface/passthrough/passthrough_handler_strategy.h"
#include "src/logging/logger.h"
#include "src/persistance_manager/persistance_manager.h"
#include "src/persistance_manager/persistance_stratagies/persist_on_all_neighbours/persist_on_all_neighbours.h"

PassthroughStrategy::PassthroughStrategy() {

    unsetenv("LD_PRELOAD");

#ifdef DEBUG
    Log::log_message(LogLevel1, "PassthroughStrategy Constructor");
#endif // DEBUG
    this->persistance_manager = new PersistanceManager();
    this->persistance_manager->setPersistanceStrategy(std::make_unique<PersistOnAllNeighbours>());
}

void PassthroughStrategy::initialize(){
}
