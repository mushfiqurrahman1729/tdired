// SPDX-License-Identifier: GPL-3.0-or-later
/* Copyright (C) 2026 Mushfiqur Rahman */
/* keys.c - key commands */
#include "tdired.h"

/* to next/previous directory or marked line */
static void jump(int dir, int count, int marks)
{
	while (count--) {
		int k = 1;
		for (; k <= n; k++) {
			int i = ((cur + dir * k) % n + n) % n;
			if (marks ? ent[i].mark != ' ' : S_ISDIR(ent[i].mode)) {
				cur = i;
				break;
			}
		}
		if (k > n) {
			say(marks ? "no marked files" : "no directories");
			return;
		}
	}
}

/* k: drop lines from the listing only */
static void omit(int count)
{
	Ent *a = ent;
	int j = 0, m = marked('*');
	for (int i = 0; i < n; i++)
		if (!(m ? a[i].mark == '*' : i >= cur && i < cur + count))
			a[j++] = a[i];
	if (ap)
		memmove(a + n - j, a, j * sizeof *a);
	n = j;
	if (cur >= n)
		cur = n ? n - 1 : 0;
}

/* '#' auto-save, '.' numbered backup */
static void flag(int kind)
{
	for (int i = 0; i < n; i++) {
		const char *s = NAME(i);
		size_t l = strlen(s), j = l - 1;
		int hit = 0;
		if (S_ISDIR(ent[i].mode))
			continue;
		if (kind == '#')
			hit = l > 1 && s[0] == '#' && s[l - 1] == '#';
		else if (s[j] == '~') {
			while (j && s[j - 1] >= '0' && s[j - 1] <= '9')
				j--;
			hit = j < l - 1 && j > 2 && s[j - 1] == '~' &&
			      s[j - 2] == '.';
		}
		if (hit)
			ent[i].mark = 'D';
	}
}

/* cursor motion and search; returns 0 if k is not one of these */
static int motion_key(int k, int count, int page, int *pending)
{
	switch (k) {
	case 'n':
	case 14:
	case DOWN:
	case ' ':
		cur += count;
		if (cur >= n)
			cur = n ? n - 1 : 0;
		break;
	case 'p':
	case 16:
	case UP:
		cur -= count;
		if (cur < 0)
			cur = 0;
		break;
	case 22:
	case PGDN:
		cur += page;
		if (cur >= n)
			cur = n ? n - 1 : 0;
		break;
	case PGUP:
		cur -= page;
		if (cur < 0)
			cur = 0;
		break;
	case HOME:
		cur = 0;
		break;
	case END:
		cur = n ? n - 1 : 0;
		break;
	case '<':
		jump(-1, count, 0);
		break;
	case '>':
		jump(1, count, 0);
		break;
	case MPREV:
		jump(-1, count, 1);
		break;
	case MNEXT:
		jump(1, count, 1);
		break;
	case 12:
		top = cur - view / 2;
		if (top < 0)
			top = 0;
		out("\033[2J");
		break;
	case 19:
	case '/':
		*pending = isearch(1);
		break;
	case 18:
		*pending = isearch(-1);
		break;
	default:
		return 0;
	}
	return 1;
}

