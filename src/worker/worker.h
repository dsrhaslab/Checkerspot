#include <string>

#ifndef WORKER_H
#define WORKER_H

// class to encapsulate worker
//  can be augmented with stuff like "rack"
class Worker {
  public:
    Worker() = delete;
    Worker(std::string ip, std::string port);
    ~Worker();

    std::string worker_server_address;
    std::string worker_client_address;
};

#endif // WORKER_H
