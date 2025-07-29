#include "worker.h"
#include <cassert>
#include <cstdlib>
#include <string>

Worker::Worker(std::string ip, std::string port) {

    const char* prefix_char = getenv("MERCURY_PREFIX");
    assert(prefix_char);

    std::string prefix{prefix_char};

    this->worker_server_address = prefix + "://" + ip + ":" + port;
    this->worker_client_address = prefix + "://" + ip;
}

Worker::~Worker() {
}
