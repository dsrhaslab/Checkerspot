#include "logger.h"
#include <cstdarg>

#include <stdarg.h>
#include <stdio.h>
#include <unistd.h>

#include <sys/syscall.h>
#define gettid() syscall(SYS_gettid)


Log::Log() {}

Log::~Log() = default;


void Log::log_message(LogLevel loglevel, std::string format, ...) {

    char    buffer[1024 * 16];
    va_list argptr;
    va_start(argptr, format);
    vsprintf(buffer, format.c_str(), argptr);
    va_end(argptr);

    switch (loglevel) {
    case LogLevel1:
        printf("(%d, %ld)[debug1]->%s\n", getpid(), gettid(), buffer);
        break;
    case LogLevel2:
        printf("(%d, %ld)[debug2]----->%s\n", getpid(), gettid(), buffer);
        break;
    case LogLevel3:
        printf("(%d, %ld)[debug3]--------->%s\n", getpid(), gettid(), buffer);
        break;
    default:
        printf("%s\n", buffer);
        break;
    }

    fflush(stdout);

    va_end(argptr);
}
