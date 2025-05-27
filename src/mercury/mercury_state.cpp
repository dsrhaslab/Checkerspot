#include "mercury_state.h"
#include <cstdint>
#include <cstdlib>
#include <mercury_bulk.h>
#include <mercury_proc_string.h>
#include <mercury_types.h>
#include <sys/types.h>

MercuryState::MercuryState(void* buffer, hg_bulk_t& bulk_handle) {
    this->buffer      = buffer;
    this->bulk_handle = bulk_handle;
}

MercuryState::MercuryState(hg_const_string_t path){
    this->path = path;
}

MercuryState::MercuryState(hg_handle_t& handle, void* buffer, uint64_t& size, hg_const_string_t path) {
    this->buffer = buffer;
    this->size   = size;
    this->path   = path;
    this->handle = handle;
}

MercuryState::MercuryState(void* buffer, uint64_t& size, hg_const_string_t path) {
    this->buffer = buffer;
    this->size   = size;
    this->path   = path;
}

MercuryState::~MercuryState() {
    HG_Bulk_free(this->bulk_handle);
    free(this->buffer);
}

void MercuryState::create_hg_handler(
    const char*  server_address_string,
    hg_id_t      hg_id,
    hg_addr_t*   server_address,
    hg_handle_t* handle) {
}
