#include "mercury_state.h"
#include <cstdlib>
#include <mercury_bulk.h>
#include <mercury_types.h>

MercuryState::MercuryState(void* buffer, hg_bulk_t bulk_handle) {
    this->buffer = buffer;
    this->bulk_handle = bulk_handle;
}

MercuryState::~MercuryState() {
    HG_Bulk_free(this->bulk_handle);
    free(this->buffer);
}
