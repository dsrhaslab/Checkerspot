#ifndef __PERSISTANCE_RPC_H__
#define __PERSISTANCE_RPC_H__

#include "src/mercury/mercury_engine.h"
#include <cstdint>
#include <cstdlib>
#include <mercury.h>
#include <mercury_config.h>
#include <mercury_core_types.h>
#include <mercury_macros.h>
#include <mercury_proc_string.h>
#include <mercury_types.h>
#include <sys/types.h>

MERCURY_GEN_PROC(my_rpc_out_t, ((int32_t)(bytes_writen)))
MERCURY_GEN_PROC(my_rpc_in_t, ((uint64_t)(size))((hg_const_string_t)(file_path))((hg_bulk_t)(bulk_handle)))

class PersistanceRPC {
public:
    PersistanceRPC(Mercury_Engine* mercury_engine);
    ~PersistanceRPC();

    // callback triggered upon receipt of rpc response
    static hg_return_t RPC_responce_callback(const struct hg_cb_info* info);

    // function triggered on remote when calling rpc
    static hg_return_t persist_data_RPC(hg_handle_t handle);

    // callback triggered upon completion of bulk transfer
    static hg_return_t bulk_transfer_completed_callback(const struct hg_cb_info* info);

    ssize_t run_persist_data_RPC(
        const char* server_address_string,
        const char* file_path,
        void* data,
        hg_size_t size
    );


private:

    hg_id_t hg_id;
    Mercury_Engine* mercury_engine;
    
};

#endif //__PERSISTANCE_RPC_H__
