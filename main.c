#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <getopt.h>

#define BUFFER_SIZE (16 * 1024)

static int write_all(const char *buffer, size_t count);

struct options {
    int number_lines;
    int number_nonblank;
    int squeeze_blank;
    int show_ends;
};

struct state {
    int current_line;
    int at_line_start;
    int previous_blank;
};

static int copy_data(int fd, const char *filename, const struct options *options, struct state *state);
static int process_file(const char *filename, const struct options *options, struct state *state);

static void print_help(void);
static void print_version(void);

int main(int argc, char *argv[])
{
    int error_occurred = 0;

    int option = 0;

    struct option long_options[] = {
        {"number", no_argument, NULL, 'n'},
        {"number-nonblank", no_argument, NULL, 'b'},
        {"squeeze-blank", no_argument, NULL, 's'},
        {"show-ends", no_argument, NULL, 'E'},
        {"help", no_argument, NULL, 'h'},
        {"version", no_argument, NULL, 'V'},
        {0, 0, 0, 0}
    };

    struct options options = {0, 0, 0, 0};
    struct state state = {1, 1, 0};

    // handle options logic
    while ((option = getopt_long(argc, argv, "nbsE", long_options, NULL)) != -1) {
        switch (option) {
            case 'n':
                options.number_lines = 1;
                break;
            case 'b':
                options.number_nonblank = 1;
                break;
            case 's':
                options.squeeze_blank = 1;
                break;
            case 'E':
                options.show_ends = 1;
                break;
            case 'h':
                print_help();
                return 0;
            case 'V':
                print_version();
                return 0;
            case '?':
                error_occurred = 1;
                return error_occurred;
        }
    }

    // handle standard input
    if (argc == optind) {
        return copy_data(STDIN_FILENO, "stdin", &options, &state);
    }

    // process every file
    for (int i = optind; i < argc; i++) {
        if (process_file(argv[i], &options, &state)) {
            error_occurred = 1;
        }
    }

    return error_occurred;
}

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

static int copy_data(int fd, const char *filename, const struct options *options, struct state *state)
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

                // write $ at the end of line
                if (options->show_ends && buffer[i] == '\n') {
                    if (write_all("$", 1)) {
                        return 1;
                    }
                }

                // write line contents to stdout
                if (write_all(buffer + i, 1)) {
                    return 1;
                }

                // update at_line_start_state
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

static int process_file(const char *filename, const struct options *options, struct state *state)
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

static void print_help(void) {
    printf("usage: mycat [option]... [file]...\n\n");
    printf("concantenate files and write their contents to stdout.\n");
    printf("with no file, or when file is -, read from stdin.\n\n");
    printf("options:\n");
    printf("  %-26s %s\n", "-n, --number", "number all output lines");
    printf("  %-26s %s\n", "-b, --number-nonblank", "number nonempty output lines");
    printf("  %-26s %s\n", "-s, --squeeze-blank", "suppress repeated empty lines");
    printf("  %-26s %s\n", "-E, --show-ends", "display $ at the end of each line");
    printf("  %-26s %s\n", "    --help", "display this help and exit");
    printf("  %-26s %s\n", "    --version", "display version information and exit");
}

static void print_version(void) {
    printf("mycat 0.1.0\n");
}
