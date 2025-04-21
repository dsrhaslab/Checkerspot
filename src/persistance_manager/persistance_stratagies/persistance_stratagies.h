// https://refactoring.guru/design-patterns/strategy/cpp/example

#ifndef PERSISTANCE_STRATEGY_H
#define PERSISTANCE_STRATEGY_H

#include <vector>

#include "src/worker/worker.h"

#define SENDER_PORT 2000

class PersistanceStrategy {

  public:
    virtual ~PersistanceStrategy()                                                                = default;
    virtual void persist(std::vector<Worker>& workers, const struct iovec* iov, int iovcnt, const char* path) = 0;

    virtual void send_data(Worker destination_worker, std::string message);
};

#endif // !PERSISTANCE_STRATEGY_H
