#include <fcntl.h>
#include <unistd.h>
int main(int argc, char *argv[])
{
    int fd = open("checkpoint", O_APPEND | O_CREAT | O_WRONLY);

    sleep(100000000);
    
    return 0;
}
