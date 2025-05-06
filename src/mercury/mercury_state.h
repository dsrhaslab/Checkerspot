

#include <mercury_types.h>
class MercuryState {
  public:
    MercuryState(void* buffer, hg_bulk_t bulk_handle);
    ~MercuryState();

    void*     buffer;
    hg_bulk_t bulk_handle;

  private:
};
