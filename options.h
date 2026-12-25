#ifndef OPTIONS_H
#define OPTIONS_H

struct options {
    int number_lines;
    int number_nonblank;
    int squeeze_blank;
    int show_ends;
};

enum parse_result {
    PARSE_ERROR = -1,
    PARSE_EXIT = 0,
    PARSE_OK = 1
};

enum parse_result parse_options(int argc, char *argv[], struct options *options);

#endif
