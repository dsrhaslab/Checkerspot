#ifndef __CLOSE_FD_ON_TARGET_RPC_H__
#define __CLOSE_FD_ON_TARGET_RPC_H__

#include "src/mercury/mercury_engine.h"

#include <mercury_core_types.h>
#include <cstdint>
#include <cstdlib>
#include <mercury.h>
#include <mercury_config.h>
#include <mercury_core_types.h>
#include <mercury_macros.h>
#include <mercury_proc_string.h>
#include <mercury_types.h>
#include <mutex>
#include <sys/types.h>

MERCURY_GEN_PROC(close_fd_on_target_rpc_out_t, ((int32_t)(return_value)))
MERCURY_GEN_PROC(close_fd_on_target_rpc_in_t, ((int32_t)(original_fd))((int32_t)(source_node_id)))

class CloseFDOnTargetRPC{
public:
    CloseFDOnTargetRPC(Mercury_Engine* mercury_engine);
    ~CloseFDOnTargetRPC();

    ssize_t run_close_checkpoint_on_target_RPC(
        const char* svr_addr_str,
        int original_fd,
        int source_node_id
    );
    
private:

    std::mutex mutex;
    hg_id_t hg_id;
    Mercury_Engine* mercury_engine;

    // function triggered on remote when calling rpc
    static hg_return_t close_fd_on_target_RPC(hg_handle_t handle);
    /* callback triggered upon receipt of rpc response */
    static hg_return_t close_fd_on_target_completed_callback(const struct hg_cb_info* info);

};

#endif //__CLOSE_FD_ON_TARGET_RPC_H__




