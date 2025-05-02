#include "mercury_engine.h"
#include "src/logging/logger.h"
#include "src/interface/native/posix_filesystem.h"

#include <mercury_types.h>
#include <aio.h>
#include <cassert>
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
#include <unistd.h>

Mercury_Engine *Mercury_Engine::mercury_engine_ = nullptr;

Mercury_Engine* Mercury_Engine::GetInstance() {
    if(mercury_engine_==nullptr){
        mercury_engine_ = new Mercury_Engine("tcp", HG_FALSE);
    }
    return mercury_engine_;
}

Mercury_Engine::Mercury_Engine(const char* local_addr, hg_bool_t listen) {

#ifdef DEBUG
    Log::log_message(LogLevel3, "Mercury_Engine constructor");
#endif // DEBUG

    this->hg_class = HG_Init(local_addr, listen);

#ifdef DEBUG
    Log::log_message(LogLevel1, "lmao");
#endif // DEBUG

    assert(this->hg_class);

    this->hg_context = HG_Context_create(this->hg_class);

    assert(this->hg_context);

    this->hg_id = MERCURY_REGISTER(this->hg_class, "my_rpc", my_rpc_in_t, my_rpc_out_t, this->my_rpc_handler);

    int ret = pthread_create(&this->hg_progress_tid, NULL, this->hg_progress_fn, this->hg_context);
}

Mercury_Engine::~Mercury_Engine() {
}

void* Mercury_Engine::hg_progress_fn(void* foo) {
    hg_return_t  ret;
    unsigned int actual_count;
    (void)foo;

    hg_context_t* hg_context = (hg_context_t*)foo;

    while (true) {
        do {
            ret = HG_Trigger(hg_context, 0, 1, &actual_count);
        } while ((ret == HG_SUCCESS) && actual_count);
        HG_Progress(hg_context, 100);
    }
    return (NULL);
}

/* callback triggered upon receipt of rpc response */
hg_return_t Mercury_Engine::my_rpc_cb(const struct hg_cb_info* info) {
    my_rpc_out_t out;
    hg_return_t  ret;

    assert(info->ret == HG_SUCCESS);

    /* decode response */
    ret = HG_Get_output(info->info.forward.handle, &out);
    assert(ret == 0);
    (void)ret;

    printf("Got response ret: %d\n", out.ret);

    return HG_SUCCESS;
}

void Mercury_Engine::run_my_rpc(const char* svr_addr_str, int value, std::string message) {
    hg_addr_t             svr_addr;
    my_rpc_in_t           in;
    const struct hg_info* hgi;
    hg_return_t           ret;

    /* address lookup. */
    HG_Addr_lookup2(this->hg_class, svr_addr_str, &svr_addr);

    hg_handle_t handle;

    void* buffer = calloc(1, 512);
    sprintf((char*)buffer, "%s", message.c_str());

    hg_size_t size = 512;

    /* create create handle to represent this rpc operation */
    HG_Create(this->hg_context, svr_addr, this->hg_id, &handle);

    ret = HG_Bulk_create(
        this->hg_class,
        1,
        &buffer,
        &size,
        HG_BULK_READ_ONLY,
        &in.bulk_handle);
    assert(ret == 0);

    /* Send rpc. Note that we are also transmitting the bulk handle in the
     * input struct.  It was set above.
     */
    in.input_val = value;
    #ifdef DEBUG
        Log::log_message(LogLevel3, "forwarding rpc");
    #endif //DEBUG 
    ret          = HG_Forward(handle, this->my_rpc_cb, NULL, &in);
    assert(ret == 0);
    (void)ret;

    return;
}

hg_return_t Mercury_Engine::my_rpc_handler(hg_handle_t handle) {

    hg_return_t ret;
    my_rpc_in_t in;
    hg_bulk_t   bulk_handle;

    void* buffer = calloc(1, 512);

    /* decode input */
    ret = HG_Get_input(handle, &in);
    assert(ret == HG_SUCCESS);

    printf(
        "Got RPC request with input_val: %d\n", in.input_val);

    const struct hg_info* hgi;

    hgi = HG_Get_info(handle);
    assert(hgi);

    hg_size_t size = 512;

    ret = HG_Bulk_create(
        hgi->hg_class,
        1,
        &buffer,
        &size,
        HG_BULK_WRITE_ONLY,
        &bulk_handle);
    assert(ret == 0);

    /* initiate bulk transfer from client to server */
    ret = HG_Bulk_transfer(
        hgi->context,
        Mercury_Engine::my_rpc_handler_bulk_cb,
        buffer,
        HG_BULK_PULL,
        hgi->addr,
        in.bulk_handle,
        0,
        bulk_handle,
        0,
        size,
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
hg_return_t Mercury_Engine::my_rpc_handler_bulk_cb(const struct hg_cb_info* info) {
    void* buffer = info->arg;

    printf("%s\n", (char*)buffer);

    return hg_return(0);
}
