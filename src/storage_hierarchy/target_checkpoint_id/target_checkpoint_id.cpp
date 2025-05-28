#include "target_checkpoint_id.h"

TargetCheckpointId::TargetCheckpointId(int original_fd, int node_id) {
    this->original_fd = original_fd;
    this->node_id     = node_id;
}

bool TargetCheckpointId::operator==(TargetCheckpointId& identifier) {
    return (this->original_fd == identifier.original_fd) && (this->node_id == identifier.node_id);
}
