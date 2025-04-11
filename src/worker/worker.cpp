#include "worker.h"
#include <string>


Worker::Worker(std::string ip_address) {
    this->ip_address = ip_address;
}

Worker::~Worker() {
}

std::string Worker::get_ip(){
    return this->ip_address;
}
