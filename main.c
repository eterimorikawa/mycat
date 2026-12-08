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

    // open the file
    int fd = open(argv[1], O_RDONLY);

    if (fd == -1) {
        perror(argv[1]);
        return 1;
    }

    // read the file
    char buffer[5];
    ssize_t bytes_read;

    while ((bytes_read = read(fd, buffer, sizeof(buffer))) > 0) {
        // write file contents to stdout
        ssize_t bytes_written = write(STDOUT_FILENO, buffer, bytes_read);

        if (bytes_written == -1) {
            perror(argv[1]);
            close(fd);
            return 1;
        }
    }

    if (bytes_read == -1) {
        perror(argv[1]);
        close(fd);
        return 1;
    }

    // close the file
    if (close(fd) == -1) {
        perror(argv[1]);
        return 1;
    }

    return 0;
}
