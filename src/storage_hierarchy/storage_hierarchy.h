#include <map>
#include <string>
#include <sys/types.h>

#include "src/mercury/mercury_state.h"

class StorageHierarchy {

  public:
    static StorageHierarchy& getInstance();

    ~StorageHierarchy();

    std::map<std::string, int> open_checkpoints_map;

    int store(MercuryState* mercury_state, int flags);
    int store(MercuryState* mercury_state);
    int store(MercuryState* mercury_state, const char* mode);

    int close_checkpoint_fd(MercuryState* mercury_state);

  private:
    StorageHierarchy();

    StorageHierarchy(const StorageHierarchy&) = delete;
    void operator=(const StorageHierarchy&)   = delete;
};
