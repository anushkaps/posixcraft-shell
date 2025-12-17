#include <stdio.h>
#include <string.h>
#include <pwd.h>
#include <unistd.h>
#include "history.h"
#include <stdlib.h> 

static const char *history_path(void) {
    static char path[1024]; static int inited = 0;
    if (!inited) {
        const char *home_env = getenv("HOME");
        if (!home_env) {
            struct passwd *pw = getpwuid(geteuid());
            home_env = (pw && pw->pw_dir) ? pw->pw_dir : ".";
        }
        snprintf(path, sizeof(path), "%s/.cshell_history", home_env);
        inited = 1;
    }
    return path;
}

static int is_blank(const char *s) {
    for (; *s; s++) if (*s!=' ' && *s!='\t' && *s!='\n' && *s!='\r') return 0;
    return 1;
}

static int contains_atomic_log(const char *cmd) {
    char buf[4096]; strncpy(buf, cmd, sizeof(buf)-1); buf[sizeof(buf)-1]='\0';
    const char *delims = " \t|><;&";
    char *tok = strtok(buf, delims);
    while (tok) { if (strcmp(tok, "log")==0) return 1; tok = strtok(NULL, delims); }
    return 0;
}

void history_load(shell_state *st) {
    FILE *fp = fopen(history_path(), "r");
    if (!fp) return;
    char line[4096];
    while (fgets(line, sizeof(line), fp)) {
        size_t n = strlen(line);
        while (n>0 && (line[n-1]=='\n' || line[n-1]=='\r')) line[--n]='\0';
        if (st->log_count == LOG_SIZE) {
            for (int i=1;i<LOG_SIZE;i++) strcpy(st->log[i-1], st->log[i]);
            st->log_count--;
        }
        strcpy(st->log[st->log_count++], line);
    }
    fclose(fp);
}

void history_save(shell_state *st) {
    FILE *fp = fopen(history_path(), "w");
    if (!fp) return;
    for (int i=0;i<st->log_count;i++) { fputs(st->log[i], fp); fputc('\n', fp); }
    fclose(fp);
}

void history_add_if_needed(shell_state *st, const char *cmd) {
    if (is_blank(cmd)) return;
    if (contains_atomic_log(cmd)) return;
    if (st->log_count>0 && strcmp(st->log[st->log_count-1], cmd)==0) return;
    if (st->log_count == LOG_SIZE) {
        for (int i=1;i<LOG_SIZE;i++) strcpy(st->log[i-1], st->log[i]);
        st->log_count--;
    }
    strcpy(st->log[st->log_count++], cmd);
    history_save(st);
}
