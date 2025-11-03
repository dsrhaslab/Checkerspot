#include "storage_hierarchy.h"
#include "src/checkpoint_info/checkpoint_info.h"
#include "src/interface/headers.h"
#include "src/logging/logger.h"
#include "src/operation_counter/operation_counter.h"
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

    const char* flushing_strategy = getenv("FLUSHING_STRATEGY");
    assert(flushing_strategy);

    if (std::string(flushing_strategy) == "bulk") {
        this->flush_checkpoints_bulk();
    } else if (std::string(flushing_strategy) == "separate") {
        this->flush_checkpoints_separate();
    }
}

int StorageHierarchy::flush_checkpoints_bulk() {

    LOG(LogLevel3, "(StorageHierarchy) flushing checkpoint files (bulk)")

    if (this->checkpoints.empty()) {
        return 0;
    }

    char* self_noded_id = getenv("TASK_ID");

    size_t maximum_size = 0;
    size_t total_size   = 0;

    for (auto checkpoint : this->checkpoints) {

        size_t size = checkpoint.second.total_size;

        if (checkpoint.second.shard_id < 0) {
            if (atoi(self_noded_id) != (checkpoint.second.node_id + 1) % total_workers) {
                continue;
            }
        }

#ifdef DEBUG
        Log::log_message(LogLevel1, "(StorageHierarchy) flushing, checkpoint_name: %s", checkpoint.first.c_str());
        Log::log_message(LogLevel1, "(StorageHierarchy) flushing, checkpoint size: %lu", checkpoint.second.total_size);
#endif // DEBUG

        if (checkpoint.second.shard_id != -1) {
            total_size += sizeof(int);
        }

        total_size += size;
        total_size += sizeof(size_t);
        // allocate space for checkpoint path plus a terminating null character
        total_size += (checkpoint.first.string().size() + 1) * sizeof(char);

        if (size > maximum_size) {
            maximum_size = size;
        }
    }

    LOG(LogLevel1, "total_size: %d", total_size)

    if (total_size == 0) {
        return 0;
    }

    char* buffer_bulk = (char*)malloc(total_size);
    assert(buffer_bulk);

    off_t offset = 0;

    for (auto checkpoint : this->checkpoints) {

        if (checkpoint.second.shard_id < 0) {
            if (atoi(self_noded_id) != (checkpoint.second.node_id + 1) % total_workers) {
                continue;
            }
        }

        std::filesystem::path checkpoint_path = checkpoint.first;

        std::filesystem::path local_disk_path{"/tmp/"};
        local_disk_path /= checkpoint_path.relative_path();

        size_t checkpoint_name_size = (checkpoint.first.string().size() + 1) * sizeof(char);

        size_t checkpoint_size = checkpoint.second.total_size;

#ifdef DEBUG
        Log::log_message(LogLevel3, "checkpoint name: %s", checkpoint_path.c_str());
        Log::log_message(LogLevel3, "checkpoint name size: %lu", checkpoint_name_size);
#endif // DEBUG

        if (checkpoint.second.shard_id > 0) {

            LOG(LogLevel3, "adding shard_id: %lu", checkpoint_size);

            memcpy(buffer_bulk + offset, &checkpoint.second.shard_id, sizeof(int));
            offset += sizeof(int);
        }

        memcpy(buffer_bulk + offset, checkpoint_path.c_str(), checkpoint_name_size);
        offset += checkpoint_name_size;

        LOG(LogLevel3, "checkpoint size: %lu", checkpoint_size);

        memcpy(buffer_bulk + offset, &checkpoint_size, sizeof(size_t));
        offset += sizeof(size_t);

        int fd_reading = ((libc_open_t)dlsym(RTLD_NEXT, "open"))(local_disk_path.c_str(), O_RDONLY);

        assert(fd_reading > 0);

        read(fd_reading, buffer_bulk + offset, checkpoint_size);

        ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd_reading);

        offset += checkpoint_size;
    }

#ifdef DEBUG
    Log::log_message(LogLevel3, "(StorageHierarchy) final offset: %ld", offset);
