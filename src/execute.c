#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <signal.h>
#include <termios.h>
#include "execute.h"
#include "signals.h"
#include "jobs.h"
#include "cmd_reveal.h"
#include "cmd_activities.h"

#ifndef MAX_INFILES
#  define MAX_INFILES   8
#endif

#ifndef MAX_OUTFILES
#  define MAX_OUTFILES  8
#endif

static void trim(char *s) {
    int n = (int)strlen(s);
    while (n>0 && (s[n-1]==' '||s[n-1]=='\t')) s[--n]='\0';
    while (*s==' '||*s=='\t') memmove(s,s+1,strlen(s));
}

static int split_argv(char *s, char **argv, int maxv) {
    int argc = 0;
    while (*s) {
        while (*s==' '||*s=='\t') s++;
        if (!*s) break;
        if (argc >= maxv-1) break;
        if (*s=='\'' || *s=='"') {
            char q = *s++;
            argv[argc++] = s;
            while (*s && *s != q) s++;
            if (*s) *s++ = '\0';
        } else {
            argv[argc++] = s;
            while (*s && *s!=' ' && *s!='\t') s++;
            if (*s) *s++ = '\0';
        }
    }
    argv[argc] = NULL;
    return argc;
}

static pid_t run_single(shell_state *st, char *cmd,
                        int in_fd, int out_fd,
                        int wait_fg, int bg_detach_stdin,
                        pid_t pg_lead) {
    char *infiles[MAX_INFILES];  int nin  = 0;
    char *outfiles[MAX_OUTFILES];int nout = 0;
    int append[MAX_OUTFILES];

    for (char *p = cmd; (p = strpbrk(p, "<>")); ) {
        if (*p == '<') {
            *p++ = 0;
            while (*p==' '||*p=='\t') p++;
            if (nin < MAX_INFILES) infiles[nin++] = strtok(p, " \t");
        } else if (*p == '>' && *(p+1) == '>') {
            *p = 0; p += 2;
            while (*p==' '||*p=='\t') p++;
            if (nout < MAX_OUTFILES) { outfiles[nout] = strtok(p, " \t"); append[nout++] = 1; }
        } else { /* single '>' */
            *p++ = 0;
            while (*p==' '||*p=='\t') p++;
            if (nout < MAX_OUTFILES) { outfiles[nout] = strtok(p, " \t"); append[nout++] = 0; }
        }
    }

    trim(cmd);
    if (cmd[0] == '\0') return -1;

    char *argv[64];
    int argc = split_argv(cmd, argv, 64);

    pid_t pid = fork();
    if (pid == 0) {
        if (pg_lead > 0) setpgid(0, pg_lead);
        else setpgid(0, 0);

        int cur_in = -1;
        for (int i = 0; i < nin; i++) {
            int fd = open(infiles[i], O_RDONLY);
            if (fd < 0) {
                printf("No such file or directory\n");
                _exit(1);
            }
            if (cur_in >= 0) close(cur_in);
            cur_in = fd;
        }
        if (cur_in >= 0) {
            dup2(cur_in, STDIN_FILENO);
            close(cur_in);
        } else if (in_fd != STDIN_FILENO) {
            dup2(in_fd, STDIN_FILENO);
        } else if (!wait_fg && bg_detach_stdin) {
            int devnull = open("/dev/null", O_RDONLY);
            if (devnull >= 0) { dup2(devnull, STDIN_FILENO); close(devnull); }
        }

        int cur_out = -1;
        for (int i = 0; i < nout; i++) {
            int flags = append[i] ? (O_WRONLY|O_CREAT|O_APPEND) : (O_WRONLY|O_CREAT|O_TRUNC);
            int fd = open(outfiles[i], flags, 0644);
            if (fd < 0) {
                printf("Unable to create file for writing\n");
                _exit(1);
            }
            if (i < nout - 1) {
                close(fd);
            } else {
                cur_out = fd;
            }
        }
        if (cur_out >= 0) {
            dup2(cur_out, STDOUT_FILENO);
            close(cur_out);
        } else if (out_fd != STDOUT_FILENO) {
            dup2(out_fd, STDOUT_FILENO);
        }
        if (strcmp(argv[0], "reveal") == 0)      { cmd_reveal(st, argv+1, argc-1); _exit(0); }
        if (strcmp(argv[0], "activities") == 0)  { cmd_activities(st);             _exit(0); }

        execvp(argv[0], argv);
        printf("Command not found!\n");
        _exit(1);
    }

    if (pg_lead > 0) setpgid(pid, pg_lead);
    else setpgid(pid, pid);

    if (wait_fg) {
        pid_t grp = (pg_lead > 0 ? pg_lead : pid);
        signals_set_fg_pgid(grp, argv[0]);
        tcsetpgrp(STDIN_FILENO, grp);

        int status;
        waitpid(pid, &status, WUNTRACED);

        tcsetpgrp(STDIN_FILENO, getpgrp());
        signals_set_fg_pgid(-1, NULL);
    }
    return pid;
}

int execute_command(shell_state *st, char *line, int wait_fg, pid_t *first_pid) {
    char *parts[16];
    int count=0;
    char *saveptr;
    char *tok=strtok_r(line,"|",&saveptr);
    while(tok && count<16) {
        parts[count++]=tok;
        tok=strtok_r(NULL,"|",&saveptr);
    }

    pid_t pg = -1;
    pid_t first = -1;

    if(count==1) {
        pid_t p = run_single(st, parts[0],STDIN_FILENO,STDOUT_FILENO,
                             wait_fg,!wait_fg, -1);
        if (first_pid) *first_pid = p;
    } else {
        int fds[2], in_fd=STDIN_FILENO;
        for(int i=0;i<count;i++) {
            if(i<count-1) pipe(fds);
            pid_t p = run_single(st, parts[i], in_fd,
                                 (i<count-1)?fds[1]:STDOUT_FILENO,
                                 wait_fg, !wait_fg,
                                 (pg==-1?-1:pg));
            if (p > 0 && pg==-1) pg = p;
            if (i==0) first = p;
            if(i<count-1) {
                close(fds[1]);
                if(in_fd!=STDIN_FILENO) close(in_fd);
                in_fd=fds[0];
            }
        }
        if (wait_fg) { tcsetpgrp(STDIN_FILENO, getpgrp()); signals_set_fg_pgid(-1,NULL); }
        if (first_pid) *first_pid = first;
    }
    return 0;
}
