#include "cat.h"
#include "options.h"
#include <unistd.h>
#include <getopt.h>

int main(int argc, char *argv[])
{
    int error_occurred = 0;

    // handle options logic
    struct options options = {0, 0, 0, 0};
    struct state state = {1, 1, 0};

    enum parse_result result = parse_options(argc, argv, &options);
    if (result == PARSE_ERROR) {
        return 1;
    } else if (result == PARSE_EXIT) {
        return 0;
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
