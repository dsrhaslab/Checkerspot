#ifndef __MERCURY_ENGINE_H
#define __MERCURY_ENGINE_H

#include <cstdlib>
#include <mercury.h>
#include <mercury_config.h>
#include <mercury_core_types.h>
#include <mercury_macros.h>
#include <mercury_types.h>
#include <string>

MERCURY_GEN_PROC(my_rpc_out_t, ((int32_t)(ret)))
MERCURY_GEN_PROC(my_rpc_in_t, ((int32_t)(input_val))((hg_bulk_t)(bulk_handle)))

class Mercury_Engine {

  protected:

    static Mercury_Engine* mercury_engine_;

  public:
    Mercury_Engine(const char* local_addr, hg_bool_t listen);
    static Mercury_Engine* GetInstance();

    ~Mercury_Engine();

    /* dedicated thread function to drive Mercury progress */
    static void* hg_progress_fn(void* foo);

    void run_my_rpc(const char* svr_addr_str, int value, std::string message);
    void hg_engine_print_self_addr(void);

  private:
    hg_context_t* hg_context;
    hg_class_t*   hg_class;
    hg_id_t       hg_id;
    pthread_t     hg_progress_tid;

    /* callback triggered upon receipt of rpc response */
    static hg_return_t my_rpc_cb(const struct hg_cb_info* info);

    static hg_return_t my_rpc_handler(hg_handle_t handle);

    static hg_return_t my_rpc_handler_bulk_cb(const struct hg_cb_info* info);
};

#endif // __MERCURY_ENGINE_H
