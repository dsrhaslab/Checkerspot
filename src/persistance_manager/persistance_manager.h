#ifndef PERSISTANCE_MANAGER_H
#define PERSISTANCE_MANAGER_H 


class PersistanceManager {
public:
    PersistanceManager();
    PersistanceManager(PersistanceManager &&) = default;
    PersistanceManager(const PersistanceManager &) = default;
    PersistanceManager &operator=(PersistanceManager &&) = default;
    PersistanceManager &operator=(const PersistanceManager &) = default;
    ~PersistanceManager();

    bool launch_listener_thread();

private:
    
};

#endif  // PERSISTANCE_MANAGER_H
