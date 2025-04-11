#include <string>

#ifndef WORKER_H
#define WORKER_H

//class to encapsulate worker
// can be augmented with stuff like "rack"
class Worker{
public:
    Worker() = delete;
    Worker(char* server_ip_address);
    ~Worker();

    char* server_ip_address;
};

#endif  // WORKER_H
