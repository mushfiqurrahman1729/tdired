// SPDX-License-Identifier: GPL-3.0-or-later
/* Copyright (C) 2026 Mushfiqur Rahman */
/* tdired.h - shared types, state and prototypes */
#ifndef TDIRED_H
#define TDIRED_H

#define _XOPEN_SOURCE 700
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <regex.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

enum {
	UP = 1000,
	DOWN,
	PGUP,
	PGDN,
	HOME,
	END,
	LEFT,
	RIGHT,
	MOMIT,
	MPREV,
	MNEXT,
	MUNMARK,
	MPREV_HIST,
	MNEXT_HIST
};
typedef struct {
	long long key;
	unsigned off;
	unsigned short mode;
	char mark;
} Ent;
#define NAME(i) (pool + ent[i].off)

typedef struct {
	int len, pos, first, dots, order, cutoff, bare;
	size_t used;
	char cwd[PATH_MAX];
} Pane;
extern Ent *arena;
extern int maxe;
extern size_t poolsize;
extern char *pool, **runav;
const char *options(int argc, char **argv);
extern Pane P[2];
extern int ap, split, view, rows, cols;
#define n (P[ap].len)
#define cur (P[ap].pos)
#define top (P[ap].first)
#define hidden (P[ap].dots)
#define sortby (P[ap].order)
#define trunc_ (P[ap].cutoff)
#define bare (P[ap].bare)
#define cwd (P[ap].cwd)
#define ent (arena + (ap ? maxe - P[1].len : 0))
extern char msg[512], src[PATH_MAX], dst[PATH_MAX];
extern int escaped;
extern struct termios orig;

void out(const char *s);
void cooked(void);
void raw(void);
void say(const char *f, ...);
void fail(const char *what);
void onwinch(int s);
int readkey(void);
int ask(const char *q, char *buf, size_t max);
int yes(const char *f, const char *s);
void find_name(const char *name);
void load(void);
void other(void);
void refresh_other(void);
void unsplit(int keep);
void dosplit(void);
void go(const char *dir);
void up(void);
void untilde(char *o, const char *p);
int ask_path(const char *q, char *buf);
void jump_to(void);
void clean(char *o, size_t max, const char *s);
void perms(char *p, mode_t m);
void draw(void);
void help(void);
int isearch(int dir);
int push(char *p, const char *name);
int marked(char m);
int target(int i, char m);
void delete_files(char m);
int move_one(int move);
void cutfiles(int copy);
void paste(void);
void transfer(int move);
void rellink(void);
int add(char *o, size_t *l, const char *s, size_t k);
void regexop(int op);
void create(int dir, int batch, long count);
void wdired(void);
void filetype(void);
void run(const char *cmd, int all, int pause);
void visit(void);
void tool(const char *prompt, const char *cmd, int pause, int path);
void command(int k, int count, int page, int batch, long number, int *pending);

#endif /* TDIRED_H */
