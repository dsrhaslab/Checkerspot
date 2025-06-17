#include "storage_hierarchy.h"
#include "src/checkpoint_info/checkpoint_info.h"
#include "src/interface/headers.h"
#include "src/logging/logger.h"
#include "src/mercury/mercury_state.h"
#include <cstdint>
#include <filesystem>
#include <stdio.h>
#include <cassert>
#include <cstdio>
#include <dlfcn.h>
#include <fcntl.h>
#include <sstream>
#include <sys/types.h>

StorageHierarchy::StorageHierarchy() {
}

StorageHierarchy::~StorageHierarchy() {
}

std::filesystem::path StorageHierarchy::get_checkpoint_local_disk_path(const char* path) {

    std::filesystem::path prefix{"/tmp/"};
    std::filesystem::path filename{path};
    std::filesystem::path full_path = prefix / filename.filename();
    return full_path;
}

int StorageHierarchy::close_checkpoint_fd(int original_fd, int node_id) {
    std::stringstream stream;

    TargetCheckpointId checkpoint_id{original_fd, node_id};

    auto open_checkpoint_map_element = this->open_checkpoints_map.find(checkpoint_id);

    if (open_checkpoint_map_element == this->open_checkpoints_map.end()) {
#ifdef DEBUG
        Log::log_message(LogLevel1, "(StorageHierarchy) did not find fd in set");
#endif // DEBUG
        return -1;
    }

    int fd = open_checkpoint_map_element->second;

    this->open_checkpoints_map.erase(checkpoint_id);

#ifdef DEBUG
    Log::log_message(LogLevel2, "(StorageHierarchy) closed checkpoint fd: [%d]", fd);
#endif // DEBUG

    return ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd);
}

StorageHierarchy& StorageHierarchy::getInstance() {
    static StorageHierarchy instance; // Guaranteed to be destroyed.
                                      // Instantiated on first use.
    return instance;
}

int StorageHierarchy::store(MercuryState* mercury_state) {

    int bytes_writen = -1;

    if (mercury_state->optype == OPEN) {

        bytes_writen = this->store(
            mercury_state->buffer,
            mercury_state->size,
            mercury_state->original_fd,
            mercury_state->node_id,
            mercury_state->path,
            mercury_state->mode);

    } else if (mercury_state->optype == FOPEN) {

        bytes_writen = this->store(
            mercury_state->buffer,
            mercury_state->size,
            mercury_state->original_fd,
            mercury_state->node_id,
            mercury_state->path,
            mercury_state->flags);
    }

    return bytes_writen;
}

int StorageHierarchy::save_data(void* data, uint64_t size, int node_local_fd) {

    ssize_t bytes_writen = ((libc_write_t)dlsym(RTLD_NEXT, "write"))(
        node_local_fd,
        data,
        size);

    assert(bytes_writen > 0);

#ifdef DEBUG
    Log::log_message(LogLevel3, "(StorageHierarchy) Writen with return value: [%d]", bytes_writen);
#endif // DEBUG

    return bytes_writen;
}

int StorageHierarchy::store(void* data, uint64_t size, int original_fd, int node_id, const char* original_path, int flags) {

    TargetCheckpointId checkpoint_id{original_fd, node_id};

#ifdef DEBUG
    Log::log_message(LogLevel2, "(StorageHierarchy) store request with path: [%s]", get_checkpoint_local_disk_path(original_path).c_str());
#endif // DEBUG

    int node_local_fd;

    auto open_checkpoint_map_element = this->open_checkpoints_map.find(checkpoint_id);

    if (open_checkpoint_map_element == this->open_checkpoints_map.end()) {

        node_local_fd = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(
            get_checkpoint_local_disk_path(original_path).c_str(),
            flags,
            0644);

        assert(node_local_fd != -1);

#ifdef DEBUG
        Log::log_message(LogLevel3, "(StorageHierarchy) Opened new fd: [%d]", node_local_fd);
#endif // DEBUG

        this->open_checkpoints_map.insert({checkpoint_id, node_local_fd});
    } else {

        node_local_fd = open_checkpoint_map_element->second;

#ifdef DEBUG
        Log::log_message(LogLevel3, "(StorageHierarchy) using opened fd: [%d]", node_local_fd);
#endif // DEBUG
    }
    return this->save_data(data, size, node_local_fd);
}

int StorageHierarchy::store(void* data, uint64_t size, int original_fd, int node_id, const char* original_path, const char* mode) {

    TargetCheckpointId checkpoint_id{original_fd, node_id};

#ifdef DEBUG
    Log::log_message(LogLevel2, "(StorageHierarchy) store request with path: [%s]", get_checkpoint_local_disk_path(original_path).c_str());
#endif // DEBUG

    int node_local_fd;

    auto open_checkpoint_map_element = this->open_checkpoints_map.find(checkpoint_id);

    if (open_checkpoint_map_element == this->open_checkpoints_map.end()) {

        FILE* file_stream = ((libc_fopen_t)dlsym(RTLD_NEXT, "fopen"))(
            get_checkpoint_local_disk_path(original_path).c_str(),
            mode);

        node_local_fd = fileno(file_stream);

#ifdef DEBUG
        Log::log_message(LogLevel3, "(StorageHierarchy) Opened new fd: [%d]", node_local_fd);
#endif // DEBUG

        this->open_checkpoints_map.insert({checkpoint_id, node_local_fd});
    } else {

        node_local_fd = open_checkpoint_map_element->second;

#ifdef DEBUG
        Log::log_message(LogLevel3, "(StorageHierarchy) using opened fd: [%d]", node_local_fd);
#endif // DEBUG
    }

    return this->save_data(data, size, node_local_fd);
}
