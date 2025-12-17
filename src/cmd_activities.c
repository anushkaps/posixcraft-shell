#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmd_activities.h"

typedef struct { int idx; const char *name; } row;

static int cmp(const void *a, const void *b) {
    const row *ra = a, *rb = b;
    return strcmp(ra->name, rb->name);
}

int cmd_activities(shell_state *st) {
    row rows[MAX_JOBS];
    int k = 0;
    for (int i = 0; i < MAX_JOBS; i++) {
        if (!st->jobs[i].active) continue;
        rows[k].idx = i;
        rows[k].name = st->jobs[i].cmd;
        k++;
    }
    qsort(rows, k, sizeof(row), cmp);
    for (int i = 0; i < k; i++) {
        int idx = rows[i].idx;
        const char *state = st->jobs[idx].state == JOB_STOPPED ? "Stopped" : "Running";
        printf("[%d] : %s - %s\n", (int)st->jobs[idx].pid, st->jobs[idx].cmd, state);
    }
    return 0;
}
