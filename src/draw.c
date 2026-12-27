// SPDX-License-Identifier: GPL-3.0-or-later
/* Copyright (C) 2026 Mushfiqur Rahman */
/* draw.c - screen output */
#include "tdired.h"

int view = 1;

void clean(char *o, size_t max, const char *s)
{
	size_t i = 0;
	for (; *s && i + 1 < max; s++)
		o[i++] = (unsigned char)*s < 32 || *s == 127 ? '?' : *s;
	o[i] = 0;
}

/* "drwxr-xr-x" */
void perms(char *p, mode_t m)
{
	p[0] = S_ISDIR(m)    ? 'd'
	       : S_ISLNK(m)  ? 'l'
	       : S_ISFIFO(m) ? 'p'
	       : S_ISSOCK(m) ? 's'
	       : S_ISCHR(m)  ? 'c'
	       : S_ISBLK(m)  ? 'b'
			     : '-';
	for (int b = 0; b < 9; b++)
		p[b + 1] = m & (0400 >> b) ? "rwx"[b % 3] : '-';
	if (m & S_ISUID)
		p[3] = m & S_IXUSR ? 's' : 'S';
	if (m & S_ISGID)
		p[6] = m & S_IXGRP ? 's' : 'S';
	if (m & S_ISVTX)
		p[9] = m & S_IXOTH ? 't' : 'T';
	p[10] = 0;
}

static void window(int h, int active)
{
	if (h < 1)
		h = 1;
	if (cur < top)
		top = cur;
	if (cur >= top + h)
		top = cur - h + 1;
	char line[1400], name[600], link[600], lc[600], date[32];
	clean(name, sizeof name, cwd);
	snprintf(line, sizeof line, "%s %s:  %d entries%s\033[K\033[m\r\n",
		 active && split ? "\033[1m*" : " ", name, n,
		 trunc_ ? " (truncated)" : "");
	out(line);
	for (int i = top; i < top + h; i++) {
		if (i >= n) {
			out("\033[K\r\n");
			continue;
		}
		Ent *e = &ent[i];
		struct stat st;
		clean(name, sizeof name, NAME(i));
		if (bare) { /* '(' : names only */
			snprintf(line, sizeof line, "%s%c %s\033[K\033[m\r\n",
				 i == cur && active ? "\033[7m" : "", e->mark,
				 name);
			out(line);
			continue;
		}
		if (lstat(NAME(i), &st))
			memset(&st, 0, sizeof st);
		mode_t m = e->mode;
		char p[11];
		perms(p, m);
		strftime(date, sizeof date, "%Y-%m-%d %H:%M",
			 localtime(&st.st_mtime));
		*link = 0;
		if (S_ISLNK(m)) {
			ssize_t l = readlink(NAME(i), lc, sizeof lc - 1);
			if (l >= 0) {
				lc[l] = 0;
				strcpy(link, " -> ");
				clean(link + 4, sizeof link - 4, lc);
			}
		}
		snprintf(line, sizeof line,
			 "%s%c %s %10lld %s %s%s\033[K\033[m\r\n",
			 i == cur && active ? "\033[7m" : "", e->mark, p,
			 (long long)st.st_size, date, name, link);
		out(line);
	}
}

void draw(void)
{
	struct winsize w;
	if (!ioctl(1, TIOCGWINSZ, &w) && w.ws_row)
		rows = w.ws_row, cols = w.ws_col;
	char line[1400];
	int body = rows - 1, a = ap;
	out("\033[H");
	for (int i = 0; i <= split; i++) {
		int h = (split ? (i ? body - body / 2 : body / 2) : body) - 1;
		if (i == a)
			view = h > 0 ? h : 1;
		ap = i;
		if (!chdir(cwd))
			window(h, i == a);
	}
	ap = a;
	if (chdir(cwd))
		fail(cwd);
	clean(line, (size_t)cols < sizeof line ? (size_t)cols : sizeof line,
	      *msg ? msg
		   : "?/h help  q quit  C-g cancel  M-p/M-n history up/down");
	out(line);
	out("\033[K");
}
