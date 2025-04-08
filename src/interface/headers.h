#include <cstdio>
#include <fcntl.h>

using libc_open_t            = int (*)(const char*, int);
using libc_open_variadic_t   = int (*)(const char*, int, ...);
using libc_open64_t          = int (*)(const char*, int);
using libc_open64_variadic_t = int (*)(const char*, int, ...);
using libc_fopen_t           = FILE* (*)(const char*, const char*);
using libc_fopen64_t         = FILE* (*)(const char*, const char*);

using libc_write_t  = ssize_t (*)(int, const void*, size_t);
using libc_writev_t = ssize_t (*)(int, const struct iovec*, int);

using libc_close_t  = int (*)(int);
using libc_fclose_t = int (*)(FILE*);
