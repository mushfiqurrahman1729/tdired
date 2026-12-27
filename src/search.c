// SPDX-License-Identifier: GPL-3.0-or-later
/* Copyright (C) 2026 Mushfiqur Rahman */
/* search.c - incremental search */
#include "tdired.h"

static int match(const char *q, int from, int dir)
{
	for (int k = 0; k < n; k++) {
		int i = ((from + dir * k) % n + n) % n;
		if (strstr(NAME(i), q))
			return i;
	}
	return -1;
}

/* returns the key that ended the search so it can act as a command */
int isearch(int dir)
{
	static char last[NAME_MAX + 1];
	char q[NAME_MAX + 1] = "";
	int start = cur, from = cur, found = 1;
	size_t l = 0;
	for (;;) {
		say("%sI-search%s: %s", found ? "" : "Failing ",
		    dir < 0 ? " backward" : "", q);
		draw();
		int k = readkey();
		if (!k)
			continue;
		if (k == 7) {
			cur = start;
			*msg = 0;
			return 0;
		}
		if (k == 19 || k == 18) {
			dir = k == 19 ? 1 : -1;
			if (!l) {
				strcpy(q, last);
				l = strlen(q);
			} else
				from = cur + dir;
		} else if (k == 127 || k == 8) {
			while (l && (q[--l] & 0xC0) == 0x80)
				;
			q[l] = 0;
			from = start;
		} else if (k >= 32 && k < 256 && k != 127) {
			if (l < NAME_MAX)
				q[l++] = k, q[l] = 0;
			from = cur;
		} else {
			if (l)
				strcpy(last, q);
			*msg = 0;
			return k == '\r' || k == 27 ? 0 : k;
		}
		int i = l && n ? match(q, from, dir) : -1;
		found = !l || i >= 0;
		if (i >= 0)
			cur = i;
		else if (!l)
			cur = start;
	}
}
