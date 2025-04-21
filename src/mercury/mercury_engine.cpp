#include "mercury_engine.h"
#include <mercury.h>
#include <mercury_macros.h>



//https://mercury-hpc.github.io/user/hg_macros/
/* visible API for example RPC operation */
MERCURY_GEN_PROC(my_rpc_out_t, ((int32_t) (ret)))
MERCURY_GEN_PROC(my_rpc_in_t, ((int32_t) (input_val))((hg_bulk_t) (bulk_handle)))


MercuryEngine::MercuryEngine() {

    //https://mercury-hpc.github.io/user/hg/
    this->hg_class = HG_Init("ofi+tcp", 0);
    this->hg_context = HG_Context_create(this->hg_class);

    //https://mercury-hpc.github.io/user/hg_macros/
    MERCURY_REGISTER(this->hg_class, "listener", my_rpc_in_t, my_rpc_out_t, my_rpc_handler);


}

MercuryEngine::~MercuryEngine() {
    HG_Finalize(this->hg_class);
    HG_Context_destroy(this->hg_context);
}


