#include "operation_counter.h"
#include "src/interface/headers.h"

#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <dlfcn.h>
#include <fcntl.h>
#include <iostream>
#include <ostream>
#include <sstream>
#include <unistd.h>

OperationCounter::OperationCounter() {
}

OperationCounter::~OperationCounter() {
    std::stringstream stream{getenv("TASK_ID")};

    for (auto var : this->counter_map) {
        switch (var.first) {
        case PFS:
            stream << "Operations on the PFS: ";
            break;
        case NLS:
            stream << "Operations on the NLS: ";
            break;
        case REMOTE_NLS:
            stream << "Operations on REMOTE_NLS: ";
            break;
        }
        stream << "Operation_Number: " << var.second.write_operations << "; ";
        stream << "Number_of_Bytes_Writes_written: " << var.second.bytes_written << std::endl;
    }

    std::cout << stream.str() << std::endl;
}

OperationCounter& OperationCounter::getInstance() {

    static OperationCounter instance;

    return instance;
}

void OperationCounter::register_operation(Disk_type disk_type, size_t bytes) {

    WriteLock lock{this->mutex};

    this->counter_map[disk_type].write_operations++;
    this->counter_map[disk_type].bytes_written += bytes;
}
