#include <sys/types.h>

#include "src/mercury/mercury_state.h"

class StorageHierarchy {
public:
    StorageHierarchy();
    ~StorageHierarchy();

    int static store(MercuryState* mercury_state);

private:
    
};
