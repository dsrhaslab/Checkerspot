#include "checkpoint_info.h"

#include <cstddef>
#include <cstdlib>
#include <string>

using namespace std;

CheckpointInfo::CheckpointInfo(string path, int flags) {
    this->operation = OPEN;
    this->flags     = flags;
    this->path      = path;
}

CheckpointInfo::CheckpointInfo(string path, string mode) {
    this->operation = FOPEN;
    this->mode      = mode;
    this->path      = path;
    this->flags     = 0;
}

CheckpointInfo::~CheckpointInfo(){
}
