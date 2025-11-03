#include "src/interface/passthrough/passthrough_handler_strategy.h"
#include "src/logging/logger.h"
#include "src/persistance_manager/persistance_manager.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_all_neighbours.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_neighbours_synch.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_all_neighbours_asynch.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_next_neighbour.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategies/persist_on_self.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategies/persist_pfs.h"
#include "src/persistance_manager/persistance_strategy/persistance_strategies/sharded_persist.h"
#include "src/storage_hierarchy/storage_hierarchy.h"
#include <cassert>
#include <string>

PassthroughStrategy::PassthroughStrategy() {

#ifdef DEBUG
    Log::log_message(LogLevel1, "PassthroughStrategy Constructor");
#endif // DEBUG

    this->persistance_manager = new PersistanceManager();

    assert(getenv("WRKS_ADDRS"));
    std::string persistance_option{getenv("PERSISTANCE_STRATEGY")};

    if (persistance_option == "pfs") {

        LOG(LogLevel1, "(PassthroughStrategy) setting strategy to persist on pfs")

        this->persistance_manager->setPersistanceStrategy(std::make_unique<PersistOnPFS>());

    } else if (persistance_option == "all_neighbours") {

        LOG(LogLevel1, "(PassthroughStrategy) setting strategy to persist on all neighbours")
        this->persistance_manager->setPersistanceStrategy(std::make_unique<PersistOnAllNeighbours>());

    } else if (persistance_option == "all_neighbours_asynch") {

        LOG(LogLevel1, "(PassthroughStrategy) setting strategy to persist on all neighbours asynch")
        this->persistance_manager->setPersistanceStrategy(std::make_unique<PersistOnAllNeighboursAsynch>());

    } else if (persistance_option == "next_neighbour") {

        LOG(LogLevel1, "(PassthroughStrategy) setting strategy to persist on next neighbour")
        this->persistance_manager->setPersistanceStrategy(std::make_unique<PersistOnNextNeighbour>());

    } else if (persistance_option == "neighbour_synch") {

        LOG(LogLevel1, "(PassthroughStrategy) setting strategy to persist on neighbours synch")
        this->persistance_manager->setPersistanceStrategy(std::make_unique<PersistOnNeighboursSynch>());

    } else if (persistance_option == "self") {

        LOG(LogLevel1, "(PassthroughStrategy) setting strategy to persist on slef(NLS)")
        this->persistance_manager->setPersistanceStrategy(std::make_unique<PersistOnSelf>());
    } else if (persistance_option == "sharded_persist") {

        LOG(LogLevel1, "(PassthroughStrategy) setting strategy to sharded persist")
        this->persistance_manager->setPersistanceStrategy(std::make_unique<ShardedPersist>());

    } else {

        printf("Please select a persistance strategy\n");
        printf("Available options:\n");
        printf("pfs:\n");
        printf("all_neighbours\n");
        printf("next_neighbour\n");
        printf("self");
        exit(0);
    }
}

PassthroughStrategy::~PassthroughStrategy() {
    delete this->persistance_manager;
}