#endif // DEBUG

    // assert(offset == (total_size + sizeof(size_t)));

    std::string path("checkpoint_bulk");
    path = self_noded_id + path;

    char* pfs_prefix = getenv("PFS_CHECKPOINT_PREFIX");

    std::filesystem::path prefix{pfs_prefix};
    std::filesystem::path full_path = prefix / path;

    LOG(LogLevel1, "(StorageHierarchy) full_path : %s", full_path.c_str())

    int fd_writing = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(full_path.c_str(), O_CREAT | O_WRONLY, 0644);

    assert(fd_writing > 0);

    ssize_t bytes_writen = 0;

    while (bytes_writen < total_size) {
        bytes_writen += ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd_writing, buffer_bulk, total_size - bytes_writen);
    }

#ifdef LOG_BYTES
    // OperationCounter::getInstance().register_operation(PFS, bytes_writen);
#endif // LOG_BYTES

    ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd_writing);

    LOG(LogLevel1, "(StorageHierarchy) bytes flushed: %zd", bytes_writen)

    assert(bytes_writen == total_size);

    free(buffer_bulk);

    return 0;
}

int StorageHierarchy::flush_checkpoints_separate() {

    char* self_noded_id = getenv("TASK_ID");

    LOG(LogLevel3, "(StorageHierarchy) flushing checkpoint files (separate)")

    for (auto checkpoint : this->checkpoints) {

        std::string path = checkpoint.first;
        size_t      size = checkpoint.second.total_size;

        if (checkpoint.second.shard_id < 0) {
            if (atoi(self_noded_id) != (checkpoint.second.node_id + 1) % total_workers) {
                continue;
            }
        }

        std::filesystem::path local_path{"/tmp/"};
        local_path /= checkpoint.first.relative_path();

        LOG(LogLevel3, "(StorageHierarchy) path for reading: %s", local_path.c_str())
        LOG(LogLevel3, "(StorageHierarchy) writting size: %lu", size)

        int fd_reading = ((libc_open_t)dlsym(RTLD_NEXT, "open"))(local_path.c_str(), O_RDONLY);

        if (fd_reading <= 0) {
            std::cerr << path << std::endl;
            perror("file pointer for reading");
        }

        std::filesystem::path pfs_path{getenv("PFS_CHECKPOINT_PREFIX")};
        pfs_path /= checkpoint.first.relative_path();

        if (checkpoint.first.has_parent_path()) {
            std::filesystem::create_directories(pfs_path.parent_path());
        }

        if (checkpoint.second.shard_id > 0) {
            pfs_path += "_";
            pfs_path += std::to_string(checkpoint.second.shard_id);
            size += sizeof(int);
        }

        LOG(LogLevel3, "(StorageHierarchy) path for flushing: %s", pfs_path.c_str())

        int fd_writing = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(pfs_path.c_str(), O_CREAT | O_WRONLY, 0644);

        assert(fd_writing > 0);

        char* buffer = (char*)malloc(size);

        assert(buffer);

        off_t offset = 0;

        if (checkpoint.second.shard_id > 0) {
            memcpy(buffer, &checkpoint.second.shard_id, sizeof(int));
            offset += sizeof(int);
        }

        int ret = read(fd_reading, buffer + offset, size - offset);

        assert(ret > 0);

        ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd_reading);

        ssize_t bytes_writen = ((libc_write_t)dlsym(RTLD_NEXT, "write"))(fd_writing, buffer, size);

#ifdef LOG_BYTES
        // OperationCounter::getInstance().register_operation(PFS, bytes_writen);
#endif // LOG_BYTES

        assert(bytes_writen == size);

        ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd_writing);

        free(buffer);
    }
    return 0;
}

std::filesystem::path StorageHierarchy::get_checkpoint_local_disk_path(const char* path) {

    std::filesystem::path prefix{"/tmp/"};
    std::filesystem::path filename{path};

    std::filesystem::path full_path = prefix / filename;

    return full_path;
}

