#include "storage_hierarchy.h"
#include "src/interface/headers.h"
#include "src/logging/logger.h"
#include "src/mercury/mercury_state.h"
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

int StorageHierarchy::close_checkpoint_fd(MercuryState* mercury_state) {
    std::stringstream stream;

    // stream << "/tmp/" << mercury_state->path;
    stream << "/tmp/checkpoint.pt";

    auto open_checkpoint_map_element = this->open_checkpoints_map.find(stream.str());

    if(open_checkpoint_map_element == this->open_checkpoints_map.end()){
        return -1;
    }

    int fd = open_checkpoint_map_element->second;

    this->open_checkpoints_map.erase(stream.str());

    return ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd);
}



StorageHierarchy& StorageHierarchy::getInstance() {
    static StorageHierarchy instance; // Guaranteed to be destroyed.
                                      // Instantiated on first use.
    return instance;
}

int StorageHierarchy::store(MercuryState* mercury_state) { return 0; };

int StorageHierarchy::store(MercuryState* mercury_state, int flags) {

    std::stringstream stream;

    // stream << "/tmp/" << mercury_state->path;
    stream << "/tmp/checkpoint.pt";

#ifdef DEBUG
    Log::log_message(LogLevel2, "store request with path: [%s], and flags: [%d]", stream.str().c_str(), flags);
#endif // DEBUG

    int fd;

    auto open_checkpoint_map_element = this->open_checkpoints_map.find(stream.str());

    if (open_checkpoint_map_element == this->open_checkpoints_map.end()) {

        fd = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(
            stream.str().c_str(),
            flags,
            0644);

        this->open_checkpoints_map.insert({stream.str(), fd});
    } else {
        fd = open_checkpoint_map_element->second;
    }

#ifdef DEBUG
    Log::log_message(LogLevel3, "Writing to path: [%s] with fd: [%d]", stream.str().c_str(), fd);
#endif // DEBUG

    assert(fd != -1);

    ssize_t bytes_writen = ((libc_write_t)dlsym(RTLD_NEXT, "write"))(
        fd,
        mercury_state->buffer,
        mercury_state->size);

    assert(bytes_writen > 0);

#ifdef DEBUG
    Log::log_message(LogLevel3, "Writen with return value: [%d]", bytes_writen);
#endif // DEBUG

    return bytes_writen;
}

int StorageHierarchy::store(MercuryState* mercury_state, const char* mode) {

    std::stringstream stream;

    // stream << "/tmp/" << mercury_state->path;
    stream << "/tmp/checkpoint.pt";

    int fd;

    auto open_checkpoint_map_element = this->open_checkpoints_map.find(stream.str());

    if (open_checkpoint_map_element == this->open_checkpoints_map.end()) {

        FILE* file = ((libc_fopen_t)dlsym(RTLD_NEXT, "fopen"))(
            stream.str().c_str(),
            mode);

        assert(file);

        fd = fileno(file);

        this->open_checkpoints_map.insert({stream.str(), fd});
    } else {
        fd = open_checkpoint_map_element->second;
    }

#ifdef DEBUG
    Log::log_message(LogLevel2, "store request with path: [%s], and mode [%s]", stream.str().c_str(), mode);
#endif // DEBUG

#ifdef DEBUG
    Log::log_message(LogLevel3, "Writing to path: [%s] with fd: [%d]", stream.str().c_str(), fd);
#endif // DEBUG

    ssize_t bytes_writen = ((libc_write_t)dlsym(RTLD_NEXT, "write"))(
            fd,
        mercury_state->buffer,
        mercury_state->size);
    
    // ssize_t bytes_writen = fwrite(
    //     mercury_state->buffer,
    //     1,
    //     mercury_state->size,
    //     file);

    assert(bytes_writen > 0);

#ifdef DEBUG
    Log::log_message(LogLevel3, "Writen with return value: [%d]", bytes_writen);
#endif // DEBUG

    return bytes_writen;
}
