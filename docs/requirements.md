
1 the system should intercept libc system calls
    1.1 the system should intercept `open` system calls
        1.1.1 the system should intercept the system call - `open`
        1.1.2 the system should intercept the system call - `open64`
        1.1.3 the system should intercept the system call - `fopen`
        1.1.4 the system should intercept the system call - `fopen64`
    1.2 the system should intercept `write` system calls
        1.2.1 the system should intercept the system call - `write`
        1.2.2 the system should intercept the system call - `writev`
    1.3 the system should intercept `close` system calls
        1.3.1 the system should intercept the system call - `close`
        1.3.2 the system should intercept the system call - `fclose`

2 the system should read configuration options from a configuration file
    1.1 the configuration file should define the checkpoint name pattern
    1.2 the configuration file should define the parallelism scheme
    1.3 the configuration file should define the storage layers

3 the system should read some options from environment variables
    1.1 the path of the configuration file
    1.2 the neighboring node ip addresses

    

