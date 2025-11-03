#include <cstddef>
#include <map>
#include <mutex>
#include <shared_mutex>
#include <sys/types.h>

enum Disk_type {
    PFS,
    NLS,
    REMOTE_NLS
};

// https://stackoverflow.com/a/6450579
typedef std::shared_mutex      Lock;
typedef std::unique_lock<Lock> WriteLock; // C++ 11

struct Operation {
    ulong write_operations;
    size_t bytes_written;
};

class OperationCounter {

  public:
    // std::shared_mutex mutex;

    void register_operation(Disk_type disk_type, size_t bytes);

    static OperationCounter& getInstance();

    ~OperationCounter();

  private:

    Lock mutex;

    std::map<Disk_type, Operation> counter_map;

    OperationCounter();

    OperationCounter(const OperationCounter&) = delete;
    void operator=(const OperationCounter&)   = delete;
};

