#include "logger.h"

Log::Log(){}

Log::~Log() = default;


void Log::log_message(std::string str, LogLevel loglevel){
    printf("[debug] %s\n", str.c_str());
}

