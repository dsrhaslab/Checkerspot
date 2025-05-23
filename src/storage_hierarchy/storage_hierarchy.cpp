#include "storage_hierarchy.h"
#include "src/interface/headers.h"
#include "src/logging/logger.h"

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

int StorageHierarchy::store(MercuryState* mercury_state) {

    std::stringstream stream;

    // stream << "/tmp/" << mercury_state->path;
    stream << "/tmp/checkpoint.pt";

#ifdef DEBUG
    Log::log_message(LogLevel2, "store request with path: [%s]", stream.str().c_str());
#endif // DEBUG

    int fd = ((libc_open_variadic_t)dlsym(RTLD_NEXT, "open"))(
        stream.str().c_str(),
        O_WRONLY | O_CREAT | O_APPEND,
        0644);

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

    ((libc_close_t)dlsym(RTLD_NEXT, "close"))(fd);

    return bytes_writen;
}
