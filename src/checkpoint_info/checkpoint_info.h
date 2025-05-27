#ifndef __CHECKPOINT_INFO_H__
#define __CHECKPOINT_INFO_H__

enum OperationType {
    FOPEN,
    OPEN
};


class CheckpointInfo{
public:
    CheckpointInfo() = delete;

    CheckpointInfo(const char* path, int flags);
    CheckpointInfo(const char* path, const char* mode);


    ~CheckpointInfo() = default;

    const char* path;
    OperationType operation;
    int flags;
    const char* mode;

};

#endif //__CHECKPOINT_INFO_H__
