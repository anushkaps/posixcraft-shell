#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "cmd_log.h"
#include "shell_iface.h"   

void shell_exec_line(shell_state *st, const char *line);

int cmd_log(shell_state *st, char **args, int argc) {
    if (argc == 0) {
        for (int i = 0; i < st->log_count; i++) {
            printf("%s\n", st->log[i]);
        }
        return 0;
    }

    if (argc == 1 && strcmp(args[0], "purge") == 0) {
        st->log_count = 0;
        return 0;
    }

    if (argc == 2 && strcmp(args[0], "execute") == 0) {
        int idx = atoi(args[1]);      
        if (idx <= 0 || st->log_count == 0) return 0;

        int pos = st->log_count - idx; 
        if (pos < 0 || pos >= st->log_count) return 0;

        shell_exec_line(st, st->log[pos]);
        return 0;
    }
    
    printf("log: Invalid Syntax!\n");
    return 0;
}
