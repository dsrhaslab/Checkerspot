#include "storage_hierarchy.h"
#include "src/checkpoint_info/checkpoint_info.h"
#include "src/interface/headers.h"
#include "src/logging/logger.h"
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <fcntl.h>
#include <filesystem>
#include <iostream>
#include <map>
#include <ostream>
#include <stdio.h>
#include <string>
#include <sys/types.h>
#include <sys/uio.h>
#include <unistd.h>
#include <utility>

StorageHierarchy::StorageHierarchy() {
}

StorageHierarchy::~StorageHierarchy() {
    LOG(LogLevel3, "(StorageHierarchy) Destructor")
    this->flush_checkpoints_bulk();
}

int StorageHierarchy::flush_checkpoints_bulk() {

    LOG(LogLevel3, "(StorageHierarchy) flushing checkpoint files (separate)")

    size_t maximum_size = 0;
    size_t total_size = 0;
    for (auto checkpoint : this->checkpoints) {
        total_size += checkpoint.second;

        if(checkpoint.second > maximum_size){
            maximum_size = checkpoint.second;
        }
    }
    total_size += sizeof(size_t) * (1 + this->checkpoints.size());

    LOG(LogLevel1, "total_size: %d", total_size)

    char* buffer_bulk = (char*)malloc(total_size);
    assert(buffer_bulk);

    off_t offset = 0;

    memcpy(buffer_bulk, &total_size, sizeof(size_t));
    offset+= sizeof(size_t);

    char* buffer_reading = (char*)malloc(maximum_size);
    for (auto checkpoint : this->checkpoints) {

        memcpy(buffer_bulk + offset, &checkpoint.second, sizeof(size_t));
        offset += sizeof(size_t);

        int fd_reading = ((libc_open_t)dlsym(RTLD_NEXT, "open"))(checkpoint.first.c_str(), O_RDONLY);

        read(fd_reading, buffer_reading, checkpoint.second);
        close(fd_reading);

        memcpy(buffer_bulk + offset, buffer_reading, checkpoint.second);
        offset += checkpoint.second;
    }

    std::filesystem::path prefix{getenv("PFS_CHECKPOINT_PREFIX")};
    std::filesystem::path full_path = prefix / "checkpoint_bulk";

    int fd_writing = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(full_path.c_str(), O_CREAT | O_WRONLY, 0644);

    assert(fd_writing);

    int bytes_writen = write(fd_writing, buffer_bulk, total_size);
    assert(bytes_writen == total_size);

    free(buffer_reading);
    free(buffer_bulk);

    close(fd_writing);

    return 0;
}

int StorageHierarchy::flush_checkpoints_separate() {

    LOG(LogLevel3, "(StorageHierarchy) flushing checkpoint files (separate)")

    for (auto checkpoint : this->checkpoints) {

        std::string path = checkpoint.first;
        size_t      size = checkpoint.second;

        LOG(LogLevel3, "(StorageHierarchy) writting path: %s", checkpoint.first.c_str())
        LOG(LogLevel3, "(StorageHierarchy) writting size: %lu", size)

        int fd_reading = ((libc_open_t)dlsym(RTLD_NEXT, "open"))(path.c_str(), O_RDONLY);

        if (fd_reading <= 0) {
            std::cerr << path << std::endl;
            perror("file pointer for reading");
        }

        std::filesystem::path prefix{getenv("PFS_CHECKPOINT_PREFIX")};
        std::filesystem::path filename{path};
        std::filesystem::path full_path = prefix / filename.filename();

        int fd_writing = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(full_path.c_str(), O_CREAT | O_WRONLY, 0644);

        assert(fd_writing);

        void* buffer = malloc(size);

        assert(buffer);

        int ret = read(fd_reading, buffer, size);

        assert(ret > 0);

        close(fd_reading);

        assert(write(fd_writing, buffer, size) > 0);

        close(fd_writing);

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

ssize_t StorageHierarchy::save_data(
    void**             buffers,
    size_t*            sizes,
    int                buffer_count,
    int                node_local_fd,
    const std::string& path) {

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

    ssize_t bytes_written = ((libc_writev_t)dlsym(RTLD_NEXT, "writev"))(
        node_local_fd,
        iov,
        buffer_count);

    assert(bytes_written > 0);

    LOG(LogLevel3, "(StorageHierarchy) Writen with return value: [%d]", bytes_written)

    LOG(LogLevel3, "(StorageHierarchy) adding bytes_writen: %lu to checkpoint map with size: %d", bytes_written, this->checkpoints.size())

    // this->checkpoints.insert_or_assign(path, );
    this->checkpoints[path] += bytes_written;

    return bytes_written;
}

ssize_t StorageHierarchy::store(
    void**      buffers,
    size_t*     sizes,
    int         buffer_count,
    int         original_fd,
    int         node_id,
    const char* original_path,
    int         flags) {

    TargetCheckpointId checkpoint_id{original_fd, node_id};

    LOG(LogLevel2, "(StorageHierarchy) store request with path: [%s], original_fd: [%d], node_id: [%d], and flags: [%d]", get_checkpoint_local_disk_path(original_path).c_str(), original_fd, node_id, flags)
    LOG(LogLevel3, "(StorageHierarchy) buffer_count: %d", buffer_count)

    int node_local_fd;

    std::string path{get_checkpoint_local_disk_path(original_path)};

    auto open_checkpoint_map_element = this->open_checkpoints_map.find(checkpoint_id);

    if (open_checkpoint_map_element == this->open_checkpoints_map.end()) {

        this->checkpoints[path] = 0;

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

ssize_t StorageHierarchy::store(
    void**      buffers,
    size_t*     sizes,
    int         buffer_count,
    int         original_fd,
    int         node_id,
    const char* original_path,
    const char* mode) {

    TargetCheckpointId checkpoint_id{original_fd, node_id};

    LOG(LogLevel2, "(StorageHierarchy) store request with path: [%s], original_fd: [%d], node_id: [%d], and mode: [%s]", get_checkpoint_local_disk_path(original_path).c_str(), original_fd, node_id, mode)

    int node_local_fd;

    std::string path{get_checkpoint_local_disk_path(original_path)};

    LOG(LogLevel2, "(StorageHierarchy) local path: %s", path.c_str());

    auto open_checkpoint_map_element = this->open_checkpoints_map.find(checkpoint_id);

    if (open_checkpoint_map_element == this->open_checkpoints_map.end()) {

        this->checkpoints[path] = 0;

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
