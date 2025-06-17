#include <cstdint>
#include <filesystem>
#include <map>
#include <sys/types.h>

#include "src/checkpoint_info/checkpoint_info.h"
#include "src/mercury/mercury_state.h"
#include "target_checkpoint_id/target_checkpoint_id.h"

struct TargetCheckpointIdCompare {
    bool operator()(const TargetCheckpointId& id_1, const TargetCheckpointId& id_2) const {
        if (id_1.node_id == id_2.node_id) {
            return id_1.original_fd < id_2.original_fd;
        } else {
            return id_1.node_id < id_2.node_id;
        }
    }
};

class StorageHierarchy {

  public:
    static StorageHierarchy& getInstance();

    ~StorageHierarchy();

    //associates pair {original_fd, node_id} with fd of checkpoint file on target node
    std::map<TargetCheckpointId, int, TargetCheckpointIdCompare> open_checkpoints_map;

    int store(MercuryState* mercury_state);
    int store(
        void* data,
        uint64_t size,
        int original_fd,
        int node_id,
        const char* original_path,
        const char* mode
    );
    int store(
        void* data,
        uint64_t size,
        int original_fd,
        int node_id,
        const char* original_path,
        int flags
    );

    int close_checkpoint_fd(int original_fd, int node_id);

  private:
    StorageHierarchy();

    int save_data(void* data, uint64_t size, int node_local_fd);
    std::filesystem::path get_checkpoint_local_disk_path(const char* original_path);

    StorageHierarchy(const StorageHierarchy&) = delete;
    void operator=(const StorageHierarchy&)   = delete;
};
