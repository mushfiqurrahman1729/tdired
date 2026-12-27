// SPDX-License-Identifier: GPL-3.0-or-later
/* Copyright (C) 2026 Mushfiqur Rahman */
/* term.c - terminal setup, keys and prompts */
#include "tdired.h"

int rows = 24, cols = 80, escaped;
struct termios orig;
char msg[512];

void out(const char *s)
{
	size_t l = strlen(s);
	while (l) {
		ssize_t w = write(1, s, l);
		if (w <= 0)
			return;
		s += w;
		l -= w;
	}
}

void cooked(void)
{
	out("\033[?7h\033[?25h\033[?1049l");
	tcsetattr(0, TCSAFLUSH, &orig);
}

void raw(void)
{
	struct termios t = orig;
	t.c_lflag &= ~(ICANON | ECHO | ISIG | IEXTEN);
	t.c_iflag &= ~(IXON | ICRNL);
	t.c_cc[VMIN] = 1;
	t.c_cc[VTIME] = 0;
	tcsetattr(0, TCSAFLUSH, &t);
	out("\033[?1049h\033[?25l\033[?7l");
}

void say(const char *f, ...)
{
	va_list a;
	va_start(a, f);
	vsnprintf(msg, sizeof msg, f, a);
	va_end(a);
}

void fail(const char *what)
{
	say("%s: %s", what, strerror(errno));
}

void onwinch(int s)
{
	(void)s;
}

int readkey(void)
{
	unsigned char c, q[8] = {0};
	ssize_t r = read(0, &c, 1);
	if (r < 0 && errno == EINTR)
		return 0;
	if (r <= 0) {
		cooked();
		exit(0);
	}
	if (c != 27)
		return c;
	struct pollfd p = {0, POLLIN, 0};
	if (poll(&p, 1, 50) <= 0 || read(0, q, 1) != 1)
		return 27;
	if (q[0] == 'p')
		return MPREV_HIST;
	if (q[0] == 'n')
		return MNEXT_HIST;
	if (q[0] == 'v')
		return PGUP;
	if (q[0] == 'o')
		return MOMIT;
	if (q[0] == '{')
		return MPREV;
	if (q[0] == '}')
		return MNEXT;
	if (q[0] == 127 || q[0] == 8)
		return MUNMARK;
	if (q[0] == '<')
		return HOME;
	if (q[0] == '>')
		return END;
	if (q[0] >= '0' && q[0] <= '9')
		return q[0]; /* M-digit */
	if (q[0] != '[' && q[0] != 'O')
		return 0;
	for (int i = 1; i < 7 && poll(&p, 1, 30) > 0 && read(0, q + i, 1) == 1;
	     i++)
		if (q[i] == '~' || (q[i] >= 'A' && q[i] <= 'Z'))
			break;
	switch (q[1]) {
	case 'A':
		return UP;
	case 'B':
		return DOWN;
	case 'C':
		return RIGHT;
	case 'D':
		return LEFT;
	case 'H':
	case '1':
		return HOME;
	case 'F':
	case '4':
		return END;
	case '5':
		return PGUP;
	case '6':
		return PGDN;
	}
	return 0;
}

int yes(const char *f, const char *s)
{
	char line[PATH_MAX + 100];
	int o = snprintf(line, sizeof line, "\033[%d;1H\033[K", rows);
	snprintf(line + o, sizeof line - o, f, s);
	out(line);
	return readkey() == 'y';
}
