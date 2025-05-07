#include "mercury_engine.h"
#include "mercury_state.h"
#include "src/logging/logger.h"
#include "src/storage_hierarchy/storage_hierarchy.h"

#include <aio.h>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <mercury.h>
#include <mercury_bulk.h>
#include <mercury_config.h>
#include <mercury_core_types.h>
#include <mercury_macros.h>
#include <mercury_types.h>
#include <pthread.h>
#include <stdio.h>
#include <string>
#include <sys/types.h>
#include <unistd.h>

// Mercury_Engine* Mercury_Engine::mercury_engine_ = nullptr;

static bool hg_progress_shutdown_flag = false;
static pthread_cond_t done_cond = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t done_mutex = PTHREAD_MUTEX_INITIALIZER;

static ssize_t bytes_writen = -1;

Mercury_Engine::Mercury_Engine(const char* self_ip, hg_bool_t listen) {

#ifdef DEBUG
    Log::log_message(LogLevel3, "Mercury_Engine constructor");
#endif // DEBUG

    this->hg_class = HG_Init(self_ip, listen);

    assert(this->hg_class);

    this->hg_context = HG_Context_create(this->hg_class);

    assert(this->hg_context);

    this->hg_id = MERCURY_REGISTER(this->hg_class, "persistance_rpc", my_rpc_in_t, my_rpc_out_t, this->persistance_RPC);

    int ret = pthread_create(&this->hg_progress_tid, NULL, this->hg_progress_fn, this->hg_context);

    assert(ret == 0);
}

Mercury_Engine::~Mercury_Engine() {
    int ret;

    /* tell progress thread to wrap things up */
    hg_progress_shutdown_flag = true;

    /* wait for it to shutdown cleanly */
    ret = pthread_join(this->hg_progress_tid, NULL);
    assert(ret == 0);
    (void)ret;

    HG_Deregister(this->hg_class, this->hg_id);

    HG_Context_destroy(this->hg_context);

    HG_Finalize(this->hg_class);

    return;
}

void Mercury_Engine::hg_engine_addr_free(hg_addr_t address) {
    hg_return_t ret;

    ret = HG_Addr_free(this->hg_class, address);
    assert(ret == HG_SUCCESS);
    return;
}

void* Mercury_Engine::hg_progress_fn(void* foo) {

    hg_return_t  ret;
    unsigned int actual_count;
    (void)foo;

    // very weird line from example code used here
    //  TODO better understand utilization
    hg_context_t* hg_context = (hg_context_t*)foo;

    while (!hg_progress_shutdown_flag) {
        do {
            ret = HG_Trigger(hg_context, 0, 1, &actual_count);
        } while ((ret == HG_SUCCESS) && actual_count && !hg_progress_shutdown_flag);
        if (!hg_progress_shutdown_flag) {
            HG_Progress(hg_context, 100);
        }
    }
    return (NULL);
}

/* callback triggered upon receipt of rpc response */
hg_return_t Mercury_Engine::persistance_request_completed_callback(const struct hg_cb_info* info) {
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
    #endif //DEBUG

    // free resources associated with mercury_state
    delete mercury_state;

    HG_Free_output(info->info.forward.handle, &out);
    HG_Destroy(info->info.forward.handle);

    pthread_cond_signal(&done_cond);

    return HG_SUCCESS;
}

ssize_t Mercury_Engine::run_my_rpc(const char* svr_addr_str, const char* file_path, void* data, hg_size_t size) {

    hg_addr_t             hg_server_address;
    my_rpc_in_t           in;
    const struct hg_info* hgi;
    hg_return_t           ret;

    /* address lookup. */
    HG_Addr_lookup2(this->hg_class, svr_addr_str, &hg_server_address);

    hg_handle_t handle;

    /* create handle to represent this rpc operation */
    HG_Create(this->hg_context, hg_server_address, this->hg_id, &handle);

    ret = HG_Bulk_create(
        this->hg_class,
        1,
        &data,
        &size,
        HG_BULK_READ_ONLY,
        &in.bulk_handle);
    assert(ret == 0);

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

    ret = HG_Forward(handle, this->persistance_request_completed_callback, mercury_state, &in);
    assert(ret == 0);
    (void)ret;

    this->hg_engine_addr_free(hg_server_address);

    pthread_cond_wait(&done_cond, &done_mutex);

    return bytes_writen;
}

hg_return_t Mercury_Engine::persistance_RPC(hg_handle_t handle) {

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
        Mercury_Engine::bulk_transfer_completed_callback,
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

void Mercury_Engine::hg_engine_print_self_addr(void) {
    hg_return_t ret;
    hg_addr_t   addr;
    char        buf[64]  = {'\0'};
    hg_size_t   buf_size = 64;

    ret = HG_Addr_self(hg_class, &addr);
    assert(ret == HG_SUCCESS);
    (void)ret;

    ret = HG_Addr_to_string(hg_class, buf, &buf_size, addr);
    assert(ret == HG_SUCCESS);
    (void)ret;

    printf("svr address string: \"%s\"\n", buf);

    ret = HG_Addr_free(hg_class, addr);
    assert(ret == HG_SUCCESS);
    (void)ret;

    return;
}

/* callback triggered upon completion of bulk transfer */
hg_return_t Mercury_Engine::bulk_transfer_completed_callback(const struct hg_cb_info* info) {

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
