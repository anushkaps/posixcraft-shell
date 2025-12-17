#include <unistd.h>
#include <pwd.h>
#include <string.h>
#include <stdio.h>
#include <limits.h>
#include "prompt.h"

static void path_for_prompt(const shell_state *st, char out[PATH_MAX]) {
    char cwd[PATH_MAX];
    if (!getcwd(cwd, sizeof(cwd))) {
        strcpy(out, "?");
        return;
    }
    size_t hlen = strlen(st->home);
    if (hlen > 0 && strncmp(cwd, st->home, hlen) == 0 &&
        (cwd[hlen] == '/' || cwd[hlen] == '\0')) {
        if (cwd[hlen] == '\0') strcpy(out, "~");
        else { out[0] = '~'; strcpy(out + 1, cwd + hlen); }
    } else {
        strcpy(out, cwd);
    }
}

void init_prompt(shell_state *st) {
    char tmp[PATH_MAX];
    if (getcwd(tmp, sizeof(tmp))) strcpy(st->home, tmp);
    else st->home[0] = '\0';
}

void show_prompt(const shell_state *st) {
    char host[256];
    if (gethostname(host, sizeof(host)) != 0) strcpy(host, "?");
    const char *user = NULL;
    struct passwd *pw = getpwuid(geteuid());
    if (pw && pw->pw_name) user = pw->pw_name;
    if (!user) user = "user";
    char path[PATH_MAX];
    path_for_prompt(st, path);
    printf("<%s@%s:%s> ", user, host, path);
    fflush(stdout);
}
