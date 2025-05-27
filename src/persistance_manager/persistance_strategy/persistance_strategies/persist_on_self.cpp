

#include "persist_on_self.h"
#include "src/mercury/mercury_state.h"
#include "src/mercury/persistance_RPC.h"
#include "src/storage_hierarchy/storage_hierarchy.h"

#include <sys/types.h>
#include <vector>

int PersistOnSelf::close_checkpoint_fd(const char* path){

    MercuryState mercury_state(path);

    return StorageHierarchy::getInstance().close_checkpoint_fd(&mercury_state);
}

ssize_t PersistOnSelf::persist(
    PersistanceRPC*      persistance_RPC,
    std::vector<Worker>& worker_vector,
    uint                 self_worker_index,
    CheckpointInfo*      checkpoint_info,
    void*                data,
    uint64_t             size) {

    MercuryState mercury_state(data, size, checkpoint_info->path);

    ssize_t bytes_writen;

    if (checkpoint_info->operation == FOPEN){
        bytes_writen = StorageHierarchy::getInstance().store(&mercury_state, checkpoint_info->mode);
    }else if (checkpoint_info->operation == OPEN){
        bytes_writen = StorageHierarchy::getInstance().store(&mercury_state, checkpoint_info->flags);
    }

    return bytes_writen;
}
