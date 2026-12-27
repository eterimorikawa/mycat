#include "cat.h"
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

#define BUFFER_SIZE (16 * 1024)

static int write_all(const char *buffer, size_t count)
{
     // write file contents to stdout
    size_t total_written = 0;

    // handle partial writes
    while (total_written < count) {
        ssize_t bytes_written = write(STDOUT_FILENO, buffer + total_written, count - total_written);

        if (bytes_written == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("stdout");
            return 1;
        }

        if (bytes_written == 0) {
            fprintf(stderr, "write: no bytes written\n");
            return 1;
        }

        total_written += bytes_written;
    }

    return 0;
}

int copy_data(int fd, const char *filename, const struct options *options, struct state *state)
{
    char buffer[BUFFER_SIZE];

    while (1) {
        // read the file
        ssize_t bytes_read = read(fd, buffer, sizeof(buffer));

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

        // write file contents to stdout depending on the option
        if (options->number_lines || options->number_nonblank || options->squeeze_blank || options->show_ends) {
            for (ssize_t i = 0; i < bytes_read; i++) {
                // skip byte if previous line was blank
                if (options->squeeze_blank && state->at_line_start && buffer[i] == '\n' && state->previous_blank) {
                    continue;
                }

                // update previous_blank state
                if (state->at_line_start && buffer[i] == '\n') {
                    state->previous_blank = 1;
                } else {
                    state->previous_blank = 0;
                }

                // only if -n or -b is active
                if ((options->number_lines || options->number_nonblank) && state->at_line_start && !(options->number_nonblank && buffer[i] == '\n')) {
                    // format line number (%6d\t) and save it to the line buffer
                    char line_number[32];
                    int length = snprintf(line_number, sizeof(line_number), "%6d\t", state->current_line);

                    if (length < 0 || (size_t)length >= sizeof(line_number)) {
                        fprintf(stderr, "failed to format line number\n");
                        return 1;
                    }

                    // write line number to stdout
                    if (write_all(line_number, length)) {
                        return 1;
                    }

                    // update line counter
                    state->current_line++;
                }

                // write $ at the end of line if -E is active
                if (options->show_ends && buffer[i] == '\n') {
                    if (write_all("$", 1)) {
                        return 1;
                    }
                }

                // write line contents to stdout
                if (write_all(buffer + i, 1)) {
                    return 1;
                }

                // update at_line_start state
                if (buffer[i] == '\n') {
                    state->at_line_start = 1;
                } else {
                    state->at_line_start = 0;
                }
            }
        } else {
            if (write_all(buffer, bytes_read)) {
                return 1;
            }
        }
    }

    return 0;
}

int process_file(const char *filename, const struct options *options, struct state *state)
{
    // support for standard input
    if (strcmp(filename, "-") == 0) {
        return copy_data(STDIN_FILENO, "stdin", options, state);
    }

    // open the file
    int fd;

    do {
        fd = open(filename, O_RDONLY);
    } while (fd == -1 && errno == EINTR);

    if (fd == -1) {
        perror(filename);
        return 1;
    }

    // copy file contents to stdout
    int status = copy_data(fd, filename, options, state);

    // close the file
    int file_closed = close(fd);

    if (file_closed == -1) {
        status = 1;
        perror(filename);
    }

    return status;
}
