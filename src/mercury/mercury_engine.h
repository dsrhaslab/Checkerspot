#include <mercury.h>
#include <mercury_types.h>

class MercuryEngine {
public:
    MercuryEngine();
    ~MercuryEngine();

private:

    hg_class_t* hg_class;
    hg_context_t* hg_context;
    hg_addr_t* hg_addr;

    hg_handle_t* hg_handle;
    
};
