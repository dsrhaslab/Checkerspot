#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <map>
#include <string>
#include <sys/types.h>
#include <unistd.h>
#include <utility>

int main(int argc, char* argv[]) {

    std::filesystem::path bulk_directory_path{argv[1]};

    std::map<int, std::filesystem::path> paths_per_epoch;

    for (auto bulk_file_path : std::filesystem::directory_iterator(bulk_directory_path)) {
        int epoch              = atoi(bulk_file_path.path().filename().c_str());
        paths_per_epoch[epoch] = bulk_file_path.path();
    }

    for (auto epoch : paths_per_epoch) {

        std::map<int, std::pair<off_t, char*>> shards;

        size_t total_size = 0;

        for (auto var : std::filesystem::directory_iterator(epoch.second)) {

            size_t file_size = var.file_size();
            total_size += file_size - sizeof(int);

            int fd_reading = open(var.path().c_str(), O_RDONLY);

            assert(fd_reading > 0);

            char* buffer = (char*)malloc(file_size);
            assert(buffer);

            assert(read(fd_reading, buffer, file_size) > 0);

            close(fd_reading);

            int shard_id = *(int*)(buffer);

            shards[shard_id] = {sizeof(int), buffer};
        }

        char* checkpoint_buffer        = (char*)malloc(total_size);
        off_t checkpoint_buffer_offset = 0;

        size_t bytes_written = 0;

        while (bytes_written < total_size) {

            for (auto var : shards) {

                int shard_id = var.first;

                size_t shard_size = *(size_t*)(shards[shard_id].second + shards[shard_id].first);
                shards[shard_id].first += sizeof(size_t);

                memcpy(
                    checkpoint_buffer + checkpoint_buffer_offset,
                    shards[shard_id].second + shards[shard_id].first,
                    shard_size);

                checkpoint_buffer_offset += shard_size;
                shards[shard_id].first += shard_size;
                bytes_written += shard_size + sizeof(size_t);
            }
        }

        std::filesystem::path checkpoint_path{"checkpoints_cmp"};
        // checkpoint_path /= epoch.second.parent_path() / epoch.second.filename() / (std::to_string(epoch.first) + "checkpoint.pt");
        checkpoint_path /= (std::to_string(epoch.first) + "checkpoint.pt");
        std::filesystem::create_directories(checkpoint_path.parent_path());

        int fd_writting = open(checkpoint_path.c_str(), O_WRONLY | O_CREAT, 0644);

        assert(fd_writting > 0);

        write(fd_writting, checkpoint_buffer, checkpoint_buffer_offset);

        for (auto var : shards) {
            free(var.second.second);
        }
        free(checkpoint_buffer);
        close(fd_writting);
    }

    return 0;
}
