#include <string>

#ifndef WORKER_H
#define WORKER_H

//class to encapsulate worker
// can be augmented with stuff like "rack"
class Worker{
public:
    Worker() = delete;
    Worker(std::string ip_address);
    ~Worker();

    std::string get_ip();

private:
    std::string ip_address;
};

#endif  // WORKER_H
