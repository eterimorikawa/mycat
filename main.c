#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

int copy_data(int fd, const char *filename);
int process_file(const char *filename);

int main(int argc, char *argv[])
{
    // argument validation
    if (argc == 1) {
        fprintf(stderr, "usage: %s <file>...\n", argv[0]);
        return 1;
    }

    int error_occurred = 0;
    for (int i = 1; i < argc; i++) {
        if (process_file(argv[i])) {
            error_occurred = 1;
        }
    }

    return error_occurred;
}

int copy_data(int fd, const char *filename)
{
    // read the file
    char buffer[5];
    ssize_t bytes_read;

    while ((bytes_read = read(fd, buffer, sizeof(buffer))) > 0) {
        // write file contents to stdout
        ssize_t bytes_written = write(STDOUT_FILENO, buffer, bytes_read);

        if (bytes_written == -1) {
            perror(filename);
            return 1;
        }
    }

    if (bytes_read == -1) {
        perror(filename);
        return 1;
    }

    return 0;
}

int process_file(const char *filename)
{
    // open the file
    int fd = open(filename, O_RDONLY);

    if (fd == -1) {
        perror(filename);
        return 1;
    }

    // copy file contents to stdout
    if (copy_data(fd, filename)) {
        close(fd);
        return 1;
    }

    // close the file
    if (close(fd) == -1) {
        perror(filename);
        return 1;
    }

    return 0;
}
