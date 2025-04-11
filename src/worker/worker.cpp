#include "worker.h"
#include <string>


Worker::Worker(char* ip_address) {
    this->server_ip_address = ip_address;
}

Worker::~Worker() {
}
