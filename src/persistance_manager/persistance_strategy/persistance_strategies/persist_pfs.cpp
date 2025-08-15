

#include "persist_pfs.h"
#include "src/interface/headers.h"
#include "src/logging/logger.h"
#include "src/storage_hierarchy/storage_hierarchy.h"

#include <cstddef>
#include <dlfcn.h>
#include <sys/types.h>
#include <vector>

int PersistOnPFS::close_checkpoint_fd(
    CloseFDOnTargetRPC*   close_fd_on_target_RPC,
    std::vector<Worker*>& worker_vector,
    uint                  self_worker_index,
    int                   original_fd,
    int                   node_id) {

    LOG(LogLevel3, "(PersistOnSelf) close_checkpoint_fd")

    //close_checkpoint_fd is a nop because the fd on the pfs is always closed imidiatly in the insterface
    //closeing it here would result in a double close

    return 0;
}

ssize_t PersistOnPFS::persist(
    PersistanceRPC*       persistance_RPC,
    std::vector<Worker*>& worker_vector,
    uint                  self_worker_index,
    CheckpointInfo*       checkpoint_info,
    void**                buffers,
    size_t*               sizes,
    int                   buffer_count,
    int                   original_fd,
    int                   node_id) {

    struct iovec iov[buffer_count];

    for (int i = 0; i < buffer_count; ++i) {
        iov[i].iov_base = buffers[i];
        iov[i].iov_len  = sizes[i];
    }

    return ((libc_write_t)dlsym(RTLD_NEXT, "writev"))(
        original_fd,
        iov,
        buffer_count);
}
