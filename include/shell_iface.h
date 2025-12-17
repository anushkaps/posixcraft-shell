#pragma once
#include "shell.h"

void shell_exec_line(shell_state *st, const char *line_in);

extern shell_state global_state;
