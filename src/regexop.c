// SPDX-License-Identifier: GPL-3.0-or-later
/* Copyright (C) 2026 Mushfiqur Rahman */
/* regexop.c - regexp and case commands */
#include "tdired.h"

int add(char *o, size_t *l, const char *s, size_t k)
{
	if (*l + k >= PATH_MAX)
		return 0;
	memcpy(o + *l, s, k);
	o[ *l += k] = 0;
	return 1;
}

/* replace the matched part of name; \& is the match, \1..\9 are groups */
static int subst(char *o, const char *name, const regmatch_t *m, const char *to)
{
	size_t l = 0;
	o[0] = 0;
	int ok = add(o, &l, name, m[0].rm_so);
	for (; ok && *to; to++) {
		int g = -1;
		if (*to == '\\' && to[1]) {
			to++;
			if (*to == '&')
				g = 0;
			else if (*to >= '1' && *to <= '9')
				g = *to - '0';
		}
		if (g < 0)
			ok = add(o, &l, to, 1);
		else if (m[g].rm_so >= 0)
			ok = add(o, &l, name + m[g].rm_so,
				 m[g].rm_eo - m[g].rm_so);
	}
	return ok && add(o, &l, name + m[0].rm_eo, strlen(name + m[0].rm_eo));
}

/* op: m mark, d flag, R rename, C copy, H hard link, S symlink, l lower, u
 * upper */
void regexop(int op)
{
	char pat[PATH_MAX] = "", to[PATH_MAX] = "", out_[PATH_MAX],
	     q[2 * NAME_MAX + 64];
	int folding = op == 'l' || op == 'u', all = 0, done = 0, hits = 0;
	regex_t re;
	regmatch_t m[10];
	if (!n || !strchr("mdRCHSlu", op))
		return;
	if (!folding) {
		if (!ask("Regexp (POSIX extended): ", pat, sizeof pat))
			return;
		int e = regcomp(&re, pat, REG_EXTENDED);
		if (e) {
			regerror(e, &re, msg, sizeof msg);
			return;
		}
		if (op != 'm' && op != 'd' &&
		    !ask_path("Replace with: ", to) && escaped) {
			regfree(&re);
			return;
		}
		*msg = 0;
	}
	for (int i = 0; i < n; i++) {
		const char *name = NAME(i);
		if (op == 'm' || op == 'd') {
			if (!regexec(&re, name, 0, NULL, 0))
				ent[i].mark = op == 'm' ? '*' : 'D', hits++;
			continue;
		}
		if (!target(i, '*'))
			continue;
		if (folding) {
			snprintf(out_, sizeof out_, "%s", name);
			for (char *c = out_; *c; c++)
				if (op == 'l' && *c >= 'A' && *c <= 'Z')
					*c += 32;
				else if (op == 'u' && *c >= 'a' && *c <= 'z')
					*c -= 32;
		} else {
			if (regexec(&re, name, 10, m, 0))
				continue;
			if (!subst(out_, name, m, to)) {
				say("name too long: %s", name);
				break;
			}
		}
		if (!*out_ || !strcmp(out_, name))
			continue;
		if (!all) {
			snprintf(q, sizeof q, "%s -> %.*s", name, NAME_MAX,
				 out_);
			clean(msg, sizeof msg, q);
			snprintf(q, sizeof q, "%s", msg);
			*msg = 0;
			char line[sizeof q + 64];
			snprintf(line, sizeof line,
				 "\033[%d;1H\033[K%s ? (y/n/!/q)", rows, q);
			out(line);
			int k = readkey();
			if (k == 'q' || k == 7 || k == 27)
				break;
			if (k == '!')
				all = 1;
			else if (k != 'y')
				continue;
		}
		snprintf(src, sizeof src, "%s", name);
		snprintf(dst, sizeof dst, "%s", out_);
		if (op == 'R' || folding) {
			int r = move_one(1);
			if (r < 0)
				break;
			done += r;
		} else if (op == 'C') {
			int r = move_one(0);
			if (r < 0)
				break;
			done += r;
		} else {
			char full[PATH_MAX];
			snprintf(full, sizeof full, "%s", cwd);
			if (op == 'S' && push(full, name) < 0) {
				fail(name);
				break;
			}
			if (op == 'H' ? link(src, dst) : symlink(full, dst)) {
				fail(dst);
				break;
			}
			done++;
		}
	}
	if (!folding)
		regfree(&re);
	if (op == 'm' || op == 'd') {
		say("%d matched", hits);
		return;
	}
	if (!*msg)
		say("done %d", done);
	load();
	refresh_other();
}
