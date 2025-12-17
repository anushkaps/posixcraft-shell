#ifndef SIGNALS_H
#define SIGNALS_H

#include <sys/types.h>

void signals_init(void);
void signals_set_fg_pgid(pid_t pgid, const char *cmdname);
pid_t signals_get_fg_pgid(void);
const char *signals_get_fg_cmd(void);

#endif
