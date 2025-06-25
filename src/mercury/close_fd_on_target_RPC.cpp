#include "close_fd_on_target_RPC.h"
#include "src/logging/logger.h"
#include "src/mercury/mercury_engine.h"
#include "src/storage_hierarchy/storage_hierarchy.h"

#include <cassert>
#include <mercury_macros.h>
#include <mercury_types.h>
#include <mutex>
#include <pthread.h>

static pthread_cond_t  done_cond_close  = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t done_mutex_close = PTHREAD_MUTEX_INITIALIZER;

CloseFDOnTargetRPC::CloseFDOnTargetRPC(Mercury_Engine* mercury_engine) {

    this->mercury_engine = mercury_engine;

    this->hg_id = MERCURY_REGISTER(
        mercury_engine->hg_class,
        "close_fd_on_target_rpc",
        close_fd_on_target_rpc_in_t,
        close_fd_on_target_rpc_out_t,
        CloseFDOnTargetRPC::close_fd_on_target_RPC);
}

CloseFDOnTargetRPC::~CloseFDOnTargetRPC() {
    // HG_Deregister(this->mercury_engine->hg_class, this->hg_id);
}

ssize_t CloseFDOnTargetRPC::run_close_checkpoint_on_target_RPC(const char* server_address_string, int original_fd, int node_id) {

    close_fd_on_target_rpc_in_t in;
    const struct hg_info*       hgi;
    hg_return_t                 ret;

#ifdef DEBUG
    // mercury_engine->hg_engine_print_self_addr();
#endif // DEBUG

    hg_addr_t   hg_server_address;
    hg_handle_t handle;

    ret = this->mercury_engine->address_lookup(server_address_string, &hg_server_address);
    assert(ret == 0);
    (void)ret;

    ret = this->mercury_engine->create_hg_handler(hg_server_address, hg_id, &handle);
    assert(ret == 0);
    (void)ret;

    /* Send rpc. Note that we are also transmitting the bulk handle in the
     * input struct.  It was set above.
     */
    in.original_fd    = original_fd;
    in.source_node_id = node_id;

#ifdef DEBUG
    Log::log_message(LogLevel2, "(CloseFDOnTargetRPC) Forwarding close checkpoint rpc with original_fd: %d, and node_id: %d", original_fd, node_id);
#endif // DEBUG

    ret = HG_Forward(handle, this->close_fd_on_target_completed_callback, NULL, &in);
    assert(ret == 0);
    (void)ret;

    this->mercury_engine->hg_engine_addr_free(hg_server_address);

    // close RPC runs asynchrounously on client

    pthread_cond_wait(&done_cond_close, &done_mutex_close);

    return 0;
}

hg_return_t CloseFDOnTargetRPC::close_fd_on_target_RPC(hg_handle_t handle) {

    hg_return_t                 ret;
    close_fd_on_target_rpc_in_t in;

    /* decode input */
    ret = HG_Get_input(handle, &in);
    assert(ret == HG_SUCCESS);

#ifdef DEBUG
    Log::log_message(LogLevel1, "(CloseFDOnTargetRPC) Got close RPC request with original_fd: %d, and source_node_id: %d", in.original_fd, in.source_node_id);
#endif // DEBUG

    StorageHierarchy::getInstance().close_checkpoint_fd(in.original_fd, in.source_node_id);

    HG_Respond(handle, NULL, NULL, NULL);

    return hg_return(0);
}

/* callback triggered upon receipt of rpc response */
hg_return_t CloseFDOnTargetRPC::close_fd_on_target_completed_callback(const struct hg_cb_info* info) {

    // close_fd_on_target_rpc_out_t out;
    hg_return_t ret;

    assert(info->ret == HG_SUCCESS);

    /* decode response */
    // ret = HG_Get_output(info->info.forward.handle, &out);
    // assert(ret == 0);
    // (void)ret;

    // return_value = out.bytes_writen;

#ifdef DEBUG
    Log::log_message(LogLevel2, "(CloseFDOnTargetRPC) Got response");
#endif // DEBUG

    // HG_Free_output(info->info.forward.handle, &out);
    HG_Destroy(info->info.forward.handle);

    pthread_cond_signal(&done_cond_close);

    return HG_SUCCESS;
}
