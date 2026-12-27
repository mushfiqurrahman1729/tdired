// SPDX-License-Identifier: GPL-3.0-or-later
/* Copyright (C) 2026 Mushfiqur Rahman */
/* create.c - file and pattern creation */
#include "tdired.h"

#define GENMAX 100000
static struct {
	long idx, total, made, skipped;
	int dry, dir;
	char first[NAME_MAX + 1], last[NAME_MAX + 1];
} G;

/* 1 made, 0 already there, -1 error */
static int make(const char *p, int dir)
{
	if (dir)
		return !mkdir(p, 0777) ? 1 : errno == EEXIST ? 0 : -1;
	int f = open(p, O_WRONLY | O_CREAT | O_EXCL, 0666);
	if (f < 0)
		return errno == EEXIST ? 0 : -1;
	close(f);
	return 1;
}

/* expand [a-z] sets, (x|y) choices and {001} counters; returns 0 to stop */
static int gen(const char *p, char *o, size_t l)
{
	const char *e;
	size_t m = l;
	if (!*p) {
		o[l] = 0;
		if (++G.total > GENMAX) {
			say("more than %d names", GENMAX);
			return 0;
		}
		if (G.dry) {
			if (G.total == 1)
				snprintf(G.first, sizeof G.first, "%s", o);
			snprintf(G.last, sizeof G.last, "%s", o);
			return 1;
		}
		int r = make(o, G.dir);
		if (r < 0) {
			fail(o);
			return 0;
		}
		if (r)
			G.made++;
		else
			G.skipped++;
		return 1;
	}
	if (*p == '[' && (e = strchr(p + 1, ']'))) {
		for (const char *c = p + 1; c < e; c++) {
			int a = (unsigned char)*c, b = a;
			if (c + 2 < e && c[1] == '-')
				b = (unsigned char)c[2], c += 2;
			for (; a <= b; a++) {
				if (!add(o, &m, (char[]){a}, 1) ||
				    !gen(e + 1, o, m))
					return 0;
				m = l;
			}
		}
		return 1;
	}
	if (*p == '(' && (e = strchr(p + 1, ')'))) {
		for (const char *a = p + 1, *bar;; a = bar + 1) {
			bar = a + strcspn(a, "|)");
			m = l;
			if (!add(o, &m, a, bar - a) || !gen(e + 1, o, m))
				return 0;
			if (bar == e)
				return 1;
		}
	}
	if (*p == '{' && (e = strchr(p, '}')) &&
	    strspn(p + 1, "0123456789") == (size_t)(e - p - 1)) {
		char num[32];
		int w = e - p - 1;
		snprintf(num, sizeof num, "%0*ld", w > 18 ? 18 : w,
			 (w ? atol(p + 1) : 1) + G.idx);
		return add(o, &m, num, strlen(num)) && gen(e + 1, o, m);
	}
	if (*p == '\\' && p[1])
		p++;
	return add(o, &m, p, 1) && gen(p + 1, o, m);
}

static int expand(const char *pat, long count, int dry)
{
	char o[PATH_MAX];
	G.total = G.made = G.skipped = 0;
	G.dry = dry;
	for (G.idx = 0; G.idx < count; G.idx++)
		if (!gen(pat, o, 0))
			return 0;
	return 1;
}

/* batch: C-u was given; count: typed number, or 0 to ask */
void create(int dir, int batch, long count)
{
	char a[PATH_MAX] = "", num[16] = "", q[2 * NAME_MAX + 100];
	const char *what = dir ? "directories" : "files";
	if (!ask_path(batch ? "Pattern ({001} [a-z] (x|y)): "
		      : dir ? "Make directory: "
			    : "Touch file: ",
		      a))
		return;
	if (!batch) {
		int r = make(a, dir);
		if (r < 0 || (!r && !dir && utimensat(AT_FDCWD, a, NULL, 0)))
			fail(a);
		else if (!r && dir)
			say("already exists: %s", a);
	} else {
		if (strchr(a, '{')) {
			if (!count && !ask("How many: ", num, sizeof num))
				return;
			if (!count)
				count = atol(num);
			if (count < 1 || count > GENMAX) {
				say("count must be 1 to %d", GENMAX);
				return;
			}
		} else if (count > 1) {
			say("add a {} counter to the pattern");
			return;
		} else
			count = 1;
		G.dir = dir;
		if (!expand(a, count, 1)) {
			if (!*msg)
				say("name too long");
			return;
		}
		snprintf(q, sizeof q, "Create %ld %s: %s ... %s", G.total, what,
			 G.first, G.last);
		clean(msg, sizeof msg, q);
		int ok = yes("%s ? (y/n)", msg);
		*msg = 0;
		if (!ok)
			return;
		if (expand(a, count, 0))
			say("created %ld %s, %ld already there", G.made, what,
			    G.skipped);
	}
	load();
	find_name(a);
	refresh_other();
}
