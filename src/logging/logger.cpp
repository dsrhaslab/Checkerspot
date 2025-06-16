#include "logger.h"
#include <cstdarg>

#include <stdarg.h>
#include <stdio.h>

Log::Log() {}

Log::~Log() = default;

// void Log::log_message(std::string str, LogLevel loglevel) {
//     printf("[debug] %s\n", str.c_str());
// }

void Log::log_message(LogLevel loglevel, std::string format, ...) {

    char    buffer[1024 * 16];
    va_list argptr;
    va_start(argptr, format);
    vsprintf(buffer, format.c_str(), argptr);
    va_end(argptr);

    switch (loglevel) {
    case LogLevel1:
        printf("[debug1]->%s\n", buffer);
        break;
    case LogLevel2:
        printf("[debug2]----->%s\n", buffer);
        break;
    case LogLevel3:
        printf("[debug3]--------->%s\n", buffer);
        break;
    default:
        printf("%s\n", buffer);
        break;
    }

        fflush(stdout);

    va_end(argptr);
}
