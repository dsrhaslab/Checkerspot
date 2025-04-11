#include <string>

#ifndef LOG_H
#define LOG_H

enum LogLevel {
    LogLevel1,
    LogLevel2,
    LogLevel3
};
class Log {

public:
    Log();
    ~Log();

    // static void log_message(std::string str, LogLevel loglevel);
    static void log_message(std::string str, LogLevel loglevel, ...);

};

#endif /* LOG_H */

