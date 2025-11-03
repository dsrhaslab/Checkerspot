#include "persistance_RPC.h"
#include "local/include/mercury.h"
#include "src/checkpoint_info/checkpoint_info.h"
#include "src/logging/logger.h"
#include "src/mercury/mercury_engine.h"
#include "src/operation_counter/operation_counter.h"
#include "src/storage_hierarchy/storage_hierarchy.h"

#include <cassert>
#include <cstdlib>
#include <cstring>
#include <mercury_bulk.h>
#include <mercury_core_types.h>
#include <mercury_macros.h>
#include <mercury_proc_string.h>
#include <mercury_types.h>
#include <pthread.h>
#include <sys/types.h>

static pthread_cond_t  done_cond  = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t done_mutex = PTHREAD_MUTEX_INITIALIZER;

static ssize_t bytes_writen = -1;

struct persistance_request_args_t {
    hg_bulk_t bulk_handle;
    bool      is_asynch;
    void**    buffers;
    int       buffer_count;
};

struct bulk_transfer_args_t {
    hg_handle_t       handle;
    hg_bulk_t         bulk_handle;
    void*             buffer;
    size_t            size;
    hg_const_string_t path;
    int32_t           original_fd;
    int32_t           node_id;
    int32_t           flags;
    hg_const_string_t mode;
    int32_t           optype;
    int               shard_id;
};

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
    hg_size_t*        sizes,
    int               buffer_count,
    int32_t           original_fd,
    int32_t           node_id,
    int32_t           flags,
    hg_const_string_t mode,
    OperationType     optype,
    int               shard_id,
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

    struct persistance_request_args_t* persistance_request_args;

    persistance_request_args = (persistance_request_args_t*)malloc(sizeof(persistance_request_args_t));

    ret = this->mercury_engine->address_lookup(server_address_string, &hg_server_address);
    assert(ret == 0);
    (void)ret;

    ret = this->mercury_engine->create_hg_handler(hg_server_address, hg_id, &handle);
    assert(ret == 0);
    (void)ret;

    void** buffers_local;
    if (!is_synchronous) {
        buffers_local = (void**)malloc(buffer_count * sizeof(void*));

        for (int i = 0; i < buffer_count; i++) {

            buffers_local[i] = malloc(sizes[i]);

            memcpy(buffers_local[i], buffers[i], sizes[i]);
        }

        persistance_request_args->buffers      = buffers_local;
        persistance_request_args->buffer_count = buffer_count;
        persistance_request_args->is_asynch    = true;

    } else {
        buffers_local                          = buffers;
        persistance_request_args->buffers      = NULL;
        persistance_request_args->buffer_count = -1;
        persistance_request_args->is_asynch    = false;
    }

    ret = this->mercury_engine->create_bulk_hg_handler(
        buffers_local,
        sizes,
        buffer_count,
        &in.bulk_handle);
    assert(ret == 0);
    (void)ret;

    hg_size_t total_size = 0;
    for (int i = 0; i < buffer_count; i++) {
        total_size += sizes[i];
    }

    LOG(LogLevel3, "(PersistanceRPC) sending with total size: %lu", total_size);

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
    in.shard_id    = shard_id;

    persistance_request_args->bulk_handle = in.bulk_handle;

    LOG(LogLevel2, "(PersistanceRPC) forwarding rpc")

    ret = HG_Forward(handle, this->persistance_request_completed_callback, persistance_request_args, &in);
    assert(ret == 0);
    (void)ret;

    this->mercury_engine->hg_engine_addr_free(hg_server_address);

    if (is_synchronous) {

        LOG(LogLevel2, "(PersistanceRPC) waiting on thread")
        pthread_mutex_lock(&done_mutex);
        pthread_cond_wait(&done_cond, &done_mutex);
        pthread_mutex_unlock(&done_mutex);
        LOG(LogLevel2, "(PersistanceRPC) done wainting on thread")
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
    Log::log_message(LogLevel2, "(PersistanceRPC) Got RPC request with file path: %s, size %lu", in.file_path, in.size);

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

    struct bulk_transfer_args_t* bulk_transfer_args;
    bulk_transfer_args = (bulk_transfer_args_t*)malloc(sizeof(bulk_transfer_args_t));

    bulk_transfer_args->handle      = handle;
    bulk_transfer_args->bulk_handle = bulk_handle;
    bulk_transfer_args->buffer      = buffer;
    bulk_transfer_args->size        = in.size;
    bulk_transfer_args->path        = in.file_path;
    bulk_transfer_args->original_fd = in.original_fd;
    bulk_transfer_args->node_id     = in.node_id;
    bulk_transfer_args->flags       = in.flags;
    bulk_transfer_args->mode        = in.mode;
    bulk_transfer_args->optype      = in.optype;
    bulk_transfer_args->shard_id    = in.shard_id;

    /* initiate bulk transfer from client to server */
    ret = HG_Bulk_transfer(
        hgi->context,
        PersistanceRPC::bulk_transfer_completed_callback,
        bulk_transfer_args,
        HG_BULK_PULL,
        hgi->addr,
        in.bulk_handle,
        0,
        bulk_handle,
        0,
        in.size,
        HG_OP_ID_IGNORE);

    LOG(LogLevel3, "(PersistanceRPC) bulk transfer issued")

    bulk_in_progress[in.file_path].first++;

    assert(ret == 0);
    (void)ret;

    return hg_return(0);
}

