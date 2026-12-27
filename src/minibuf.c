// SPDX-License-Identifier: GPL-3.0-or-later
/* Copyright (C) 2026 Mushfiqur Rahman */
/* minibuf.c - prompts, with history and filename completion */
#include "tdired.h"

#define HISTMAX 4096

/* NUL-separated entries, oldest first */
static char hist[HISTMAX];
static size_t histlen;

static void hist_add(const char *s)
{
	size_t l = strlen(s) + 1, last = histlen;

	if (l > sizeof hist)
		return;
	if (last)
		for (last--; last && hist[last - 1]; last--)
			;
	if (histlen && !strcmp(hist + last, s))
		return;
	while (histlen + l > sizeof hist) {
		size_t old = strlen(hist) + 1;

		histlen -= old;
		memmove(hist, hist + old, histlen);
	}
	memcpy(hist + histlen, s, l);
	histlen += l;
}

/* entry number back, counting from the newest (1); NULL if none */
static const char *hist_get(int back)
{
	size_t at = histlen;

	while (back--) {
		if (!at)
			return NULL;
		for (at--; at && hist[at - 1]; at--)
			;
	}
	return hist + at;
}

/*
 * Complete the file name that ends buf. In a shell command it starts after
 * the last space, elsewhere the whole buffer is one path. Candidates are
 * listed in msg when there is more than one.
 */
static void complete(char *buf, size_t max, int shell)
{
	char *word = shell && strrchr(buf, ' ') ? strrchr(buf, ' ') + 1 : buf;
	char *slash = strrchr(word, '/');
	char *base = slash ? slash + 1 : word;
	char dir[PATH_MAX] = ".", best[NAME_MAX + 1], list[sizeof msg] = "";
	size_t bl = strlen(base), common = 0, used = 0;
	int hits = 0, isdir = 0;
	struct dirent *e;
	struct stat st;
	DIR *d;

	if (slash)
		snprintf(dir, sizeof dir, "%.*s", (int)(base - word), word);
	char path[PATH_MAX];

	untilde(path, dir);
	d = opendir(path);
	if (!d)
		return;
	while ((e = readdir(d))) {
		const char *s = e->d_name;
		size_t i = 0;

		if (strncmp(s, base, bl) || !strcmp(s, ".") ||
		    !strcmp(s, "..") || (!bl && *s == '.'))
			continue;
		if (!hits++) {
			snprintf(best, sizeof best, "%s", s);
			common = strlen(best);
			isdir = !fstatat(dirfd(d), s, &st, 0) &&
				S_ISDIR(st.st_mode);
		} else {
			while (i < common && s[i] == best[i])
				i++;
			common = i;
		}
		if (used < sizeof list - 1)
			used += snprintf(list + used, sizeof list - used,
					 "%s  ", s);
	}
	closedir(d);
	if (!hits) {
		say("no match");
		return;
	}
	/* do not stop inside a UTF-8 character */
	while (common > bl && (best[common] & 0xC0) == 0x80)
		common--;
	if ((size_t)(base - buf) + common + 2 > max)
		return;
	memcpy(base, best, common);
	base[common] = 0;
	if (hits == 1 && isdir)
		strcat(base, "/");
	else if (hits > 1)
		clean(msg, sizeof msg, list);
}

int ask(const char *q, char *buf, size_t max)
{
	static char draft[PATH_MAX];
	int shell = strstr(q, "ommand") != NULL, back = 0;
	size_t l = strlen(buf);

	escaped = 0;
	for (;;) {
		char line[PATH_MAX + 200];

		snprintf(line, sizeof line, "\033[%d;1H\033[K%s%s\033[?25h",
			 rows, q, buf);
		out(line);
		int k = readkey();

		if (*msg) { /* remove the candidate list */
			*msg = 0;
			draw();
		}
		if (k == '\r' || k == '\n')
			break;
		if (k == 27 || k == 7 || k == 3) {
			l = 0;
			escaped = 1;
			break;
		}
		if (k == MPREV_HIST || k == MNEXT_HIST) {
			int to = back + (k == MPREV_HIST ? 1 : -1);

			if (to < 0 || (to && !hist_get(to)))
				continue;
			if (!back)
				snprintf(draft, sizeof draft, "%s", buf);
			back = to;
			snprintf(buf, max, "%s", to ? hist_get(to) : draft);
			l = strlen(buf);
			continue;
		}
		if (k == '\t') {
			complete(buf, max, shell);
			l = strlen(buf);
			if (*msg) {
				snprintf(line, sizeof line,
					 "\033[%d;1H\033[K%.*s", rows - 1,
					 cols - 1, msg);
				out(line);
			}
			continue;
		}
		if (k == 127 || k == 8) {
			while (l && (buf[--l] & 0xC0) == 0x80)
				;
		} else if (k == 21) {
			l = 0;
		} else if (k >= 32 && k < 256 && l + 1 < max) {
			buf[l++] = k;
		}
		buf[l] = 0;
	}
	out("\033[?25l");
	if (!l)
		say("cancelled");
	else
		hist_add(buf);
	return l > 0;
}
