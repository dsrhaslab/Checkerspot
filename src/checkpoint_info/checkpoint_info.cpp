#include "checkpoint_info.h"

#include <cstddef>

CheckpointInfo::CheckpointInfo(const char* path, int flags) {
    this->operation = OPEN;
    this->flags     = flags;
    this->path      = path;
    this->mode      = NULL;
}

CheckpointInfo::CheckpointInfo(const char* path, const char* mode) {
    this->operation = FOPEN;
    this->mode      = mode;
    this->path      = path;
    this->flags     = 0;
}
