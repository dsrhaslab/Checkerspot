#include <fcntl.h>
int main(int argc, char *argv[])
{
    int fd = open("test_open_file", O_APPEND | O_CREAT | O_WRONLY);
    return 0;
}