/* marking and flagging; returns 0 if k is not one of these */
static int mark_key(int k, int count)
{
	char a[PATH_MAX] = "";

	switch (k) {
	case MUNMARK:
		for (int i = 0; i < n; i++)
			ent[i].mark = ' ';
		break;
	case '#':
		flag('#');
		break;
	case 127:
	case 8:
		while (n && count--) {
			if (cur)
				cur--;
			ent[cur].mark = ' ';
			if (!cur)
				break;
		}
		break;
	case 'm':
	case 'd':
	case 'u':
		while (n && count--) {
			ent[cur].mark = k == 'm' ? '*' : k == 'd' ? 'D' : ' ';
			if (cur + 1 >= n)
				break;
			cur++;
		}
		break;
	case 'U':
		for (int i = 0; i < n; i++)
			ent[i].mark = ' ';
		break;
	case 't':
		for (int i = 0; i < n; i++)
			if (ent[i].mark != 'D')
				ent[i].mark = ent[i].mark == '*' ? ' ' : '*';
		break;
	case '~':
		for (int i = 0; i < n; i++) {
			size_t l = strlen(NAME(i));
			if (!S_ISDIR(ent[i].mode) && NAME(i)[l - 1] == '~')
				ent[i].mark = 'D';
		}
		break;
	case '*': {
		int t = readkey();
		if (t == 'c') {
			int from = readkey(), to = readkey();
			if (to >= 32 && to < 127)
				for (int i = 0; i < n; i++)
					if (ent[i].mark == from)
						ent[i].mark = to;
			break;
		}
		if (t == 's')
			for (int i = 0; i < n; i++)
				ent[i].mark = '*';
		if (t == '.' && ask("Mark extension: ", a, sizeof a)) {
			const char *x = *a == '.' ? a + 1 : a;
			size_t xl = strlen(x);
			for (int i = 0; i < n; i++) {
				size_t l = strlen(NAME(i));
				if (l > xl + 1 && NAME(i)[l - xl - 1] == '.' &&
				    !strcmp(NAME(i) + l - xl, x))
					ent[i].mark = '*';
			}
		}
		for (int i = 0; i < n; i++) {
			mode_t m = ent[i].mode;
			if (t == '*'   ? S_ISREG(m) && (m & 0111)
			    : t == '/' ? S_ISDIR(m)
				       : t == '@' && S_ISLNK(m))
				ent[i].mark = '*';
		}
		break;
	}
	case '.':
		flag('.');
		break;
	default:
		return 0;
	}
	return 1;
}

/* changing files; returns 0 if k is not one of these */
static int file_key(int k, int batch, long number)
{
	char a[PATH_MAX] = "";
	char b[PATH_MAX] = "";

	switch (k) {
	case 'x':
		if (marked('D')) {
			delete_files('D');
			refresh_other();
		} else {
			say("nothing flagged");
		}
		break;
	case 'D':
		delete_files('*');
		refresh_other();
		break;
	case 'C':
		transfer(0);
		refresh_other();
		break;
	case 'R':
		transfer(1);
		refresh_other();
		break;
	case 'r': { /* rr cut, rc copy */
		say("r-");
		draw();
		*msg = 0;
		int t = readkey();
		if (n && (t == 'r' || t == 'c'))
			cutfiles(t == 'c');
		break;
	}
	case 'z':
		paste();
		break;
	case 24: { /* C-x */
		say("C-x-");
		draw();
		*msg = 0;
		int t = readkey();
		if (t == 'd')
			jump_to();
		else if (t == 6)
			create(0, batch, number);
		else if (t == 17)
			wdired();
		else if (t == '2')
			dosplit();
		else if (t == 'o' && split)
			other();
		else if (t == '0')
			unsplit(!ap);
		else if (t == '1' && split)
			unsplit(ap);
		break;
	}
	case '+':
		create(1, batch, number);
		break;
	case 'S':
		if (n && ask_path("Symlink current file as: ", a)) {
			snprintf(b, sizeof b, "%s", cwd);
			if (push(b, NAME(cur)) < 0 || symlink(b, a))
				fail(a);
			else
				load();
		}
		break;
	case 'M':
		if (n && ask("Mode (octal): ", a, sizeof a)) {
			char *end;
			long m = strtol(a, &end, 8);
			if (*end || m < 0 || m > 07777) {
				say("bad mode");
				break;
			}
			for (int i = 0; i < n; i++)
				if (target(i, '*') && !S_ISLNK(ent[i].mode) &&
				    chmod(NAME(i), m))
					fail(NAME(i));
			load();
		}
		break;
	case 'Y':
		rellink();
		break;
	case 'T':
		if (n) {
			for (int i = 0; i < n; i++)
				if (target(i, '*') &&
				    utimensat(AT_FDCWD, NAME(i), NULL,
					      AT_SYMLINK_NOFOLLOW))
					fail(NAME(i));
			load();
			refresh_other();
		}
		break;
	default:
		return 0;
	}
	return 1;
}

