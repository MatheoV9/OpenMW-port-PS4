// Resuelve los #if/#ifdef de un shader de verdad, antes del preprocesador de gl4es, que toma como activos los
// #define que estan dentro de un "#if 0". De paso el compilador de la consola recibe mucho menos texto.
// Autor: MXV9
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "resolver.h"

typedef struct { char *name, *value; int func; } Macro;
typedef struct { Macro *m; int n, cap; } Table;
typedef struct { char *s; size_t n, cap; } Buf;

static void put(Buf *b, const char *s, size_t n) {
    if (b->n + n + 1 > b->cap) { b->cap = (b->n + n + 1) * 2; b->s = realloc(b->s, b->cap); }
    memcpy(b->s + b->n, s, n); b->n += n; b->s[b->n] = 0;
}
static char *dup(const char *s, size_t n) { char *r = malloc(n + 1); memcpy(r, s, n); r[n] = 0; return r; }
static int find(Table *t, const char *s, size_t n) {
    for (int i = t->n; i-- > 0;) if (strlen(t->m[i].name) == n && !memcmp(t->m[i].name, s, n)) return i;
    return -1;
}
static void undef(Table *t, const char *s, size_t n) {
    int i = find(t, s, n); if (i < 0) return;
    free(t->m[i].name); free(t->m[i].value); t->m[i] = t->m[--t->n];
}
static void define(Table *t, const char *s, size_t n, const char *v, size_t vn, int func) {
    undef(t, s, n);
    if (t->n == t->cap) { t->cap = t->cap ? t->cap * 2 : 32; t->m = realloc(t->m, t->cap * sizeof(Macro)); }
    Macro *m = &t->m[t->n++]; m->name = dup(s, n); m->value = dup(v, vn); m->func = func;
}
static int idc(int c) { return isalnum(c) || c == '_'; }

typedef struct { const char *p; Table *t; int depth; } Eval;
static long expr(Eval *e, int level);
static void sp(Eval *e) { while (isspace((unsigned char)*e->p)) e->p++; }
static long atom(Eval *e) {
    sp(e);
    if (*e->p == '!') { e->p++; return !atom(e); }
    if (*e->p == '-') { e->p++; return -atom(e); }
    if (*e->p == '+') { e->p++; return atom(e); }
    if (*e->p == '~') { e->p++; return ~atom(e); }
    if (*e->p == '(') { e->p++; long v = expr(e, 0); sp(e); if (*e->p == ')') e->p++; return v; }
    if (isdigit((unsigned char)*e->p)) {
        char *end; long v = strtol(e->p, &end, 0); e->p = end;
        while (idc((unsigned char)*e->p) || *e->p == '.') e->p++; // 1.0, 3u
        return v;
    }
    if (idc((unsigned char)*e->p)) {
        const char *s = e->p; while (idc((unsigned char)*e->p)) e->p++;
        size_t n = e->p - s;
        if (n == 7 && !memcmp(s, "defined", 7)) {
            sp(e); int par = *e->p == '('; if (par) { e->p++; sp(e); }
            s = e->p; while (idc((unsigned char)*e->p)) e->p++;
            n = e->p - s; if (par) { sp(e); if (*e->p == ')') e->p++; }
            return find(e->t, s, n) >= 0;
        }
        int i = find(e->t, s, n);
        if (i < 0 || e->t->m[i].func || e->depth > 30) return 0;
        Eval in = { e->t->m[i].value, e->t, e->depth + 1 };
        return expr(&in, 0);
    }
    if (*e->p) e->p++;
    return 0;
}
static const struct { const char *op; int level; } OPS[] = { {"||",0},{"&&",1},{"==",5},{"!=",5},{"<<",7},{">>",7},{"<=",6},{">=",6},
    {"|",2},{"^",3},{"&",4},{"<",6},{">",6},{"+",8},{"-",8},{"*",9},{"/",9},{"%",9} };
static long expr(Eval *e, int level) {
    if (level > 9) return atom(e);
    long a = expr(e, level + 1);
    for (;;) {
        sp(e); int k = -1;
        for (int i = 0; i < 18; ++i) if (!strncmp(e->p, OPS[i].op, strlen(OPS[i].op))) { k = i; break; }
        if (k < 0 || OPS[k].level != level) return a;
        e->p += strlen(OPS[k].op);
        long b = expr(e, level + 1);
        switch (k) {
            case 0: a = a || b; break; case 1: a = a && b; break; case 2: a = a == b; break; case 3: a = a != b; break;
            case 4: a <<= b; break; case 5: a >>= b; break; case 6: a = a <= b; break; case 7: a = a >= b; break;
            case 8: a |= b; break; case 9: a ^= b; break; case 10: a &= b; break; case 11: a = a < b; break; case 12: a = a > b; break;
            case 13: a += b; break; case 14: a -= b; break; case 15: a *= b; break; case 16: a = b ? a / b : 0; break; case 17: a = b ? a % b : 0; break;
        }
    }
}

