#include <string>

#ifndef LOG_H
#define LOG_H

#ifdef DEBUG
#define LOG(x, y, ...) Log::log_message(x, y, ##__VA_ARGS__);
#endif // DEBUG
#ifndef DEBUG
#define LOG(x, y, ...) 
#endif // !DEBUG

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
    static void log_message(LogLevel loglevel, std::string str, ...);
};

#endif /* LOG_H */
