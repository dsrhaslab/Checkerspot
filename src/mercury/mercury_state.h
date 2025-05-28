#ifndef __MERCURY_STATE_H__
#define __MERCURY_STATE_H__

#include <cstdint>
#include <mercury_core_types.h>
#include <mercury_proc_string.h>
#include <mercury_types.h>
#include <sys/types.h>

class MercuryState {
  public:
    MercuryState(void* buffer, hg_bulk_t& bulk_handle);
    MercuryState(
        hg_handle_t&      handle,
        void*             buffer,
        uint64_t&         size,
        hg_const_string_t path,
        int32_t           original_fd,
        int32_t           node_id,
        int32_t           flags,
        hg_const_string_t mode,
        int32_t           optype);

    MercuryState(void* buffer, uint64_t& size, hg_const_string_t path);
    ~MercuryState();

    void*             buffer;
    hg_bulk_t         bulk_handle;
    hg_handle_t       handle;
    uint              size;
    hg_const_string_t path;
    int32_t           original_fd;
    int32_t           node_id;
    int32_t           flags;
    hg_const_string_t mode;
    int32_t           optype;

    void create_hg_handler(
        const char*  server_address_string,
        hg_id_t      hg_id,
        hg_addr_t*   server_address,
        hg_handle_t* handle);

  private:
};

#endif //__MERCURY_STATE_H__
