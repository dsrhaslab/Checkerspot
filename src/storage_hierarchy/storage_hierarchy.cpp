#include "storage_hierarchy.h"
#include "src/checkpoint_info/checkpoint_info.h"
#include "src/interface/headers.h"
#include "src/logging/logger.h"
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <dlfcn.h>
#include <fcntl.h>
#include <filesystem>
#include <iostream>
#include <map>
#include <ostream>
#include <stdio.h>
#include <string>
#include <sys/types.h>
#include <utility>

StorageHierarchy::StorageHierarchy() {
}

StorageHierarchy::~StorageHierarchy() {
    LOG(LogLevel3, "(StorageHierarchy) Destructor")
    this->flush_checkpoints();
}

int StorageHierarchy::flush_checkpoints() {

    LOG(LogLevel3, "(StorageHierarchy) flushing checkpoint files")

    for (auto checkpoint : this->checkpoints) {

        std::string path = checkpoint.first;
        size_t      size = checkpoint.second;

        LOG(LogLevel3, "(StorageHierarchy) writting path: %s", checkpoint.first.c_str())
        LOG(LogLevel3, "(StorageHierarchy) writting size: %lu", size)

        void* buffer = malloc(size);

        assert(buffer);

        FILE* file_ptr_r = ((libc_fopen_t)dlsym(RTLD_NEXT, "fopen"))(path.c_str(), "r");

        if (!file_ptr_r) {
            std::cerr << path << std::endl;
            perror("file pointer for reading");
        }

        assert(fread(buffer, 1, size, file_ptr_r) > 0);

        fclose(file_ptr_r);

        std::filesystem::path prefix{"/projects/I20240002/goncalosousa/llm_training/checkpoints_pfs/"};
        std::filesystem::path filename{path};
        std::filesystem::path full_path = prefix / filename.filename();

        FILE* file_ptr_w = ((libc_fopen_t)dlsym(RTLD_NEXT, "fopen"))(full_path.c_str(), "w");

        assert(file_ptr_w);

        assert(fwrite(buffer, 1, size, file_ptr_w) > 0);

        fclose(file_ptr_w);

        free(buffer);
    }

    return 0;
}

std::filesystem::path StorageHierarchy::get_checkpoint_local_disk_path(const char* path) {

    std::filesystem::path prefix{"/tmp/"};
    std::filesystem::path filename{path};
    std::filesystem::path full_path = prefix / filename.filename();
    return full_path;
}

int StorageHierarchy::close_checkpoint_fd(int original_fd, int node_id) {

    LOG(LogLevel1, "(StorageHierarchy) original_fd: %d, node_id: %d", original_fd, node_id)

    TargetCheckpointId checkpoint_id{original_fd, node_id};

    auto open_checkpoint_map_element = this->open_checkpoints_map.find(checkpoint_id);

    if (open_checkpoint_map_element == this->open_checkpoints_map.end()) {
        LOG(LogLevel1, "(StorageHierarchy) did not find fd in set")
        return -1;
    }

    int fd = open_checkpoint_map_element->second;

    this->open_checkpoints_map.erase(checkpoint_id);

    LOG(LogLevel2, "(StorageHierarchy) closed checkpoint fd: [%d]", fd)

    return ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd);
}

StorageHierarchy& StorageHierarchy::getInstance() {
    static StorageHierarchy instance; // Guaranteed to be destroyed.
                                      // Instantiated on first use.
    return instance;
}

ssize_t StorageHierarchy::store(
    void**        buffers,
    size_t*       sizes,
    int           buffer_count,
    int           original_fd,
    int           node_id,
    const char*   original_path,
    int           flags,
    const char*   mode,
    OperationType optype) {

    ssize_t bytes_writen = -1;

    if (optype == FOPEN) {

        bytes_writen = this->store(
            buffers,
            sizes,
            buffer_count,
            original_fd,
            node_id,
            original_path,
            mode);

    } else if (optype == OPEN) {

        bytes_writen = this->store(
            buffers,
            sizes,
            buffer_count,
            original_fd,
            node_id,
            original_path,
            flags);
    }

    return bytes_writen;
}

