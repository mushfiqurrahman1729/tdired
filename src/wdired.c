// SPDX-License-Identifier: GPL-3.0-or-later
/* Copyright (C) 2026 Mushfiqur Rahman */
/* wdired.c - edit names, modes and link targets */
#include "tdired.h"

#define WMAX 4096
#define WKEEP ((unsigned)-1)
static struct {
	int i, mode;
	unsigned to, link;
	char del;
} chg[WMAX];
static char wpool[64 * 1024];
static size_t wused;

static void wtemp(char *o, int k)
{
	snprintf(o, 64, ".tdired-wd-%ld-%d", (long)getpid(), k);
}

static unsigned wstore(const char *s)
{
	size_t l = strlen(s) + 1, at = wused;
	if (at + l > sizeof wpool)
		return WKEEP;
	memcpy(wpool + at, s, l);
	wused += l;
	return at;
}

/* "-rwxr-xr-x" -> mode bits, -1 if malformed */
static int wmode(const char *p)
{
	int m = 0;
	for (int b = 0; b < 9; b++) {
		char c = p[b + 1];
		if (c == "rwx"[b % 3])
			m |= 0400 >> b;
		else if ((b == 2 || b == 5) && (c == 's' || c == 'S'))
			m |= (b == 2 ? S_ISUID : S_ISGID) |
			     (c == 's' ? 0400 >> b : 0);
		else if (b == 8 && (c == 't' || c == 'T'))
			m |= S_ISVTX | (c == 't' ? 1 : 0);
		else if (c != '-')
			return -1;
	}
	return m;
}

static ssize_t wtarget(int i, char *o)
{
	ssize_t l = readlink(NAME(i), o, PATH_MAX - 1);
	o[l < 0 ? 0 : l] = 0;
	return l;
}

/* collect changed lines; 0 means reject the whole edit */
static int wread(FILE *f, int *count)
{
	static unsigned char *seen;
	static char line[2 * PATH_MAX + 64];
	char old[PATH_MAX], p[11];
	int c = 0;
	if (!seen)
		seen = malloc(maxe / 8 + 1);
	if (!seen) {
		fail("wdired");
		return 0;
	}
	memset(seen, 0, maxe / 8 + 1);
	wused = 0;
	while (fgets(line, sizeof line, f)) {
		char *end;
		long i = strtol(line, &end, 10) - 1;
		line[strcspn(line, "\n")] = 0;
		if (!*line)
			continue;
		if ((*end != '\t' && *end) || i < 0 || i >= n ||
		    (seen[i / 8] & 1 << i % 8))
			goto bad;
		seen[i / 8] |= 1 << i % 8;
		char *name = *end ? end + 1 : end, *to = NULL;
		int mode = -1;
		if (!bare && *name) {
			size_t l = strcspn(name, "\t");
			perms(p, ent[i].mode);
			if (l != 10)
				goto bad;
			if (memcmp(name, p, 10)) {
				if (S_ISLNK(ent[i].mode) || name[0] != p[0] ||
				    (mode = wmode(name)) < 0)
					goto bad;
			}
			name += name[l] ? l + 1 : l;
			if (S_ISLNK(ent[i].mode) && *name) {
				char *a = strstr(name, " -> ");
				if (!a || !a[4] || wtarget(i, old) < 0)
					goto bad;
				*a = 0;
				if (strcmp(a + 4, old))
					to = a + 4;
			}
		}
		int del = !*name, moved = !del && strcmp(name, NAME(i));
		if (!del && !moved && mode < 0 && !to)
			continue;
		if (c == WMAX)
			goto full;
		chg[c].i = i;
		chg[c].del = del;
		chg[c].mode = mode;
		chg[c].to = chg[c].link = WKEEP;
		if (moved && (chg[c].to = wstore(name)) == WKEEP)
			goto full;
		if (to && (chg[c].link = wstore(to)) == WKEEP)
			goto full;
		c++;
	}
	*count = c;
	return 1;
bad:
	say("bad line, nothing changed: %s", line);
	return 0;
full:
	say("too many changes at once");
	return 0;
}

/* a new name must be unique and either free or itself being renamed away */
static int wcheck(int c)
{
	struct stat t, o;
	for (int k = 0; k < c; k++) {
		if (chg[k].to == WKEEP)
			continue;
		const char *to = wpool + chg[k].to;
		for (int j = 0; j < k; j++)
			if (chg[j].to != WKEEP &&
			    !strcmp(to, wpool + chg[j].to)) {
				say("two files named %s, nothing changed", to);
				return 0;
			}
		if (lstat(to, &t))
			continue;
		int moving = 0;
		for (int j = 0; j < c && !moving; j++)
			moving = chg[j].to != WKEEP &&
				 !lstat(NAME(chg[j].i), &o) &&
				 o.st_dev == t.st_dev && o.st_ino == t.st_ino;
		if (!moving) {
			say("%s exists, nothing changed", to);
			return 0;
		}
	}
	return 1;
}

