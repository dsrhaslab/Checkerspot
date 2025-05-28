

class TargetCheckpointId {
  public:
    TargetCheckpointId(int original_fd, int node_id);
    ~TargetCheckpointId() = default;

    bool operator==(TargetCheckpointId& identifier);

    int original_fd;
    int node_id;
};
