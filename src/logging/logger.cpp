#include "logger.h"
#include <cstdarg>

#include <chrono>
#include <stdarg.h>
#include <stdio.h>
#include <sys/syscall.h>
#include <unistd.h>

#define gettid() syscall(SYS_gettid)

using namespace std::chrono;

Log::Log() {}

Log::~Log() = default;

void Log::log_message(LogLevel loglevel, std::string format, ...) {

    long ms = system_clock::now().time_since_epoch().count();

    char    buffer[1024 * 16];
    va_list argptr;
    va_start(argptr, format);
    vsprintf(buffer, format.c_str(), argptr);
    va_end(argptr);

    switch (loglevel) {
    case LogLevel1:
        printf("[%ld](%d, %ld)[debug1]->%s\n", ms, getpid(), gettid(), buffer);
        break;
    case LogLevel2:
        printf("[%ld](%d, %ld)[debug2]----->%s\n", ms, getpid(), gettid(), buffer);
        break;
    case LogLevel3:
        printf("[%ld](%d, %ld)[debug3]--------->%s\n", ms, getpid(), gettid(), buffer);
        break;
    default:
        printf("%s\n", buffer);
        break;
    }

    fflush(stdout);

    va_end(argptr);
}
