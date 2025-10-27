#include <arpa/inet.h>
#include <cstddef>
#include <cstdlib>
#include <netinet/in.h>
#include <string>
#include <sys/types.h>
#include <vector>

#include "sharded_persist.h"
#include "src/checkpoint_info/checkpoint_info.h"
#include "src/logging/logger.h"
#include "src/mercury/close_fd_on_target_RPC.h"
#include "src/storage_hierarchy/storage_hierarchy.h"
#include "src/worker/worker.h"

int ShardedPersist::close_checkpoint_fd(
    CloseFDOnTargetRPC*   close_fd_on_target_RPC,
    std::vector<Worker*>& worker_vector,
    int                   original_fd,
    int                   node_id,
    std::string&          path) {

    for (uint i = 0; i < worker_vector.size(); i++) {

        if (i == node_id) {
            continue;
        }

        close_fd_on_target_RPC->run_close_checkpoint_on_target_RPC(
            worker_vector[i]->worker_server_address.c_str(),
            original_fd,
            path.c_str());
    }
    // return StorageHierarchy::getInstance().close_checkpoint_fd(original_fd, path.c_str());
    return 0;
}

ssize_t ShardedPersist::persist(
    PersistanceRPC*       persistance_RPC,
    std::vector<Worker*>& worker_vector,
    CheckpointInfo*       checkpoint_info,
    void**                buffers,
    size_t*               sizes,
    int                   buffer_count,
    int                   original_fd,
    int                   node_id) {

    ssize_t bytes_writen;

    size_t total_size = 0;
    for (int i = 0; i < buffer_count; i++) {
        total_size += sizes[i];
    }

    LOG(LogLevel2, "(ShardedPersist) total_size: %lu", total_size);

#ifdef DEBUG
    for (int i = 0; i < buffer_count; i++) {
        Log::log_message(LogLevel3, "(ShardedPersist) original size: %lu", sizes[i]);
    }
#endif // DEBUG

    // what if worker_vector.size() is not a divisor of total_size
    int shard_size = total_size / (worker_vector.size() - 1);
    int remainder  = total_size % (worker_vector.size() - 1);

    LOG(LogLevel2, "(ShardedPersist) shard_size: %d", shard_size);
    LOG(LogLevel2, "(ShardedPersist) remainder: %d", remainder);

    int current_buffer_index = 0;
    int local_buffer_offset  = 0;
    int global_offset        = 0;

    for (int i = 0; i < worker_vector.size(); i++) {

        if (i == node_id) {
            continue;
        }

        std::vector<void*>  local_buffers;
        std::vector<size_t> local_sizes;

        // write the remainder along with the first write
        size_t bytes_left = shard_size + remainder;
        remainder         = 0;

        size_t segment_size = bytes_left;

        LOG(LogLevel2, "(ShardedPersist) segment_size: %lu", segment_size)

        local_buffers.push_back(&segment_size);
        local_sizes.push_back(sizeof(size_t));

        while (bytes_left > 0) {

            if ((local_buffer_offset + bytes_left) > sizes[current_buffer_index]) {
                local_buffers.push_back((char*)buffers[current_buffer_index] + local_buffer_offset);
                local_sizes.push_back(sizes[current_buffer_index] - local_buffer_offset);

                bytes_left -= sizes[current_buffer_index] - local_buffer_offset;
                local_buffer_offset = 0;

                current_buffer_index++;

            } else {
                local_buffers.push_back((char*)buffers[current_buffer_index] + local_buffer_offset);
                local_sizes.push_back(bytes_left);

                local_buffer_offset += bytes_left;
                bytes_left = 0;
            }
        }

        LOG(LogLevel2, "(ShardedPersist) number of buffers: %d", local_buffers.size())

#ifdef DEBUG
        for (auto var : local_sizes) {
            Log::log_message(LogLevel3, "(ShardedPersist) local_size: %lu", var);
        }
#endif // DEBUG

        ssize_t ret = persistance_RPC->run_persistance_RPC(
            worker_vector[i]->worker_server_address.c_str(),
            checkpoint_info->path.c_str(),
            &local_buffers[0],
            &local_sizes[0],
            local_buffers.size(),
            original_fd,
            node_id,
            checkpoint_info->flags,
            checkpoint_info->mode.c_str(),
            checkpoint_info->operation,
            i,
            false);
    }

    // bytes_writen = StorageHierarchy::getInstance().store(
    //     buffers,
    //     sizes,
    //     buffer_count,
    //     original_fd,
    //     node_id,
    //     checkpoint_info->path.c_str(),
    //     checkpoint_info->flags,
    //     checkpoint_info->mode.c_str(),
    //     checkpoint_info->operation);
    //
    // return bytes_writen;

    return total_size;
}
