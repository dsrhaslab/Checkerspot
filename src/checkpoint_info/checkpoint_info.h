#ifndef __CHECKPOINT_INFO_H__
#define __CHECKPOINT_INFO_H__

#include <string>
enum OperationType {
    FOPEN,
    OPEN
};


class CheckpointInfo{
public:
    CheckpointInfo() = delete;

    CheckpointInfo(std::string path, int flags);
    CheckpointInfo(std::string path, std::string mode);


    ~CheckpointInfo();

    std::string path;
    std::string mode;
    OperationType operation;
    int flags;

};

#endif //__CHECKPOINT_INFO_H__