/* external programs; returns 0 if k is not one of these */
static int tool_key(int k)
{
	char a[PATH_MAX] = "";

	switch (k) {
	case 'v':
		if (n && S_ISDIR(ent[cur].mode))
			go(NAME(cur));
		else if (n)
			run("${PAGER:-less} \"./$1\"", 0, 0);
		break;
	case 'y':
		filetype();
		break;
	case '!':
		if (n && ask("Shell command on files: ", a, sizeof a - 8)) {
			if (!strchr(a, '$'))
				strcat(a, " \"$@\"");
			run(a, 1, 1);
		}
		break;
	case '=':
		tool("Diff with: ",
		     "diff -u -- \"$1\" \"$A\" 2>&1 | ${PAGER:-less}", 0, 1);
		break;
	case 'A':
		tool("Grep for: ",
		     "grep -rn -e \"$A\" -- \"$@\" 2>&1 | "
		     "${PAGER:-less}",
		     0, 0);
		break;
	case 'O':
		tool("New owner: ", "chown -h -- \"$A\" \"$@\"", 2, 0);
		break;
	case 'G':
		tool("New group: ", "chgrp -h -- \"$A\" \"$@\"", 2, 0);
		break;
	case 'H':
		tool("Hard link to: ", "ln -- \"$@\" \"$A\"", 2, 1);
		break;
	case '&':
		tool("Background command: ",
		     "case $A in *'$'*) c=$A;; *) c=\"$A "
		     "\\\"\\$@\\\"\";; esac; sh -c \"$c\" sh \"$@\" "
		     "</dev/null >>\"$HOME/.tdired.log\" 2>&1 &",
		     2, 0);
		break;
	case 'Z':
		if (n && yes("%s (y/n)", "Compress or uncompress?")) {
			run("for f; do case $f in -*) f=./$f;; esac; case $f "
			    "in "
			    "*.zip|*.ZIP|*.jar|*.apk) unzip -n \"$f\";; "
			    "*.tar) tar -xkf \"$f\";; "
			    "*.tar.gz|*.tgz) tar -xzkf \"$f\";; "
			    "*.tar.bz2|*.tbz2) tar -xjkf \"$f\";; "
			    "*.tar.xz|*.txz) tar -xJkf \"$f\";; "
			    "*.gz) gunzip \"$f\";; *.bz2) bunzip2 \"$f\";; "
			    "*.xz) unxz \"$f\";; *.zst) unzstd \"$f\";; "
			    "*.7z) 7z x \"$f\";; "
			    "*) if [ ! -d \"$f\" ]; then gzip \"$f\"; "
			    "elif [ -e \"$f.tar.gz\" ]; then "
			    "echo \"$f.tar.gz exists\"; false; "
			    "else tar -czf \"$f.tar.gz\" \"$f\"; fi;; "
			    "esac || e=1; done; [ -z \"$e\" ]",
			    1, 2);
			refresh_other();
		}
		break;
	case 'P':
		if (n && yes("%s (y/n)", "Print with lpr?"))
			run("lpr -- \"$@\"", 1, 2);
		break;
	default:
		return 0;
	}
	return 1;
}

/* what is listed and visited; returns 0 if k is not one of these */
static int view_key(int k, int count)
{
	char a[PATH_MAX] = "";

	switch (k) {
	case 'k':
		omit(count);
		break;
	case 'o': {
		struct stat st;
		if (!n || stat(NAME(cur), &st))
			break;
		if (!S_ISDIR(st.st_mode)) {
			visit();
			break;
		}
		snprintf(a, sizeof a, "%s", cwd);
		push(a, NAME(cur));
		dosplit();
		other();
		go(a);
		break;
	}
	case '\r':
	case 'f':
	case 'e':
	case RIGHT:
		visit();
		break;
	case '^':
	case LEFT:
		up();
		break;
	case 's':
		sortby = (sortby + 1) % 3;
		load();
		say("sort: %s", sortby == 0   ? "name"
				: sortby == 1 ? "time"
					      : "size");
		break;
	case '%':
		say("%%-");
		draw();
		*msg = 0;
		regexop(readkey());
		break;
	case MOMIT:
		hidden = !hidden;
		load();
		break;
	case '(':
		bare = !bare;
		break;
	case 'g':
		load();
		break;
	case '?':
	case 'h':
		help();
		break;
	default:
		return 0;
	}
	return 1;
}

void command(int k, int count, int page, int batch, long number, int *pending)
{
	if (motion_key(k, count, page, pending) || mark_key(k, count))
		return;
	if (file_key(k, batch, number) || tool_key(k))
		return;
	view_key(k, count);
}