/* callback triggered upon receipt of rpc response */
hg_return_t PersistanceRPC::persistance_request_completed_callback(const struct hg_cb_info* info) {

    persistance_rpc_out_t out;
    hg_return_t           ret;

    struct persistance_request_args_t* args;
    args = (persistance_request_args_t*)info->arg;

    assert(info->ret == HG_SUCCESS);

    /* decode response */
    ret = HG_Get_output(info->info.forward.handle, &out);
    assert(ret == 0);
    (void)ret;

    bytes_writen = out.bytes_writen;

    LOG(LogLevel2, "(PersistanceRPC) Got response ret: %d", out.bytes_writen)

#ifdef LOG_BYTES
    OperationCounter::getInstance().register_operation(REMOTE_NLS, out.bytes_writen);
#endif // LOG_BYTES

    if (args->is_asynch) {
        for (int i = 0; i < args->buffer_count; i++) {
            free(args->buffers[i]);
        }
    }

    // free resources associated with mercury_state
    HG_Bulk_free(args->bulk_handle);

    HG_Free_output(info->info.forward.handle, &out);
    HG_Destroy(info->info.forward.handle);

    if (!args->is_asynch) {
        LOG(LogLevel1, "(PersistanceRPC) signaling thread")
        pthread_cond_signal(&done_cond);
    }

    free(args);

    return HG_SUCCESS;
}

/* callback triggered upon completion of bulk transfer */
hg_return_t PersistanceRPC::bulk_transfer_completed_callback(const struct hg_cb_info* info) {

    LOG(LogLevel1, "(PersistanceRPC) getting state")

    struct bulk_transfer_args_t* args = (bulk_transfer_args_t*)info->arg;

    LOG(LogLevel1, "(PersistanceRPC) received bulk transfer with size: %d", args->size)
    LOG(LogLevel1, "(PersistanceRPC) received bulk transfer with shard: %d", args->shard_id)

    ssize_t bytes_writen = StorageHierarchy::getInstance().store(
        &args->buffer,
        &args->size,
        1,
        args->original_fd,
        args->node_id,
        args->path,
        args->flags,
        args->mode,
        OperationType(args->optype),
        args->shard_id);

    assert(bytes_writen != -1);

    bulk_in_progress[args->path].first--;

    persistance_rpc_out_t out;

    out.bytes_writen = bytes_writen;

    HG_Respond(args->handle, NULL, NULL, &out);

    HG_Bulk_free(args->bulk_handle);
    HG_Destroy(args->handle);
    free(args->buffer);

    if (bulk_in_progress[args->path].first == 0) {
        if (bulk_in_progress[args->path].second) {

            LOG(LogLevel2, "(PersistanceRPC) executing close RPC for path: %s", args->path)

            int close_return = StorageHierarchy::getInstance().close_checkpoint_fd(
                args->original_fd,
                args->path);

            bulk_in_progress[args->path].second = false;
        }
    }

    free(args);

    return hg_return(0);
}
