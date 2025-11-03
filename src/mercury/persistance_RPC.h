#ifndef __PERSISTANCE_RPC_H__
#define __PERSISTANCE_RPC_H__

#include "src/checkpoint_info/checkpoint_info.h"
#include "src/mercury/mercury_engine.h"

#include <cstdint>
#include <mercury.h>
#include <mercury_config.h>
#include <mercury_core_types.h>
#include <mercury_macros.h>
#include <mercury_proc_string.h>
#include <mercury_types.h>
#include <sys/types.h>

MERCURY_GEN_PROC(persistance_rpc_out_t, ((int32_t)(bytes_writen)))
MERCURY_GEN_PROC(
    persistance_rpc_in_t,
    ((uint64_t)(size))((int32_t)(shard_id))((hg_const_string_t)(file_path))((int32_t)(original_fd))((int32_t)(node_id))((int32_t)(flags))((hg_const_string_t)(mode))((int32_t)(optype))((hg_bulk_t)(bulk_handle)))

class PersistanceRPC {
  public:
    PersistanceRPC(Mercury_Engine* mercury_engine);
    ~PersistanceRPC();

    ssize_t run_persistance_RPC(
        const char*       server_address_string,
        hg_const_string_t file_path,
        void**            buffers,
        hg_size_t*        sizes,
        int               buffer_count,
        int32_t           original_fd,
        int32_t           self_node_id,
        int32_t           flags,
        hg_const_string_t mode,
        OperationType     optype,
        int               shard_id       = -1,
        bool              is_synchronous = true);

  private:
    hg_id_t         hg_id;
    Mercury_Engine* mercury_engine;

    // function triggered on remote when calling rpc
    static hg_return_t persistance_RPC(hg_handle_t handle);
    /* callback triggered upon receipt of rpc response */
    static hg_return_t persistance_request_completed_callback(const struct hg_cb_info* info);
    // callback triggered upon bompletion of bulk transfer
    static hg_return_t bulk_transfer_completed_callback(const struct hg_cb_info* info);
};

#endif //__PERSISTANCE_RPC_H__
