#include <signal.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include "signals.h"
#include "jobs.h"
#include "shell.h"

static volatile sig_atomic_t fg_pgid = -1;
static char fg_name[256];
extern shell_state global_state;

static void on_sigint(int sig) {
    pid_t g = fg_pgid;
    if (g > 0) kill(-g, SIGINT);
}

static void on_sigtstp(int sig) {
    pid_t g = fg_pgid;
    if (g > 0) {
        kill(-g, SIGTSTP);
        int id = jobs_add(&global_state, g, fg_name);
        if (id > 0) {
            for (int j = 0; j < MAX_JOBS; j++) if (global_state.jobs[j].active && global_state.jobs[j].id == id) {
                global_state.jobs[j].pgid  = g;
                global_state.jobs[j].state = JOB_STOPPED;
                break;
            }
            printf("[%d] Stopped %s\n", id, fg_name);
            fflush(stdout);
        }
    }
}

void signals_init(void) {
    struct sigaction sa1, sa2;
    memset(&sa1, 0, sizeof(sa1));
    memset(&sa2, 0, sizeof(sa2));
    sa1.sa_handler = on_sigint;
    sa2.sa_handler = on_sigtstp;
    sigemptyset(&sa1.sa_mask);
    sigemptyset(&sa2.sa_mask);
    sa1.sa_flags = SA_RESTART;
    sa2.sa_flags = SA_RESTART;
    sigaction(SIGINT,  &sa1, NULL);
    sigaction(SIGTSTP, &sa2, NULL);
    signal(SIGQUIT, SIG_IGN);
}

void signals_set_fg_pgid(pid_t pgid, const char *cmd) {
    fg_pgid = pgid;
    if (cmd) { strncpy(fg_name, cmd, sizeof(fg_name)-1); fg_name[sizeof(fg_name)-1] = '\0'; }
    else fg_name[0] = '\0';
}

pid_t signals_get_fg_pgid(void) { return fg_pgid; }
const char *signals_get_fg_cmd(void) { return fg_name; }
