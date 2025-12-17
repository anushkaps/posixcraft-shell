#ifndef EXECUTE_H
#define EXECUTE_H
#include "shell.h"

int execute_command(shell_state *st, char *line, int wait_fg, pid_t *first_pid);

#endif
