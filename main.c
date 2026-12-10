#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

int copy_data(int fd, const char *filename);
int process_file(const char *filename);

int main(int argc, char *argv[])
{
    // handle standard input
    if (argc == 1) {
        return copy_data(STDIN_FILENO, "stdin");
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
    char buffer[5];
    ssize_t bytes_read;

    while (1) {
        // read the file
        bytes_read = read(fd, buffer, sizeof(buffer));

        if (bytes_read == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror(filename);
            return 1;
        }

        if (bytes_read == 0) {
            break;
        }

        // write file contents to stdout
        ssize_t total_written = 0;

        // handle partial writes
        while (total_written < bytes_read) {
            ssize_t bytes_written = write(STDOUT_FILENO, buffer + total_written, bytes_read - total_written);

            if (bytes_written == -1) {
                if (errno == EINTR) {
                    continue;
                }
                perror(filename);
                return 1;
            }

            if (bytes_written == 0) {
                fprintf(stderr, "write: no bytes written\n");
                return 1;
            }

            total_written += bytes_written;
        }
    }

    return 0;
}

int process_file(const char *filename)
{
    // support for standard input
    if (strcmp(filename, "-") == 0) {
        return copy_data(STDIN_FILENO, "stdin");
    }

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
