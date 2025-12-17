#include <stdio.h>
#include <string.h>
#include "shell_iface.h"
#include "parser.h"
#include "runner.h"

void shell_exec_line(shell_state *st, const char *line_in) {
    char norm[2048];
    norm_and_and(line_in, norm, sizeof(norm));
    if (!parse_shell_cmd(norm)) { printf("Invalid Syntax!\n"); return; }
    char buf[2048]; strncpy(buf, norm, sizeof(buf)-1); buf[sizeof(buf)-1]='\0';
    run_sequence(st, buf);
}