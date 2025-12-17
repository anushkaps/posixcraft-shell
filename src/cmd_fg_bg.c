#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/wait.h>
#include "cmd_fg_bg.h"
#include "signals.h"

static bg_job *last_job(shell_state *st) {
    int best = -1, bestid = -1;
    for (int i = 0; i < MAX_JOBS; i++) {
        if (!st->jobs[i].active) continue;
        if (st->jobs[i].id > bestid) { bestid = st->jobs[i].id; best = i; }
    }
    return best == -1 ? NULL : &st->jobs[best];
}

static bg_job *by_id(shell_state *st, int id) {
    for (int i = 0; i < MAX_JOBS; i++) if (st->jobs[i].active && st->jobs[i].id == id) return &st->jobs[i];
    return NULL;
}

int cmd_fg(shell_state *st, char **args, int argc) {
    bg_job *j = NULL;
    if (argc == 0) j = last_job(st);
    else j = by_id(st, atoi(args[0]));
    if (!j) { printf("No such job\n"); return 0; }
    signals_set_fg_pgid(j->pgid, j->cmd);
    kill(-j->pgid, SIGCONT);
    printf("%s\n", j->cmd);
    int status;
    if (waitpid(j->pid, &status, WUNTRACED) > 0) {
        if (WIFSTOPPED(status)) {
            j->state = JOB_STOPPED;
        } else {
            j->active = 0;
        }
    }
    signals_set_fg_pgid(-1, NULL);
    return 0;
}

int cmd_bg(shell_state *st, char **args, int argc) {
    bg_job *j = NULL;
    if (argc == 0) j = last_job(st);
    else j = by_id(st, atoi(args[0]));
    if (!j) { printf("No such job\n"); return 0; }
    if (j->state == JOB_RUNNING) { printf("Job already running\n"); return 0; }
    j->state = JOB_RUNNING;
    kill(-j->pgid, SIGCONT);
    printf("[%d] %s &\n", j->id, j->cmd);
    return 0;
}
