#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <iostream>
#include <map>
#include <ostream>
#include <string>
#include <unistd.h>
#include <utility>
#include <vector>



int main(int argc, char* argv[]) {

    std::filesystem::path bulk_directory_path{argv[1]};

    ssize_t ret;

    std::map<std::filesystem::path, std::map<int, std::pair<char*, size_t>>> big_map;

    std::vector<void*> buffers;

    for (auto bulk_file_path : std::filesystem::directory_iterator(bulk_directory_path)) {

        std::filesystem::path bulk_file = bulk_file_path.path();

        int fd_reading = open(bulk_file.c_str(), O_RDONLY);
        assert(fd_reading);

        size_t total_size = std::filesystem::file_size(bulk_file);

        std::cout << "total_size:" << total_size << std::endl;

        char* buffer = (char*)malloc(total_size);
        buffers.push_back(buffer);

        assert(buffer);

        ret = read(fd_reading, buffer, total_size);

        close(fd_reading);

        assert(ret == total_size);

        long    offset = 0;
        size_t* local_size;

        while (offset < total_size) {

            int shard_id = *(int*)(buffer + offset);
            offset += sizeof(int);

            std::string path{buffer + offset};

            offset += path.size() + 1;

            std::filesystem::path file_path{path};
            file_path = file_path.relative_path();

            std::cout << "path:" << file_path << std::endl;

            local_size = (size_t*)(buffer + offset);
            offset += sizeof(size_t);

            std::cout << "local_size:" << *local_size << std::endl;

            // big_map[file_path][shard_id].push_back({buffer + offset, local_size});
            big_map[file_path][shard_id] = {buffer + offset, *local_size};

            offset += *local_size;

            std::cout << "offset:" << offset << std::endl;
        }
    }

    for (auto path : big_map) {

        std::map<int, std::pair<off_t, char*>> shards;

        size_t total_size = 0;

        for (auto shard_id_elem : path.second) {

            size_t file_size = shard_id_elem.second.second;
            total_size += file_size;

            char* buffer = shard_id_elem.second.first;

            int shard_id = shard_id_elem.first;

            shards[shard_id] = {0, buffer};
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
        checkpoint_path /= path.first;
        std::filesystem::create_directories(checkpoint_path.parent_path());

        int fd_writting = open(checkpoint_path.c_str(), O_WRONLY | O_CREAT, 0644);

        assert(fd_writting > 0);

        write(fd_writting, checkpoint_buffer, checkpoint_buffer_offset);

        // for (auto var : shards) {
        //     free(var.second.second);
        // }
        free(checkpoint_buffer);
        close(fd_writting);
    }

    for(auto var : buffers) {
        free(var);
    }

    return 0;
}
