#ifndef PERSISTANCE_MANAGER_H
#define PERSISTANCE_MANAGER_H 


#include <thread>
class PersistanceManager {
public:
    PersistanceManager();
    PersistanceManager(PersistanceManager &&) = default;
    PersistanceManager &operator=(PersistanceManager &&) = default;
    ~PersistanceManager();

    bool launch_listener_thread();

private:

    static void task();


    std::thread listener_thread;
};

#endif  // PERSISTANCE_MANAGER_H
