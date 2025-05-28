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

MercuryState::MercuryState(
    hg_handle_t&      handle,
    void*             buffer,
    uint64_t&         size,
    hg_const_string_t path,
    int32_t           original_fd,
    int32_t           node_id,
    int32_t           flags,
    hg_const_string_t mode,
    int32_t           optype) {


    this->buffer = buffer;
    this->size   = size;
    this->path   = path;
    this->handle = handle;
    this->original_fd = original_fd;
    this->node_id = node_id;
    this->flags = flags;
    this->mode = mode;
    this->optype = optype;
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
