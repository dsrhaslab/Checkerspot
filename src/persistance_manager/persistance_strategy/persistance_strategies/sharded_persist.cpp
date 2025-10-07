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
    int                   node_id) {

    for (uint i = 0; i < worker_vector.size(); i++) {

        if (i == node_id) {
            continue;
        }

        close_fd_on_target_RPC->run_close_checkpoint_on_target_RPC(
            worker_vector[i]->worker_server_address.c_str(),
            original_fd,
            node_id);
    }
    return StorageHierarchy::getInstance().close_checkpoint_fd(original_fd, node_id);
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

    LOG(LogLevel1, "(ShardedPersist) persist called");

    ssize_t bytes_writen;

    size_t total_size = 0;
    for (int i = 0; i < buffer_count; i++) {
        total_size += sizes[i];
    }

    LOG(LogLevel2, "(ShardedPersist) total_size: %lu", total_size);

#ifdef DEBUG
    Log::log_message(LogLevel3, "(ShardedPersist) buffer_count: %d", buffer_count);
    for (int i = 0; i < buffer_count; i++) {
        Log::log_message(LogLevel3, "(ShardedPersist) original size: %lu", sizes[i]);
    }
#endif // DEBUG

    // what if worker_vector.size() is not a divisor of total_size
    size_t shard_size = total_size / (worker_vector.size() - 1);
    size_t remainder  = total_size % (worker_vector.size() - 1);

    LOG(LogLevel2, "(ShardedPersist) shard_size: %d", shard_size);
    LOG(LogLevel2, "(ShardedPersist) remainder: %d", remainder);

    int current_buffer_index = 0;
    int local_buffer_offset  = 0;
    int global_offset        = 0;
    int shard_id             = 1;

    for (int i = 0; i < worker_vector.size(); i++) {

        if (i == node_id) {
            continue;
        }

        std::vector<void*>  local_buffers;
        std::vector<size_t> local_sizes;

        // write the remainder along with the forst write
        size_t bytes_left = shard_size + remainder;

        // writte the size of the shard at the start
        size_t partition_size = shard_size + remainder;

        local_buffers.push_back(&partition_size);
        local_sizes.push_back(sizeof(size_t));

        remainder = 0;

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
        LOG(LogLevel2, "(ShardedPersist) bytes_left: %d", bytes_left);

        LOG(LogLevel2, "(ShardedPersist) number of buffers: %d", local_buffers.size())

#ifdef DEBUG
        size_t total = 0;
        for (auto var : local_sizes) {
            Log::log_message(LogLevel3, "(ShardedPersist) local_size: %lu", var);
            total += var;
        }
        Log::log_message(LogLevel3, "(ShardedPersist) total: %lu", total);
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
            shard_id,
            false);

        shard_id++;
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

    // fake the writting being done
    return total_size;
}
