#ifndef __MERCURY_STATE_H__
#define __MERCURY_STATE_H__

#include <cstdint>
#include <mercury_proc_string.h>
#include <mercury_types.h>
#include <sys/types.h>

class MercuryState {
  public:
    MercuryState(void* buffer, hg_bulk_t& bulk_handle);
    MercuryState(hg_handle_t& handle, void* buffer, uint64_t& size, hg_const_string_t path);
    ~MercuryState();

    void*             buffer;
    hg_bulk_t         bulk_handle;
    hg_handle_t       handle;
    uint              size;
    hg_const_string_t path;

  private:
};

#endif //__MERCURY_STATE_H__
