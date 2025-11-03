#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <iostream>
#include <ostream>
#include <string>
#include <unistd.h>

int main(int argc, char* argv[]) {

    std::filesystem::path bulk_directory_path{argv[1]};

    ssize_t ret;

    for (auto bulk_file_path : std::filesystem::directory_iterator(bulk_directory_path)) {

        std::filesystem::path bulk_file = bulk_file_path.path();

        int fd_reading = open(bulk_file.c_str(), O_RDONLY);
        assert(fd_reading);

        size_t total_size = std::filesystem::file_size(bulk_file);

        char* buffer = (char*)malloc(total_size);

        assert(buffer);

        size_t bytes_read = 0;

        while (bytes_read < total_size) {
            bytes_read += read(fd_reading, buffer + bytes_read, total_size - bytes_read);
        }

        assert(bytes_read == total_size);

        long    offset = 0;
        size_t* local_size;

        while (offset < total_size) {

            std::string path{buffer + offset};

            offset += path.size() + 1;

            std::filesystem::path file_path{path};
            file_path = file_path.relative_path();

            std::cout << "path:" << file_path << std::endl;

            if (file_path.has_parent_path()) {
                std::filesystem::create_directories(file_path.parent_path());
            }

            local_size = (size_t*)(buffer + offset);
            offset += sizeof(size_t);

            std::cout << "local_size:" << *local_size << std::endl;

            int fd_writing = open(file_path.c_str(), O_WRONLY | O_CREAT, 0644);
            assert(fd_writing);

            ret = write(fd_writing, buffer + offset, *local_size);

            assert(ret == *local_size);

            close(fd_writing);

            offset += *local_size;

            std::cout << "offset:" << offset << std::endl;
        }

        assert(offset == total_size);

        close(fd_reading);
        free(buffer);
    }

    return 0;
}
