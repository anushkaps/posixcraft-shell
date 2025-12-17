#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include "cmd_ping.h"

int cmd_ping(shell_state *st, char **args, int argc) {
    if (argc < 2) return 0;
    pid_t pid = (pid_t)atoi(args[0]);
    int sig = atoi(args[1]) % 32;
    if (sig < 0) sig = -sig;
    if (kill(pid, 0) < 0) {
        printf("No such process found\n");
        return 0;
    }
    if (kill(pid, sig) == 0) {
        printf("Sent signal %d to process with pid %d\n", atoi(args[1]), (int)pid);
    } else {
        printf("No such process found\n");
    }
    return 0;
}
