#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include "cmd_hop.h"
#include "shell.h"

int cmd_hop(shell_state *st, char **args, int argc) {
    char cur[PATH_MAX];
    if (!getcwd(cur,sizeof(cur))) cur[0]='\0';

    if (argc == 0 || (argc==1 && strcmp(args[0],"~")==0)) {
        if (chdir(st->home)!=0) { printf("No such directory!\n"); return 0; }
        if (cur[0]) strcpy(st->prev,cur);
        return 0;
    }

    for (int i=0;i<argc;i++) {
        const char *a=args[i];
        char old[PATH_MAX]; if (!getcwd(old,sizeof(old))) old[0]='\0';
        int ok=1;
        if (strcmp(a,".")==0) ok=1;
        else if (strcmp(a,"..")==0) ok=(chdir("..")==0);
        else if (strcmp(a,"-")==0) {
            if (st->prev[0]) ok=(chdir(st->prev)==0); else ok=1;
        } else if (strcmp(a,"~")==0) ok=(chdir(st->home)==0);
        else ok=(chdir(a)==0);

        if (!ok) { printf("No such directory!\n"); return 0; }
        if (old[0]) strcpy(st->prev,old);
    }
    return 0;
}