char *gl4es_resolver(const char *in) {
    // sin comentarios y con las lineas partidas unidas
    size_t len = strlen(in); char *src = malloc(len + 1), *o = src;
    for (const char *p = in; *p;) {
        if (p[0] == '\\' && (p[1] == '\n' || (p[1] == '\r' && p[2] == '\n'))) { p += p[1] == '\n' ? 2 : 3; continue; }
        if (p[0] == '\r') { p++; if (*p != '\n') *o++ = '\n'; continue; }
        if (p[0] == '/' && p[1] == '/') { while (*p && *p != '\n') p++; continue; }
        if (p[0] == '/' && p[1] == '*') { p += 2; *o++ = ' '; while (*p && !(p[0] == '*' && p[1] == '/')) { if (*p == '\n') *o++ = '\n'; p++; } if (*p) p += 2; continue; }
        *o++ = *p++;
    }
    *o = 0;
    Table t = { 0 }; Buf out = { 0 };
    define(&t, "GL4ES", 5, "1", 1, 0); define(&t, "__VERSION__", 11, "120", 3, 0);
    // estado de cada nivel: 0 = todavia ninguna rama, 1 = rama activa, 2 = ya hubo una, 3 = todo el bloque muerto
    unsigned char stack[128]; int top = 0, bad = 0;
#define LIVE() (top == 0 || stack[top - 1] == 1)
    for (char *line = src; *line;) {
        char *end = strchr(line, '\n'); size_t n = end ? (size_t)(end - line) : strlen(line);
        char *next = line + n + (end ? 1 : 0), *p = line; char *stop = line + n; char keep = *stop; *stop = 0;
        while (*p == ' ' || *p == '\t') p++;
        int emit = LIVE();
        if (*p == '#') {
            p++; while (*p == ' ' || *p == '\t') p++;
            const char *d = p; while (isalpha((unsigned char)*p)) p++;
            size_t dn = p - d; while (*p == ' ' || *p == '\t') p++;
#define IS(x) (dn == sizeof(x) - 1 && !memcmp(d, x, dn))
            if (IS("if") || IS("ifdef") || IS("ifndef")) {
                int v = 3;
                if (LIVE()) {
                    if (IS("if")) { Eval e = { p, &t, 0 }; v = expr(&e, 0) != 0; }
                    else { const char *s = p; while (idc((unsigned char)*p)) p++; v = find(&t, s, p - s) >= 0; if (IS("ifndef")) v = !v; }
                }
                if (top == 128) { bad = 1; break; }
                stack[top++] = v; emit = 0;
            } else if (IS("elif")) {
                if (!top) { bad = 1; break; }
                if (stack[top - 1] == 1) stack[top - 1] = 2;
                else if (stack[top - 1] == 0) { Eval e = { p, &t, 0 }; stack[top - 1] = 1; if (!expr(&e, 0)) stack[top - 1] = 0; }
                emit = 0;
            } else if (IS("else")) {
                if (!top) { bad = 1; break; }
                stack[top - 1] = stack[top - 1] == 0 ? 1 : stack[top - 1] == 1 ? 2 : stack[top - 1]; emit = 0;
            } else if (IS("endif")) { if (!top) { bad = 1; break; } top--; emit = 0; }
            else if (emit && IS("define")) {
                const char *s = p; while (idc((unsigned char)*p)) p++;
                size_t sn = p - s; int func = *p == '('; while (*p == ' ' || *p == '\t') p++;
                define(&t, s, sn, p, strlen(p), func);
            } else if (emit && IS("undef")) { const char *s = p; while (idc((unsigned char)*p)) p++; undef(&t, s, p - s); }
            else if (IS("line") || IS("pragma")) emit = 0;
        }
        if (emit) put(&out, line, strlen(line));
        put(&out, "\n", 1);
        *stop = keep; line = next;
    }
    for (int i = 0; i < t.n; ++i) { free(t.m[i].name); free(t.m[i].value); }
    free(t.m); free(src);
    if (bad || top) { free(out.s); return NULL; } // shader raro: que siga el camino de siempre
    if (!out.s) put(&out, "", 0);
    return out.s;
}
