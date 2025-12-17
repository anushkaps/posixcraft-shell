#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "cmd_reveal.h"
#include "shell.h"

static int ascii_ranked(const void *pa, const void *pb) {
    const char *a = *(const char * const *)pa;
    const char *b = *(const char * const *)pb;
    return strcmp(a, b);
}

int cmd_reveal(shell_state *st, char **args, int argc) {
    int show_all = 0, line_mode = 0;
    char target[PATH_MAX];
    int have_path = 0;

    for (int i = 0; i < argc; i++) {
        if (args[i][0] == '-' && args[i][1] != '\0') {
            for (int j = 1; args[i][j]; j++) {
                if (args[i][j] == 'a') show_all = 1;
                else if (args[i][j] == 'l') line_mode = 1;
            }
        } else {
            if (have_path) { printf("reveal: Invalid Syntax!\n"); return 0; }
            if (strcmp(args[i], "~") == 0) {
                strncpy(target, st->home, PATH_MAX-1); target[PATH_MAX-1] = '\0';
            } else if (strcmp(args[i], "-") == 0) {
                if (st->prev[0] == '\0') { printf("No such directory!\n"); return 0; }
                strncpy(target, st->prev, PATH_MAX-1); target[PATH_MAX-1] = '\0';
            } else {
                strncpy(target, args[i], PATH_MAX-1); target[PATH_MAX-1] = '\0';
            }
            have_path = 1;
        }
    }
    if (!have_path) strcpy(target, ".");

    DIR *d = opendir(target);
    if (!d) { printf("No such directory!\n"); return 0; }

    char *list[4096];
    int count = 0;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (!show_all && de->d_name[0] == '.') continue;
        list[count++] = strdup(de->d_name);
        if (count >= (int)(sizeof(list)/sizeof(list[0]))) break;
    }
    closedir(d);

    qsort(list, count, sizeof(char *), ascii_ranked);

    for (int i = 0; i < count; i++) {
        if (line_mode) printf("%s\n", list[i]);
        else {
            printf("%s", list[i]);
            if (i != count - 1) printf(" ");
        }
        free(list[i]);
    }
    if (!line_mode && count > 0) printf("\n");
    fflush(stdout);
    return 0;
}
