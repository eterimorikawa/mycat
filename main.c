#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    // argument validation
    if (argc != 2) {
        fprintf(stderr, "usage: %s <file>\n", argv[0]);
        return 1;
    }

    printf("%s\n", argv[1]);

    // open the file
    int fd = open(argv[1], O_RDONLY);
    if (fd == -1) {
        perror(argv[1]);
        return 1;
    }

    printf("file descriptor for %s: %d\n", argv[1], fd);

    if(close(fd) == -1) {
        perror(argv[1]);
        return 1;
    }

    printf("file %s closed successfully!\n", argv[1]);
    return 0;
}
