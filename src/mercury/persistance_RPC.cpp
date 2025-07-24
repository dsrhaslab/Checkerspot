#include "persistance_RPC.h"
#include "src/checkpoint_info/checkpoint_info.h"
#include "src/logging/logger.h"
#include "src/mercury/mercury_engine.h"
#include "src/mercury/mercury_state.h"
#include "src/storage_hierarchy/storage_hierarchy.h"

#include <cassert>
#include <mercury_core_types.h>
#include <mercury_macros.h>
#include <mercury_proc_string.h>
#include <mercury_types.h>
#include <pthread.h>
#include <sys/types.h>

static pthread_cond_t  done_cond  = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t done_mutex = PTHREAD_MUTEX_INITIALIZER;

static ssize_t bytes_writen = -1;

PersistanceRPC::PersistanceRPC(Mercury_Engine* mercury_engine) {

    this->mercury_engine = mercury_engine;

    this->hg_id = MERCURY_REGISTER(
        mercury_engine->hg_class,
        "persistance_rpc",
        persistance_rpc_in_t,
        persistance_rpc_out_t,
        PersistanceRPC::persistance_RPC);
}

PersistanceRPC::~PersistanceRPC() {

    HG_Deregister(this->mercury_engine->hg_class, this->hg_id);
}

ssize_t PersistanceRPC::run_persistance_RPC(
    const char*       server_address_string,
    hg_const_string_t file_path,
    void**            buffers,
    hg_size_t*         sizes,
    int               buffer_count,
    int32_t           original_fd,
    int32_t           node_id,
    int32_t           flags,
    hg_const_string_t mode,
    OperationType     optype,
    bool              is_synchronous) {

#ifdef DEBUG

    Log::log_message(LogLevel3, "(PersistanceRPC) run_persistance_RPC called with file_path: %s", file_path);

    if (optype == FOPEN) {
        Log::log_message(LogLevel3, "(PersistanceRPC) called with fopen");
    } else if (optype == OPEN) {
        Log::log_message(LogLevel3, "(PersistanceRPC) called with open");
    }
#endif // DEBUG

    LOG(LogLevel3, "(PersistanceRPC) buffer_count: %d", buffer_count)

    persistance_rpc_in_t  in;
    const struct hg_info* hgi;
    hg_return_t           ret;

    // mercury_engine->hg_engine_print_self_addr();

    hg_addr_t   hg_server_address;
    hg_handle_t handle;

    ret = this->mercury_engine->address_lookup(server_address_string, &hg_server_address);
    assert(ret == 0);
    (void)ret;

    ret = this->mercury_engine->create_hg_handler(hg_server_address, hg_id, &handle);
    assert(ret == 0);
    (void)ret;

    ret = this->mercury_engine->create_bulk_hg_handler(
        buffers,
        sizes,
        buffer_count,
        &in.bulk_handle
    );
    assert(ret == 0);
    (void)ret;

    hg_size_t total_size = 0;
    for(int i = 0; i < buffer_count; i++){
        total_size += sizes[i];
    }

    LOG(LogLevel3,"(PersistanceRPC) sending with total size: %lu", total_size);

    /* Send rpc. Note that we are also transmitting the bulk handle in the
     * input struct.  It was set above.
     */
    in.file_path   = file_path;
    in.size        = total_size;
    in.original_fd = original_fd;
    in.node_id     = node_id;
    in.flags       = flags;
    in.mode        = mode;
    in.optype      = optype;

    MercuryState* mercury_state = new MercuryState(in.bulk_handle);

    LOG(LogLevel2, "(PersistanceRPC) forwarding rpc")

    ret = HG_Forward(handle, this->persistance_request_completed_callback, mercury_state, &in);
    assert(ret == 0);
    (void)ret;

    this->mercury_engine->hg_engine_addr_free(hg_server_address);

    if (is_synchronous) {
        pthread_cond_wait(&done_cond, &done_mutex);
    }

    return bytes_writen;
}

hg_return_t PersistanceRPC::persistance_RPC(hg_handle_t handle) {

    hg_return_t          ret;
    persistance_rpc_in_t in;
    hg_bulk_t            bulk_handle;

    /* decode input */
    ret = HG_Get_input(handle, &in);
    assert(ret == HG_SUCCESS);

#ifdef DEBUG
    Log::log_message(LogLevel2, "(PersistanceRPC) Got RPC request with file path: %s, size %lu\n", in.file_path, in.size);

    if (in.optype == FOPEN) {
        Log::log_message(LogLevel3, "(PersistanceRPC) Got RPC request with optype fopen");
    } else if (in.optype == OPEN) {
        Log::log_message(LogLevel3, "(PersistanceRPC) Got RPC request with optype open");
    }

#endif // DEBUG

    const struct hg_info* hgi;

    hgi = HG_Get_info(handle);
    assert(hgi);

    void* buffer = malloc(in.size);

    ret = HG_Bulk_create(
        hgi->hg_class,
        1,
        &buffer,
        &in.size,
        HG_BULK_WRITE_ONLY,
        &bulk_handle);
    assert(ret == 0);

    LOG(LogLevel3, "(PersistanceRPC) created bulk_handle")

    MercuryState* mercury_state = new MercuryState(
        handle,
        bulk_handle,
        buffer,
        in.size,
        in.file_path,
        in.original_fd,
        in.node_id,
        in.flags,
        in.mode,
        in.optype);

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

    LOG(LogLevel3, "(PersistanceRPC) bulk transfer issued")

    assert(ret == 0);
    (void)ret;

    return hg_return(0);
}

/* callback triggered upon receipt of rpc response */
hg_return_t PersistanceRPC::persistance_request_completed_callback(const struct hg_cb_info* info) {

    persistance_rpc_out_t out;
    hg_return_t           ret;

    MercuryState* mercury_state = (MercuryState*)info->arg;

    assert(info->ret == HG_SUCCESS);

    /* decode response */
    ret = HG_Get_output(info->info.forward.handle, &out);
    assert(ret == 0);
    (void)ret;

    bytes_writen = out.bytes_writen;

    LOG(LogLevel2, "(PersistanceRPC) Got response ret: %d\n", out.bytes_writen)

    HG_Free_output(info->info.forward.handle, &out);
    HG_Destroy(info->info.forward.handle);

    // free resources associated with mercury_state
    delete mercury_state;

    pthread_cond_signal(&done_cond);

    return HG_SUCCESS;
}

/* callback triggered upon completion of bulk transfer */
hg_return_t PersistanceRPC::bulk_transfer_completed_callback(const struct hg_cb_info* info) {

    LOG(LogLevel1, "(PersistanceRPC) getting state")

    MercuryState* mercury_state = (MercuryState*)info->arg;

    LOG(LogLevel1, "(PersistanceRPC) received bulk transfer with size: %d", mercury_state->size)

    ssize_t bytes_writen = StorageHierarchy::getInstance().store(mercury_state);

    assert(bytes_writen != -1);

    persistance_rpc_out_t out;

    out.bytes_writen = bytes_writen;

    HG_Respond(mercury_state->handle, NULL, NULL, &out);

    delete mercury_state;

    return hg_return(0);
}
