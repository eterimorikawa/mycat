#include "options.h"
#include <stdio.h>
#include <getopt.h>

static void print_help(void)
{
    printf("usage: mycat [option]... [file]...\n\n");
    printf("concatenate files and write their contents to stdout.\n");
    printf("with no file, or when file is -, read from stdin.\n\n");
    printf("options:\n");
    printf("  %-26s %s\n", "-n, --number", "number all output lines");
    printf("  %-26s %s\n", "-b, --number-nonblank", "number nonempty output lines");
    printf("  %-26s %s\n", "-s, --squeeze-blank", "suppress repeated empty lines");
    printf("  %-26s %s\n", "-E, --show-ends", "display $ at the end of each line");
    printf("  %-26s %s\n", "    --help", "display this help and exit");
    printf("  %-26s %s\n", "    --version", "display version information and exit");
}

static void print_version(void)
{
    printf("mycat 0.1.0\n");
}

enum parse_result parse_options(int argc, char *argv[], struct options *options)
{
    struct option long_options[] = {
        {"number", no_argument, NULL, 'n'},
        {"number-nonblank", no_argument, NULL, 'b'},
        {"squeeze-blank", no_argument, NULL, 's'},
        {"show-ends", no_argument, NULL, 'E'},
        {"help", no_argument, NULL, 'h'},
        {"version", no_argument, NULL, 'V'},
        {0, 0, 0, 0}
    };
    
    int option = 0;

    // handle options logic
    while ((option = getopt_long(argc, argv, "nbsE", long_options, NULL)) != -1) {
        switch (option) {
            case 'n':
                options->number_lines = 1;
                break;
            case 'b':
                options->number_nonblank = 1;
                break;
            case 's':
                options->squeeze_blank = 1;
                break;
            case 'E':
                options->show_ends = 1;
                break;
            case 'h':
                print_help();
                return PARSE_EXIT;
            case 'V':
                print_version();
                return PARSE_EXIT;
            case '?':
                return PARSE_ERROR;
        }
    }

    return PARSE_OK;
}
