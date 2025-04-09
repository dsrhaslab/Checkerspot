
#include "persistance_manager.h"
#include "src/logging/logger.h"
#include <cstdlib>
#include <string>
#include <thread>
#include <unistd.h>

PersistanceManager::PersistanceManager() {
}

PersistanceManager::~PersistanceManager() {
}

void task(std::string msg){
    sleep(rand() % 3);
    printf("im a thread lmao + %s\n", msg.c_str());
}

bool PersistanceManager::launch_listener_thread(){
    std::thread t1(task, "ratio1");
    std::thread t2(task, "ratio2");
    std::thread t3(task, "ratio3");

    t1.detach();
    t2.detach();
    t3.detach();

    return true;
}