ssize_t StorageHierarchy::save_data(void** buffers, size_t* sizes, int buffer_count, int node_local_fd, const std::string& path) {

    // ssize_t bytes_writen = ((libc_write_t)dlsym(RTLD_NEXT, "write"))(
    //     node_local_fd,
    //     data,
    //     size);

    LOG(LogLevel3, "(StorageHierarchy) save data called with buffer_count: %d", buffer_count)

#ifdef DEBUG
    for (int i = 0; i < buffer_count; i++) {
        Log::log_message(LogLevel3, "size of buffer: %d is: %zu", i, sizes[i]);
    }
#endif // DEBUG

    struct iovec iov[buffer_count];

    for (int i = 0; i < buffer_count; ++i) {
        iov[i].iov_len  = sizes[i];
        iov[i].iov_base = buffers[i];
    }

    ssize_t bytes_writen = ((libc_write_t)dlsym(RTLD_NEXT, "writev"))(
        node_local_fd,
        iov,
        buffer_count);

    assert(bytes_writen > 0);

    LOG(LogLevel3, "(StorageHierarchy) Writen with return value: [%d]", bytes_writen)

    LOG(LogLevel3, "(StorageHierarchy) adding bytes_writen: %lu to checkpoint map with size: %d", bytes_writen, this->checkpoints.size())

    // this->checkpoints.insert_or_assign(path, );
    this->checkpoints[path] += bytes_writen;

    return bytes_writen;
}

ssize_t StorageHierarchy::store(void** buffers, size_t* sizes, int buffer_count, int original_fd, int node_id, const char* original_path, int flags) {

    // WriteLock lock(this->mutex);

    TargetCheckpointId checkpoint_id{original_fd, node_id};

    LOG(LogLevel2, "(StorageHierarchy) store request with path: [%s], original_fd: [%d], node_id: [%d], and flags: [%d]", get_checkpoint_local_disk_path(original_path).c_str(), original_fd, node_id, flags)
    LOG(LogLevel3, "(StorageHierarchy) buffer_count: %d", buffer_count)

    int node_local_fd;

    std::string path{get_checkpoint_local_disk_path(original_path)};

    auto open_checkpoint_map_element = this->open_checkpoints_map.find(checkpoint_id);

    if (open_checkpoint_map_element == this->open_checkpoints_map.end()) {

        node_local_fd = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(
            path.c_str(),
            flags,
            0644);

        assert(node_local_fd != -1);

        LOG(LogLevel3, "(StorageHierarchy) Opened new fd: [%d], with flags: %d", node_local_fd, flags)

        this->open_checkpoints_map.insert({checkpoint_id, node_local_fd});
    } else {

        node_local_fd = open_checkpoint_map_element->second;

        LOG(LogLevel3, "(StorageHierarchy) using opened fd: [%d]", node_local_fd)
    }
    return this->save_data(buffers, sizes, buffer_count, node_local_fd, path);
}

ssize_t StorageHierarchy::store(void** buffers, size_t* sizes, int buffer_count, int original_fd, int node_id, const char* original_path, const char* mode) {

    TargetCheckpointId checkpoint_id{original_fd, node_id};

    LOG(LogLevel2, "(StorageHierarchy) store request with path: [%s], original_fd: [%d], node_id: [%d], and mode: [%s]", get_checkpoint_local_disk_path(original_path).c_str(), original_fd, node_id, mode)

    int node_local_fd;

    std::string path{get_checkpoint_local_disk_path(original_path)};

    LOG(LogLevel2, "(StorageHierarchy) local path: %s", path.c_str());

    auto open_checkpoint_map_element = this->open_checkpoints_map.find(checkpoint_id);

    if (open_checkpoint_map_element == this->open_checkpoints_map.end()) {

        FILE* file_stream = ((libc_fopen64_t)dlsym(RTLD_NEXT, "fopen64"))(
            path.c_str(),
            mode);

        node_local_fd = fileno(file_stream);

        LOG(LogLevel3, "(StorageHierarchy) Opened new fd: [%d], with mode: %s", node_local_fd, mode)

        this->open_checkpoints_map.insert({checkpoint_id, node_local_fd});
    } else {

        node_local_fd = open_checkpoint_map_element->second;

        LOG(LogLevel3, "(StorageHierarchy) using opened fd: [%d]", node_local_fd)
    }

    return this->save_data(buffers, sizes, buffer_count, node_local_fd, path);
}
