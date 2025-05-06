#include "persistance_rpc.h"
#include "mercury_state.h"
#include "src/logging/logger.h"
#include "src/mercury/mercury_engine.h"
#include "src/storage_hierarchy/storage_hierarchy.h"

#include <cassert>
#include <mercury_types.h>
#include <pthread.h>
#include <cstdlib>
#include <mercury.h>
#include <mercury_config.h>
#include <mercury_core_types.h>
#include <mercury_macros.h>
#include <mercury_proc_string.h>
#include <mercury_types.h>
#include <sys/types.h>

static pthread_cond_t  done_cond  = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t done_mutex = PTHREAD_MUTEX_INITIALIZER;

static ssize_t bytes_writen = -1;

PersistanceRPC::PersistanceRPC(Mercury_Engine* mercury_engine){

   this->mercury_engine = mercury_engine; 

   this->hg_id = MERCURY_REGISTER(this->mercury_engine->hg_class, "my_rpc", my_rpc_in_t, my_rpc_out_t, PersistanceRPC::persist_data_RPC);

}

PersistanceRPC::~PersistanceRPC(){
    HG_Deregister(this->mercury_engine->hg_class, this->hg_id);
}

ssize_t PersistanceRPC::run_persist_data_RPC(
    const char*     server_address_string,
    const char*     file_path,
    void*           data,
    hg_size_t       size) {

    my_rpc_in_t           in;
    const struct hg_info* hgi;
    hg_return_t           ret;

    hg_handle_t persistance_rpc_handle;
    hg_addr_t hg_server_address;
    this->mercury_engine->create_persist_RPC_handle(
        server_address_string,
        this->hg_id,
        &persistance_rpc_handle,
        &hg_server_address
    );

    hg_bulk_t bulk_transfer_handle;
    this->mercury_engine->create_bulk_transfer_handle(data, size, &bulk_transfer_handle);

    /* Send rpc. Note that we are also transmitting the bulk handle in the
     * input struct.  It was set above.
     */
    in.file_path = file_path;
    in.size      = size;

#ifdef DEBUG
    Log::log_message(LogLevel2, "forwarding rpc");
#endif // DEBUG
       //
    MercuryState* mercury_state = new MercuryState(data, in.bulk_handle);

    ret = HG_Forward(
        persistance_rpc_handle,
        PersistanceRPC::RPC_responce_callback,
        mercury_state,
        &in
    );
    assert(ret == 0);
    (void)ret;

    mercury_engine->hg_engine_addr_free(hg_server_address);

    pthread_cond_wait(&done_cond, &done_mutex);

    return bytes_writen;
}

/* callback triggered upon receipt of rpc response */
hg_return_t PersistanceRPC::RPC_responce_callback(const struct hg_cb_info* info) {
    my_rpc_out_t out;
    hg_return_t  ret;

    MercuryState* mercury_state = (MercuryState*)info->arg;

    assert(info->ret == HG_SUCCESS);

    /* decode response */
    ret = HG_Get_output(info->info.forward.handle, &out);
    assert(ret == 0);
    (void)ret;

    bytes_writen = out.bytes_writen;

#ifdef DEBUG
    Log::log_message(LogLevel2, "Got response ret: %d\n", out.bytes_writen);
#endif // DEBUG

    // free resources associated with mercury_state
    delete mercury_state;

    HG_Free_output(info->info.forward.handle, &out);
    HG_Destroy(info->info.forward.handle);

    pthread_cond_signal(&done_cond);

    return HG_SUCCESS;
}

hg_return_t PersistanceRPC::persist_data_RPC(hg_handle_t handle) {

    hg_return_t ret;
    my_rpc_in_t in;
    hg_bulk_t   bulk_handle;

    /* decode input */
    ret = HG_Get_input(handle, &in);
    assert(ret == HG_SUCCESS);

#ifdef DEBUG
    Log::log_message(LogLevel1, "Got RPC request with file path: %s and size %lu\n", in.file_path, in.size);
#endif // DEBUG

    const struct hg_info* hgi;

    hgi = HG_Get_info(handle);
    assert(hgi);

    void* buffer = calloc(1, in.size);

    ret = HG_Bulk_create(
        hgi->hg_class,
        1,
        &buffer,
        &in.size,
        HG_BULK_WRITE_ONLY,
        &bulk_handle);
    assert(ret == 0);

    MercuryState* mercury_state = new MercuryState(handle, buffer, in.size, in.file_path);

    /* initiate bulk transfer from client to server */
    ret = HG_Bulk_transfer(
        hgi->context,
        PersistanceRPC::bulk_transfer_completed_callback,
        mercury_state,
        HG_BULK_PULL,
        hgi->addr,
        in.bulk_handle,
        0,
        bulk_handle,
        0,
        in.size,
        HG_OP_ID_IGNORE);

    assert(ret == 0);
    (void)ret;

    return hg_return(0);
}

hg_return_t PersistanceRPC::bulk_transfer_completed_callback(const struct hg_cb_info* info) {

    MercuryState* mercury_state = (MercuryState*)info->arg;

#ifdef DEBUG
    Log::log_message(LogLevel1, "received bulk transfer with data: %s", mercury_state->buffer);
#endif // DEBUG

    ssize_t bytes_writen = StorageHierarchy::store(mercury_state);

    my_rpc_out_t out;

    out.bytes_writen = bytes_writen;

    HG_Respond(mercury_state->handle, NULL, NULL, &out);

    delete mercury_state;

    return hg_return(0);
}
