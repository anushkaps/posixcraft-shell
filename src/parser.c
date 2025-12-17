#include <ctype.h>
#include <string.h>
#include "parser.h"

typedef struct {
    const char *s;
    size_t i;
} P;

static void ws(P *p) {
    while (p->s[p->i] && (p->s[p->i]==' ' || p->s[p->i]=='\t' || p->s[p->i]=='\n' || p->s[p->i]=='\r')) p->i++;
}

static bool name(P *p) {
    size_t j = p->i;
    while (p->s[j]) {
        unsigned char c = (unsigned char)p->s[j];
        if (c=='|'||c=='&'||c=='>'||c=='<'||c==';'||isspace(c)) break;
        j++;
    }
    if (j==p->i) return false;
    p->i = j;
    return true;
}

static bool input_redir(P *p) {
    size_t save = p->i;
    if (p->s[p->i] != '<') return false;
    p->i++;
    ws(p);
    if (!name(p)) { p->i = save; return false; }
    return true;
}

static bool output_redir(P *p) {
    size_t save = p->i;
    if (p->s[p->i] != '>') return false;
    p->i++;
    if (p->s[p->i] == '>') p->i++;
    ws(p);
    if (!name(p)) { p->i = save; return false; }
    return true;
}

static bool atomic(P *p) {
    ws(p);
    if (!name(p)) return false;
    for (;;) {
        size_t save = p->i;
        ws(p);
        if (input_redir(p)) continue;
        if (output_redir(p)) continue;
        if (name(p)) continue;
        p->i = save;
        break;
    }
    return true;
}

static bool cmd_group(P *p) {
    if (!atomic(p)) return false;
    for (;;) {
        size_t save = p->i;
        ws(p);
        if (p->s[p->i] != '|') { p->i = save; break; }
        p->i++;
        ws(p);
        if (!atomic(p)) return false;
    }
    return true;
}

bool parse_shell_cmd(const char *s) {
    P p = { s, 0 };
    if (!cmd_group(&p)) return false;
    for (;;) {
        size_t save = p.i;
        ws(&p);
        if (p.s[p.i] == ';' || p.s[p.i] == '&') {
            p.i++;
            ws(&p);
            if (!cmd_group(&p)) { p.i = save; break; }
            continue;
        }
        p.i = save;
        break;
    }
    ws(&p);
    if (p.s[p.i] == '&') {
        p.i++;
    }
    ws(&p);
    return p.s[p.i] == '\0';
}
