#include "src/interface/passthrough/passthrough_handler_strategy.h"
#include "src/logging/logger.h"
#include "src/persistance_manager/persistance_manager.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_next_neighbour.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_self.h"
#include <cassert>

PassthroughStrategy::PassthroughStrategy() {

#ifdef DEBUG
    Log::log_message(LogLevel1, "PassthroughStrategy Constructor");
#endif // DEBUG

    this->persistance_manager = new PersistanceManager();
    this->persistance_manager->setPersistanceStrategy(std::make_unique<PersistOnNextNeighbour>());
}
