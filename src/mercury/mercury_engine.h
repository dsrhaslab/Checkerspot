#ifndef __MERCURY_ENGINE_H
#define __MERCURY_ENGINE_H

#include <map>
#include <mercury.h>
#include <mercury_config.h>
#include <mercury_core_types.h>
#include <mercury_macros.h>
#include <mercury_proc_string.h>
#include <mercury_types.h>
#include <string>
#include <sys/types.h>

extern std::map<std::string, std::pair<int, bool>> bulk_in_progress;

class Mercury_Engine {

  public:
    Mercury_Engine(const char* local_address, hg_bool_t listen);

    ~Mercury_Engine();

    /* dedicated thread function to drive Mercury progress */
    static void* hg_progress_fn(void* foo);

    // trigger rpc on remote
    void hg_engine_print_self_addr(void);
    void hg_engine_addr_free(hg_addr_t address);

    hg_return_t address_lookup(const char* server_address_string, hg_addr_t* hg_server_address);
    hg_return_t create_hg_handler(hg_addr_t hg_server_address, hg_id_t hg_id, hg_handle_t* handle);
    hg_return_t create_bulk_hg_handler(
        void**     buffers,
        hg_size_t* sizes,
        int        buffer_count,
        hg_bulk_t* bulk_handle
    );

    hg_context_t* hg_context;
    hg_class_t*   hg_class;

  private:
    pthread_t hg_progress_tid;
};

#endif // __MERCURY_ENGINE_H
