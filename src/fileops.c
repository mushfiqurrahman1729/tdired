// SPDX-License-Identifier: GPL-3.0-or-later
/* Copyright (C) 2026 Mushfiqur Rahman */
/* fileops.c - copy, move, delete and link */
#include "tdired.h"

char src[PATH_MAX], dst[PATH_MAX];
static char clip[64 * 1024], clipdir[PATH_MAX];
static size_t cliplen;
static int clipcopy;
static dev_t skip_dev;
static ino_t skip_ino;

int push(char *p, const char *name)
{
	size_t l = strlen(p);
	if (l + strlen(name) + 2 > PATH_MAX) {
		errno = ENAMETOOLONG;
		return -1;
	}
	sprintf(p + l, "%s%s", l && p[l - 1] == '/' ? "" : "/", name);
	return (int)l;
}

static int walk(int copying, int depth)
{
	struct stat st, t;
	if (lstat(src, &st))
		return -1;
	if (copying && !lstat(dst, &t) && t.st_dev == st.st_dev &&
	    t.st_ino == st.st_ino) {
		errno = EINVAL;
		return -1;
	}
	if (S_ISDIR(st.st_mode)) {
		if (copying) {
			if (st.st_dev == skip_dev && st.st_ino == skip_ino) {
				errno = EINVAL;
				return -1;
			} /* into itself */
			if (mkdir(dst, 0700) && errno != EEXIST)
				return -1;
			if (stat(dst, &t))
				return -1;
			if (!S_ISDIR(t.st_mode)) {
				errno = ENOTDIR;
				return -1;
			}
			if (!depth)
				skip_dev = t.st_dev, skip_ino = t.st_ino;
		}
		DIR *d = opendir(src);
		struct dirent *e;
		int rc = 0;
		if (!d)
			return -1;
		while (!rc && (errno = 0, e = readdir(d))) {
			if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, ".."))
				continue;
			int a = push(src, e->d_name),
			    b = copying ? push(dst, e->d_name) : 0;
			rc = a < 0 || b < 0 ? -1 : walk(copying, depth + 1);
			if (a >= 0)
				src[a] = 0;
			if (copying && b >= 0)
				dst[b] = 0;
		}
		if (errno)
			rc = -1;
		int err = errno;
		closedir(d);
		errno = err;
		if (rc)
			return rc;
		return copying ? chmod(dst, st.st_mode & 07777) : rmdir(src);
	}
	if (!copying)
		return unlink(src);
	if (S_ISLNK(st.st_mode)) {
		char to[PATH_MAX];
		ssize_t l = readlink(src, to, sizeof to - 1);
		if (l < 0)
			return -1;
		to[l] = 0;
		if (unlink(dst) && errno != ENOENT)
			return -1;
		return symlink(to, dst);
	}
	if (!S_ISREG(st.st_mode)) {
		errno = ENOTSUP;
		return -1;
	}
	if (!lstat(dst, &t) && !S_ISREG(t.st_mode) && unlink(dst))
		return -1;
	int in = open(src, O_RDONLY), fd, rc = 0;
	if (in < 0)
		return -1;
	fd = open(dst, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	if (fd < 0) {
		close(in);
		return -1;
	}
	static char buf[16384];
	ssize_t r;
	while ((r = read(in, buf, sizeof buf)) > 0)
		if (write(fd, buf, r) != r) {
			r = -1;
			break;
		}
	if (r < 0 || fchmod(fd, st.st_mode & 07777))
		rc = -1;
	close(in);
	if (close(fd))
		rc = -1;
	return rc;
}

/* targets: marked files, else the one under the cursor */
int marked(char m)
{
	int c = 0;
	for (int i = 0; i < n; i++)
		c += ent[i].mark == m;
	return c;
}

int target(int i, char m)
{
	return marked(m) ? ent[i].mark == m : i == cur;
}

void delete_files(char m)
{
	int c = marked(m), done = 0;
	char what[NAME_MAX + 40];
	if (!n)
		return;
	if (c)
		snprintf(what, sizeof what, "%d files", c);
	else
		clean(what, sizeof what, NAME(cur));
	if (!yes("Delete %s, including directory contents? (y/n)", what))
		return;
	for (int i = 0; i < n; i++)
		if (target(i, m)) {
			snprintf(src, sizeof src, "%s", NAME(i));
			if (walk(0, 0)) {
				fail(NAME(i));
				break;
			}
			done++;
		}
	if (!*msg)
		say("deleted %d", done);
	load();
}

