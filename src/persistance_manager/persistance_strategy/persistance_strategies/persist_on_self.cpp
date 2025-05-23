

#include "src/mercury/mercury_state.h"
#include "src/mercury/persistance_RPC.h"
#include "persist_on_self.h"
#include "src/storage_hierarchy/storage_hierarchy.h"
#include "src/mercury/mercury_state.h"

#include <sys/types.h>
#include <vector>

ssize_t PersistOnSelf::persist(
        PersistanceRPC*      persistance_RPC,
        std::vector<Worker>& worker_vector,
        uint                 self_worker_index,
        const char*          path,
        void*                data,
        uint64_t             size)
{
    MercuryState* mercury_state = new MercuryState(data, size, path);

    ssize_t bytes_writen = StorageHierarchy::store(mercury_state);

    delete mercury_state;

    return bytes_writen;
}
