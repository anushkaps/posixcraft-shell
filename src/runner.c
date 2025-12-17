#include <string.h>
#include <stdio.h>
#include "runner.h"
#include "parser.h"
#include "cmd_hop.h"
#include "cmd_reveal.h"
#include "cmd_log.h"
#include "cmd_activities.h"
#include "cmd_ping.h"
#include "cmd_fg_bg.h"
#include "execute.h"
#include "jobs.h"

static int split_words(char *line, char **args) {
    int n = 0; char *tok = strtok(line, " \t");
    while (tok && n < 64) { args[n++] = tok; tok = strtok(NULL, " \t"); }
    return n;
}

void norm_and_and(const char *in, char *out, size_t cap) {
    size_t oi = 0;
    for (size_t i = 0; in[i] && oi + 1 < cap; i++) {
        if (in[i]=='&' && in[i+1]=='&') { out[oi++] = ';'; i++; }
        else { out[oi++] = in[i]; }
    }
    out[oi] = '\0';
}

void run_sequence(shell_state *st, char *line) {
    char buf[2048]; strcpy(buf, line);
    int n = (int)strlen(buf);
    char *parts[128]; int bg[128]; int cnt=0;

    int start = 0;
    for (int i=0;i<n;i++) {
        if (buf[i] == ';') { buf[i]='\0'; parts[cnt]=buf+start; bg[cnt]=0; cnt++; start=i+1; }
        else if (buf[i]=='&') {
            if (i+1<n && buf[i+1]=='&') { buf[i]='\0'; parts[cnt]=buf+start; bg[cnt]=0; cnt++; i++; start=i+1; }
            else { buf[i]='\0'; parts[cnt]=buf+start; bg[cnt]=1; cnt++; start=i+1; }
        }
    }
    if (start <= n) { parts[cnt]=buf+start; bg[cnt]=0; cnt++; }

    for (int i=0;i<cnt;i++) {
        char tmp[1024]; strncpy(tmp, parts[i], sizeof(tmp)-1); tmp[sizeof(tmp)-1]='\0';
        char *s = tmp; while (*s==' '||*s=='\t') s++; if (*s=='\0') continue;

        char namebuf[1024]; strncpy(namebuf, s, sizeof(namebuf)-1); namebuf[sizeof(namebuf)-1]='\0';
        char *first = strtok(namebuf, " \t|><;&"); if (!first) continue;

        int needs_engine = (strchr(s,'|') || strchr(s,'<') || strchr(s,'>')) ? 1 : 0;

        if (!needs_engine &&
            (!strcmp(first,"hop") || !strcmp(first,"reveal") || !strcmp(first,"log") ||
             !strcmp(first,"activities") || !strcmp(first,"ping") ||
             !strcmp(first,"fg") || !strcmp(first,"bg"))) {
            char t2[1024]; strncpy(t2, s, sizeof(t2)-1); t2[sizeof(t2)-1]='\0';
            char *args[64]; int argc = split_words(t2, args); if (argc==0) continue;
            if (!strcmp(args[0],"hop")) cmd_hop(st, args+1, argc-1);
            else if (!strcmp(args[0],"reveal")) cmd_reveal(st, args+1, argc-1);
            else if (!strcmp(args[0],"log")) cmd_log(st, args+1, argc-1);
            else if (!strcmp(args[0],"activities")) cmd_activities(st);
            else if (!strcmp(args[0],"ping")) cmd_ping(st, args+1, argc-1);
            else if (!strcmp(args[0],"fg")) cmd_fg(st, args+1, argc-1);
            else if (!strcmp(args[0],"bg")) cmd_bg(st, args+1, argc-1);
            continue;
        }

        pid_t pid=-1; char execbuf[1024]; strncpy(execbuf, s, sizeof(execbuf)-1); execbuf[sizeof(execbuf)-1]='\0';
        int wait_fg = bg[i]?0:1;
        execute_command(st, execbuf, wait_fg, &pid);
        if (bg[i]) {
            int id = jobs_add(st, pid, first);
            if (id >= 0) {
                for (int j=0;j<MAX_JOBS;j++) if (st->jobs[j].active && st->jobs[j].id==id) {
                    st->jobs[j].pgid = pid; st->jobs[j].state = JOB_RUNNING; break;
                }
                fprintf(stderr, "[%d] %d\n", id, (int)pid);
            }
        }
    }
}
