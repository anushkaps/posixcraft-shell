#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "shell.h"
#include "prompt.h"
#include "parser.h"   
#include "jobs.h"
#include "signals.h"
#include "history.h"
#include "runner.h"

shell_state global_state;

static void kill_all(shell_state *st) {
    pid_t g = signals_get_fg_pgid();
    if (g > 0) kill(-g, SIGKILL);
    for (int i = 0; i < MAX_JOBS; i++) {
        if (st->jobs[i].active) {
            kill(-st->jobs[i].pgid, SIGKILL);
        }
    }
}

int main(void) {
    init_prompt(&global_state);
    global_state.prev[0]   = '\0';
    global_state.log_count = 0;
    jobs_init(&global_state);
    signals_init();

    signal(SIGTTOU, SIG_IGN);
    signal(SIGTTIN, SIG_IGN);

    history_load(&global_state);

    char  *line = NULL;
    size_t cap  = 0;

    pid_t shell_pgid = getpid();
    setpgid(shell_pgid, shell_pgid);
    tcsetpgrp(STDIN_FILENO, shell_pgid);

    for (;;) {
        jobs_check(&global_state);
        show_prompt(&global_state);

        ssize_t n = getline(&line, &cap, stdin);
        if (n < 0) {
            printf("logout\n");
            kill_all(&global_state);
            break;
        }

        while (n > 0 && (line[n-1] == '\n' || line[n-1] == '\r')) line[--n] = '\0';

        jobs_check(&global_state);
        if (line[0] == '\0') continue;               

        history_add_if_needed(&global_state, line);  

        char norm[2048];
        norm_and_and(line, norm, sizeof(norm));      

        if (!parse_shell_cmd(norm)) {               
            printf("Invalid Syntax!\n");
            continue;
        }
        run_sequence(&global_state, norm);             
        jobs_check(&global_state);
    }

    free(line);
    return 0;
}
