#ifndef JOBS_H
#define JOBS_H

#include <sys/types.h>
#include "shell.h"

void jobs_init(shell_state *st);
int jobs_add(shell_state *st, pid_t pid, const char *cmd);
void jobs_check(shell_state *st);

#endif
