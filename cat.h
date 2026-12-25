#ifndef CAT_H
#define CAT_H

#include "options.h"

struct state {
    int current_line;
    int at_line_start;
    int previous_blank;
};

int copy_data(int fd, const char *filename, const struct options *options, struct state *state);
int process_file(const char *filename, const struct options *options, struct state *state);

#endif