static void wparents(const char *to)
{
	char p[PATH_MAX];
	snprintf(p, sizeof p, "%s", to);
	for (char *s = p + 1; *p && (s = strchr(s, '/')); s++) {
		*s = 0;
		mkdir(p, 0777);
		*s = '/';
	}
}

static void wapply(int c)
{
	char tmp[64];
	struct stat st;
	int k, stop = 0, done = 0, flagged = 0;
	for (k = 0; k < c;
	     k++) { /* modes, link targets and D flags use the old names */
		const char *name = NAME(chg[k].i);
		if (chg[k].del) {
			ent[chg[k].i].mark = 'D';
			flagged++;
			continue;
		}
		if (chg[k].mode >= 0) {
			if (chmod(name, chg[k].mode))
				fail(name);
			else
				done++;
		}
		if (chg[k].link !=
		    WKEEP) { /* make the new link aside, then swap it in */
			wtemp(tmp, k);
			if (symlink(wpool + chg[k].link, tmp))
				fail(name);
			else if (rename(tmp, name)) {
				fail(name);
				unlink(tmp);
			} else
				done++;
		}
	}
	for (k = 0; k < c && !stop;
	     k++) { /* step 1: move aside, so swaps work */
		if (chg[k].to == WKEEP)
			continue;
		wtemp(tmp, k);
		if (rename(NAME(chg[k].i), tmp)) {
			fail(NAME(chg[k].i));
			stop = 1;
		}
	}
	int moved = stop ? k - 1 : k;
	for (k = 0; k < moved;
	     k++) { /* step 2: final names, or back on failure */
		if (chg[k].to == WKEEP)
			continue;
		const char *to = wpool + chg[k].to, *from = NAME(chg[k].i);
		wtemp(tmp, k);
		if (!stop) {
			wparents(to);
			if (!lstat(to, &st))
				errno = EEXIST;
			else if (!rename(tmp, to)) {
				done++;
				continue;
			}
			fail(to);
		}
		if (!lstat(from, &st) || rename(tmp, from))
			say("%s is now %s", from, tmp);
	}
	if (!*msg) {
		if (flagged)
			say("changed %d, flagged %d (x deletes)", done,
			    flagged);
		else
			say("changed %d", done);
	}
}

void wdired(void)
{
	char path[PATH_MAX], cmd[PATH_MAX], old[PATH_MAX], p[11];
	const char *dir = getenv("TMPDIR"), *ed = getenv("VISUAL");
	if (!n)
		return;
	if (!ed || !*ed)
		ed = getenv("EDITOR");
	if (!ed || !*ed)
		ed = "vi";
	snprintf(path, sizeof path, "%s/tdired-XXXXXX",
		 dir && *dir ? dir : "/tmp");
	int fd = mkstemp(path), m = marked('*'), c = 0, ok = 0;
	FILE *f = fd < 0 ? NULL : fdopen(fd, "w");
	if (!f) {
		fail("temp file");
		if (fd >= 0)
			close(fd);
		return;
	}
	for (int i = 0; i < n; i++) {
		if ((m && ent[i].mark != '*') || strchr(NAME(i), '\n'))
			continue;
		if (bare) {
			fprintf(f, "%d\t%s\n", i + 1, NAME(i));
			continue;
		}
		perms(p, ent[i].mode);
		if (!S_ISLNK(ent[i].mode))
			fprintf(f, "%d\t%s\t%s\n", i + 1, p, NAME(i));
		else if (wtarget(i, old) >= 0 && !strchr(old, '\n') &&
			 !strstr(NAME(i), " -> "))
			fprintf(f, "%d\t%s\t%s -> %s\n", i + 1, p, NAME(i),
				old);
	}
	if (fclose(f)) {
		fail("temp file");
		unlink(path);
		return;
	}
	setenv("A", path, 1);
	snprintf(cmd, sizeof cmd, "%s \"$A\"", ed);
	run(cmd, 0, 3);
	if (!*msg && (f = fopen(path, "r"))) {
		ok = wread(f, &c);
		fclose(f);
	}
	unlink(path);
	if (ok && !c)
		say("no changes");
	else if (ok && wcheck(c)) {
		char q[32];
		snprintf(q, sizeof q, "%d", c);
		if (yes("Apply changes to %s files? (y/n)", q))
			wapply(c);
		else
			say("cancelled");
	}
	load();
	refresh_other();
}
