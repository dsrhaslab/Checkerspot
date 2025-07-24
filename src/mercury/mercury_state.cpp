#include "mercury_state.h"
#include "src/logging/logger.h"

#include <cstdint>
#include <cstdlib>
#include <mercury.h>
#include <mercury_bulk.h>
#include <mercury_proc_string.h>
#include <mercury_types.h>
#include <sys/types.h>

MercuryState::MercuryState(hg_bulk_t& bulk_handle) {
    this->bulk_handle = bulk_handle;
}

MercuryState::MercuryState(
    hg_handle_t&      handle,
    hg_bulk_t&        bulk_handle,
    void*             buffer,
    size_t&           size,
    hg_const_string_t path,
    int32_t           original_fd,
    int32_t           node_id,
    int32_t           flags,
    hg_const_string_t mode,
    int32_t           optype) {

    this->handle      = handle;
    this->bulk_handle = bulk_handle;
    this->buffer      = buffer;
    this->size        = size;
    this->path        = path;
    this->original_fd = original_fd;
    this->node_id     = node_id;
    this->flags       = flags;
    this->mode        = mode;
    this->optype      = optype;
}

// MercuryState::MercuryState(void* buffer, uint64_t& size, hg_const_string_t path) {
//     this->buffer = buffer;
//     this->size   = size;
//     this->path   = path;
// }

MercuryState::~MercuryState() {

#ifdef DEBUG
    Log::log_message(LogLevel1, "(MercuryState) mercury_state destructor");
#endif // DEBUG

    if (this->buffer) {

        free(this->buffer);

#ifdef DEBUG
        Log::log_message(LogLevel2, "(MercuryState) free buffer");
#endif // DEBUG
    }
    if (this->bulk_handle)
        HG_Bulk_free(this->bulk_handle);
    if (this->handle)
        HG_Destroy(this->handle);

    // #ifdef DEBUG
    //         Log::log_message(LogLevel2, "(MercuryState) destroying bulk_handle");
    // #endif // DEBUG
    //
}
