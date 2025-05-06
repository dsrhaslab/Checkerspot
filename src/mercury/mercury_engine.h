#ifndef __MERCURY_ENGINE_H
#define __MERCURY_ENGINE_H

#include <cstdint>
#include <cstdlib>
#include <mercury.h>
#include <mercury_config.h>
#include <mercury_core_types.h>
#include <mercury_macros.h>
#include <mercury_proc_string.h>
#include <mercury_types.h>
#include <sys/types.h>

// MERCURY_GEN_PROC(my_rpc_out_t, ((int32_t)(bytes_writen)))
// MERCURY_GEN_PROC(my_rpc_in_t, ((uint64_t)(size))((hg_const_string_t)(file_path))((hg_bulk_t)(bulk_handle)))

class Mercury_Engine {

  public:
    Mercury_Engine(const char* local_addr, hg_bool_t listen);

    ~Mercury_Engine();

    /* dedicated thread function to drive Mercury progress */
    static void* hg_progress_fn(void* foo);

    // trigger rpc on remote
    // ssize_t run_my_rpc(const char* svr_addr_str, const char* file_path, void* data, uint64_t size);
    void hg_engine_print_self_addr(void);
    void create_persist_RPC_handle(const char* server_address_string, hg_id_t hg_id, hg_handle_t* handle, hg_addr_t* hg_server_address);
    void create_bulk_transfer_handle(void* data, hg_size_t size, hg_bulk_t* bulk_transfer_handle);
    void hg_engine_addr_free(hg_addr_t address);

    hg_class_t* hg_class;

  private:
    hg_context_t* hg_context;
    pthread_t     hg_progress_tid;

    /* callback triggered upon receipt of rpc response */
    // static hg_return_t my_rpc_cb(const struct hg_cb_info* info);
    //
    // // function triggered on remote when calling rpc
    // static hg_return_t my_rpc_handler(hg_handle_t handle);
    //
    // // callback triggered upon bompletion of bulk transfer
    // static hg_return_t my_rpc_handler_bulk_cb(const struct hg_cb_info* info);
};

#endif // __MERCURY_ENGINE_H