int StorageHierarchy::close_checkpoint_fd(int original_fd, const std::string& path) {

    LOG(LogLevel1, "(StorageHierarchy) original_fd: %d, path: %s", original_fd, path.c_str())

    auto open_checkpoint_map_element = this->open_checkpoints_map.find({original_fd, path});

    if (open_checkpoint_map_element == this->open_checkpoints_map.end()) {
        LOG(LogLevel1, "(StorageHierarchy) did not find fd in set")
        return -1;
    }

    int fd = open_checkpoint_map_element->second;

    this->open_checkpoints_map.erase({original_fd, path});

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
    OperationType optype,
    int           shard_id) {

    ssize_t bytes_writen = -1;

    if (optype == FOPEN) {

        bytes_writen = this->store(
            buffers,
            sizes,
            buffer_count,
            original_fd,
            node_id,
            original_path,
            mode,
            shard_id);

    } else if (optype == OPEN) {

        bytes_writen = this->store(
            buffers,
            sizes,
            buffer_count,
            original_fd,
            node_id,
            original_path,
            flags,
            shard_id);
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

#ifdef LOG_BYTES
    // OperationCounter::getInstance().register_operation(NLS, bytes_written);
#endif // LOG_BYTES

    assert(bytes_written > 0);

    LOG(LogLevel3, "(StorageHierarchy) Writen with return value: [%d]", bytes_written)

    LOG(LogLevel3, "(StorageHierarchy) adding bytes_writen: %lu to checkpoint map with size: %d", bytes_written, this->checkpoints.size())

    // this->checkpoints.insert_or_assign(path, );
    this->checkpoints[path].total_size += bytes_written;

    return bytes_written;
}

ssize_t StorageHierarchy::store(
    void**      buffers,
    size_t*     sizes,
    int         buffer_count,
    int         original_fd,
    int         node_id,
    const char* original_path,
    int         flags,
    int         shard_id) {

    LOG(LogLevel2, "(StorageHierarchy) store request with path: [%s], original_fd: [%d], node_id: [%d], and flags: [%d]", get_checkpoint_local_disk_path(original_path).c_str(), original_fd, node_id, flags)
    LOG(LogLevel3, "(StorageHierarchy) buffer_count: %d", buffer_count)

    int node_local_fd;

    std::filesystem::path local_path{"/tmp/"};
    std::filesystem::path path{original_path};
    local_path /= path.relative_path();

    if (path.has_parent_path()) {
        std::filesystem::create_directories(local_path.parent_path());
    }

    auto open_checkpoint_map_element = this->open_checkpoints_map.find({original_fd, original_path});

    if (open_checkpoint_map_element == this->open_checkpoints_map.end()) {

        LOG(LogLevel3, "Creating file: %s", local_path.c_str())

        node_local_fd = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(
            local_path.c_str(),
            flags,
            0644);

        this->checkpoints[path].total_size = 0;
        this->checkpoints[path].shard_id   = shard_id;
        this->checkpoints[path].node_id    = node_id;

        assert(node_local_fd > 0);

        LOG(LogLevel3, "(StorageHierarchy) Opened new fd: [%d], with flags: %d", node_local_fd, flags)

        this->open_checkpoints_map.insert({
            {original_fd, original_path},
            node_local_fd
        });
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
    const char* mode,
    int         shard_id) {

    LOG(LogLevel2, "(StorageHierarchy) store request with path: [%s], original_fd: [%d], node_id: [%d], and mode: [%s]", get_checkpoint_local_disk_path(original_path).c_str(), original_fd, node_id, mode)

    int node_local_fd;

    std::filesystem::path local_path{"/tmp/"};
    std::filesystem::path path{original_path};
    local_path /= path.relative_path();

    if (path.has_parent_path()) {
        std::filesystem::create_directories(local_path.parent_path());
    }

    LOG(LogLevel2, "(StorageHierarchy) local path: %s", local_path.c_str());

    auto open_checkpoint_map_element = this->open_checkpoints_map.find({original_fd, original_path});

    if (open_checkpoint_map_element == this->open_checkpoints_map.end()) {

        LOG(LogLevel3, "Creating file: %s", local_path.c_str())

        FILE* file_stream = ((libc_fopen64_t)dlsym(RTLD_NEXT, "fopen64"))(
            local_path.c_str(),
            mode);

        assert(file_stream);

        this->checkpoints[path].total_size = 0;
        this->checkpoints[path].shard_id   = shard_id;
        this->checkpoints[path].node_id    = node_id;

        node_local_fd = fileno(file_stream);

        LOG(LogLevel3, "(StorageHierarchy) Opened new fd: [%d], with mode: %s", node_local_fd, mode)

        this->open_checkpoints_map.insert({
            {original_fd, original_path},
            node_local_fd
        });
    } else {

        node_local_fd = open_checkpoint_map_element->second;

        LOG(LogLevel3, "(StorageHierarchy) using opened fd: [%d]", node_local_fd)
    }

    return this->save_data(buffers, sizes, buffer_count, node_local_fd, path);
}
