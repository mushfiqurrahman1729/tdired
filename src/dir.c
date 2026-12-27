// SPDX-License-Identifier: GPL-3.0-or-later
/* Copyright (C) 2026 Mushfiqur Rahman */
/* dir.c - listing, sorting and windows */
#include "tdired.h"

Ent *arena;
Pane P[2];
char *pool;
int ap, split;

static int cmp(const void *a, const void *b)
{
	const Ent *x = a, *y = b;
	int d = !!S_ISDIR(y->mode) - !!S_ISDIR(x->mode);
	if (d)
		return d;
	if (x->key != y->key)
		return x->key < y->key ? 1 : -1;
	return strcmp(pool + x->off, pool + y->off);
}

void find_name(const char *name)
{
	for (int i = 0; i < n; i++)
		if (!strcmp(NAME(i), name)) {
			cur = i;
			return;
		}
}

static unsigned long long hash(const char *p)
{
	unsigned long long h = 14695981039346656037ULL;
	while (*p)
		h = (h ^ (unsigned char)*p++) * 1099511628211ULL;
	return h & ~255ULL;
}

static int cmph(const void *a, const void *b)
{
	unsigned long long x = *(const unsigned long long *)a & ~255ULL,
			   y = *(const unsigned long long *)b & ~255ULL;
	return (x > y) - (x < y);
}

void load(void)
{
	int nm = 0;
	for (int i = 0; i < n; i++)
		nm += ent[i].mark != ' ';
	unsigned long long *saved = nm ? malloc(nm * sizeof *saved) : NULL;
	if (saved) {
		for (int i = 0, j = 0; i < n; i++)
			if (ent[i].mark != ' ')
				saved[j++] =
				    hash(NAME(i)) | (unsigned char)ent[i].mark;
		qsort(saved, nm, sizeof *saved, cmph);
	}
	char keep[NAME_MAX + 1] = "";
	if (n && cur < n)
		snprintf(keep, sizeof keep, "%s", NAME(cur));
	if (!getcwd(cwd, sizeof cwd))
		strcpy(cwd, "?");
	int on = split ? P[!ap].len : 0, base = ap ? on : 0, max = maxe - on,
	    c = 0;
	size_t ou = split ? P[!ap].used : 0, pbase = ap ? ou : 0,
	       pmax = poolsize - ou, used = 0;
	Ent *a = arena + base;
	DIR *d = opendir(".");
	struct dirent *e;
	struct stat st;
	trunc_ = 0;
	if (!d)
		fail("opendir");
	while (d && (e = readdir(d))) {
		char *s = e->d_name;
		size_t l = strlen(s) + 1;
		if (!strcmp(s, ".") || !strcmp(s, "..") ||
		    (!hidden && *s == '.'))
			continue;
		if (c == max || used + l > pmax) {
			trunc_ = 1;
			break;
		}
		if (lstat(s, &st))
			continue;
		memcpy(pool + pbase + used, s, l);
		a[c++] = (Ent){sortby == 1   ? st.st_mtime
			       : sortby == 2 ? st.st_size
					     : 0,
			       pbase + used, st.st_mode, ' '};
		used += l;
	}
	if (d)
		closedir(d);
	qsort(a, c, sizeof *a, cmp);
	if (ap) {
		size_t to = poolsize - used;
		for (int i = 0; i < c; i++)
			a[i].off += to - pbase;
		memmove(pool + to, pool + pbase, used);
		memmove(arena + maxe - c, a, c * sizeof *a);
	}
	n = c;
	P[ap].used = used;
	for (int i = 0; saved && i < n; i++) {
		unsigned long long h = hash(NAME(i)),
				   *m = bsearch(&h, saved, nm, sizeof *saved,
						cmph);
		if (m)
			ent[i].mark = *m & 255;
	}
	free(saved);
	find_name(keep);
	if (cur >= n)
		cur = n ? n - 1 : 0;
}

void other(void)
{
	ap = !ap;
	if (chdir(cwd))
		fail(cwd);
}

void refresh_other(void)
{
	if (!split)
		return;
	other();
	load();
	other();
}

void unsplit(int keep)
{
	if (!split) {
		say("only one window");
		return;
	}
	if (keep == 1) {
		size_t from = poolsize - P[1].used;
		memmove(arena, arena + maxe - P[1].len,
			P[1].len * sizeof *arena);
		memmove(pool, pool + from, P[1].used);
		for (int i = 0; i < P[1].len; i++)
			arena[i].off -= from;
		P[0] = P[1];
	}
	split = 0;
	ap = 0;
	if (chdir(cwd))
		fail(cwd);
}

void dosplit(void)
{
	if (split)
		return;
	P[1] = P[0];
	P[1].len = 0;
	P[1].used = 0;
	split = 1;
	ap = 1;
	n = 0;
	load();
	cur = P[0].pos < n ? P[0].pos : 0;
	ap = 0;
}

void go(const char *dir)
{
	if (chdir(dir))
		fail(dir);
	else {
		n = cur = top = 0;
		load();
	}
}

/* expand a leading "~" or "~/" into o, which holds PATH_MAX bytes */
void untilde(char *o, const char *p)
{
	const char *home = getenv("HOME");

	if (*p == '~' && (!p[1] || p[1] == '/') && home)
		snprintf(o, PATH_MAX, "%s%s", home, p + 1);
	else
		snprintf(o, PATH_MAX, "%s", p);
}

/* like ask(), then expand "~"; buf holds PATH_MAX bytes */
int ask_path(const char *q, char *buf)
{
	char typed[PATH_MAX] = "";

	if (!ask(q, typed, sizeof typed))
		return 0;
	untilde(buf, typed);
	return 1;
}

/* C-x d: ask for a path; enter a directory, or put the cursor on a file */
void jump_to(void)
{
	char a[PATH_MAX] = "", p[PATH_MAX];
	struct stat st;

	if (!ask("Jump to: ", a, sizeof a))
		return;
	untilde(p, a);
	if (stat(p, &st) && lstat(p, &st)) {
		fail(a);
		return;
	}
	if (S_ISDIR(st.st_mode)) {
		go(p);
		return;
	}
	char *s = strrchr(p, '/'), *name = s ? s + 1 : p;

	if (*name == '.')
		hidden = 1;
	if (s == p) {
		go("/");
	} else if (s) {
		*s = 0;
		go(p);
	} else {
		load();
	}
	find_name(name);
}

void up(void)
{
	char from[PATH_MAX];
	strcpy(from, cwd);
	go("..");
	char *s = strrchr(from, '/');
	if (s)
		find_name(s + 1);
}
