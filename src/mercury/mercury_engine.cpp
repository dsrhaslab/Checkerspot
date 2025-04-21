#include "mercury_engine.h"
#include <mercury.h>

MercuryEngine::MercuryEngine() {

    this->hg_class = HG_Init("ofi+tcp", 0);
    this->hg_context = HG_Context_create(this->hg_class);

    HG_Create(this->hg_context, this->hg_addr, hg_id_t id, hg_handle_t *handle);

}

MercuryEngine::~MercuryEngine() {
    HG_Finalize(this->hg_class);
    HG_Context_destroy(this->hg_context);
}