/* src -> dst: 1 done, 0 skipped, -1 failed */
int move_one(int move)
{
	struct stat st, t;
	if (!lstat(dst, &t)) {
		const char *q = "Overwrite %s? (y/n)";
		if (!lstat(src, &st)) {
			if (st.st_dev == t.st_dev && st.st_ino == t.st_ino) {
				say("same file: %s", dst);
				return 0;
			}
			/* the warning goes first: long lines are cut off */
			if (S_ISDIR(st.st_mode) && S_ISDIR(t.st_mode))
				q = move && st.st_dev == t.st_dev
					    ? "Replace folder (only if empty) "
					      "%s? (y/n)"
					    : "Merge, replacing same-named "
					      "files, into %s? (y/n)";
		}
		if (!yes(q, dst))
			return 0;
	}
	skip_dev = 0;
	skip_ino = 0;
	if (!move) {
		if (walk(1, 0))
			goto bad;
	} else if (rename(src, dst) &&
		   (errno != EXDEV || walk(1, 0) || walk(0, 0)))
		goto bad;
	return 1;
bad:
	fail(dst);
	return -1;
}

/* remember names for z; copy selects what z will do with them */
void cutfiles(int copy)
{
	cliplen = 0;
	clipcopy = copy;
	strcpy(clipdir, cwd);
	int c = 0, m = marked('*');
	for (int i = 0; i < n; i++)
		if (m ? ent[i].mark == '*' : i == cur) {
			size_t l = strlen(NAME(i)) + 1;
			if (cliplen + l > sizeof clip) {
				cliplen = 0;
				say("too many files");
				return;
			}
			memcpy(clip + cliplen, NAME(i), l);
			cliplen += l;
			c++;
		}
	for (int i = 0; i < n; i++)
		if (ent[i].mark == '*')
			ent[i].mark = ' ';
	say("%s %d (z pastes)", copy ? "copying" : "cut", c);
}

void paste(void)
{
	size_t i = 0, keep = 0;
	int done = 0, stop = 0;
	if (!cliplen) {
		say("nothing to paste");
		return;
	}
	while (i < cliplen) {
		size_t l = strlen(clip + i) + 1;
		int r = 0;
		if (!stop) {
			snprintf(src, sizeof src, "%s", clipdir);
			snprintf(dst, sizeof dst, "%s", cwd);
			r = push(src, clip + i) < 0 || push(dst, clip + i) < 0
				? -1
				: move_one(!clipcopy);
			if (r < 0)
				stop = 1;
		}
		if (r == 1)
			done++;
		/* moved files leave the list, copies can be pasted again */
		if (r != 1 || clipcopy) {
			memmove(clip + keep, clip + i, l);
			keep += l;
		}
		i += l;
	}
	cliplen = keep;
	if (!*msg)
		say("pasted %d", done);
	load();
	refresh_other();
}

void transfer(int move)
{
	char to[PATH_MAX] = "";
	struct stat st;
	int c = marked('*'), done = 0;
	if (!n || !ask_path(move ? "Rename/move to: " : "Copy to: ", to))
		return;
	int isdir = !stat(to, &st) && S_ISDIR(st.st_mode);
	if (c > 1 && !isdir) {
		say("destination must be a directory");
		return;
	}
	for (int i = 0; i < n; i++)
		if (target(i, '*')) {
			snprintf(src, sizeof src, "%s", NAME(i));
			snprintf(dst, sizeof dst, "%s", to);
			if (isdir && push(dst, NAME(i)) < 0) {
				fail(to);
				break;
			}
			int r = move_one(move);
			if (r < 0)
				break;
			done += r;
		}
	if (!*msg)
		say("%s %d", move ? "moved" : "copied", done);
	load();
}

/* Y: relative symlinks */
void rellink(void)
{
	char to[PATH_MAX] = "", dir[PATH_MAX], real[PATH_MAX], rel[PATH_MAX];
	struct stat st;
	if (!n || !ask_path("Relative symlink to: ", to))
		return;
	int isdir = !stat(to, &st) && S_ISDIR(st.st_mode), done = 0;
	if (marked('*') > 1 && !isdir) {
		say("destination must be a directory");
		return;
	}
	for (int i = 0; i < n; i++)
		if (target(i, '*')) {
			snprintf(dst, sizeof dst, "%s", to);
			if (isdir && push(dst, NAME(i)) < 0) {
				fail(to);
				break;
			}
			snprintf(dir, sizeof dir, "%s", dst);
			char *sl = strrchr(dir, '/');
			if (!sl)
				strcpy(dir, ".");
			else if (sl == dir)
				sl[1] = 0;
			else
				*sl = 0;
			snprintf(src, sizeof src, "%s", cwd);
			if (!realpath(dir, real) || push(src, NAME(i)) < 0) {
				fail(dst);
				break;
			}
			size_t k = 0, same = 0; /* length of the shared leading
						   directories */
			for (;; k++) {
				if ((!real[k] || real[k] == '/') &&
				    (!src[k] || src[k] == '/'))
					same = k;
				if (!real[k] || real[k] != src[k])
					break;
			}
			size_t l = 0;
			rel[0] = 0;
			for (char *p = real + same; *p; p++)
				if (*p == '/' && p[1])
					add(rel, &l, "../", 3);
			const char *rest = src + same + (src[same] == '/');
			if (!add(rel, &l, rest, strlen(rest)) ||
			    symlink(rel, dst)) {
				fail(dst);
				break;
			}
			done++;
		}
	if (!*msg)
		say("linked %d", done);
	load();
	refresh_other();
}
