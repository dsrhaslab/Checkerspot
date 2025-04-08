//
// Created by dantas on 17/07/21.
//

#ifndef THESIS_POSIX_FILE_SYSTEM_H
#define THESIS_POSIX_FILE_SYSTEM_H

/**
 * init_method: constructor of the PosixFileSystem.
 * This method is executed before the program executes its main (). Under shared
 * objects, this occurs at load time. The method needs to use printf instead of
 * std::cout due to a static initialization order problem.
 * (https://stackoverflow.com/questions/16746166/using-cout-in-constructor-gives-segmentation-fault)
 */
#include <chrono>
#include <cstdio>
#include <thread>
static __attribute__((constructor)) void init_method() {
    std::printf("Monarch constructor\n");
}

/**
 * destroy_method: destructor of the PosixFileSystem.
 * This method will execute once the main process (main ()) has returned or
 * exit() is called.
 */
static __attribute__((destructor)) void destroy_method() {
    std::printf("Monarch destructor\n");
}

/**
 * open:
 * @param path
 * @param flags
 * @param ...
 * @return
 */
extern "C" int open(const char* path, int flags, ...);

/**
  write:
  @param fd
  @param buf
  @param count
  @return
  */
extern "C" ssize_t write(int fd, const void* buf, size_t count);

/**
  write:
  @param fd
  @param iov
  @param iovcnt
  @return
  */
extern "C" ssize_t writev(int fd, const struct iovec *iov, int iovcnt);



/**
 * close:
 * @param fd
 * @return
 */
extern "C" int close(int fd);

#if defined(__USE_LARGEFILE64)
/**
 * pread64:
 * @param pathname
 * @param mode
 * @return
 */
extern "C" FILE* fopen64(const char* pathname, const char* mode);

/**
 * open64:
 * @param path
 * @param flags
 * @param ...
 * @return
 */
extern "C" int open64(const char* path, int flags, ...);

#endif // __USE_LARGEFILE64

#endif // THESIS_POSIX_FILE_SYSTEM_H
