// SPDX-License-Identifier: GPL-3.0-or-later
/* Copyright (C) 2026 Mushfiqur Rahman */
/* main.c - startup, main loop and prefix arguments */
#include "tdired.h"

int main(int argc, char **argv)
{
	const char *dir = options(argc, argv);

	if (tcgetattr(0, &orig)) {
		fputs("tdired: not a terminal\n", stderr);
		return 1;
	}
	if (dir && chdir(dir)) {
		perror(dir);
		return 1;
	}
	struct sigaction sa;
	memset(&sa, 0, sizeof sa);
	sa.sa_handler = onwinch;
	sigaction(SIGWINCH, &sa, NULL);
	raw();
	load();
	int pending = 0, arg = 0, has = 0, typed = 0;
	for (;;) {
		if (!pending)
			draw();
		int k = pending ? pending : readkey();
		pending = 0;
		if (!k)
			continue;
		*msg = 0;
		if (k >= '0' && k <= '9') { /* prefix argument, as in Dired */
			arg = (typed ? arg * 10 : 0) + k - '0';
			if (arg > maxe)
				arg = maxe;
			has = typed = 1;
			say("Arg: %d", arg);
			continue;
		}
		if (k == 21) {
			arg = has ? arg * 4 : 4;
			if (arg > maxe)
				arg = maxe;
			has = 1;
			typed = 0;
			say("Arg: %d", arg);
			continue;
		}
		if (k == 7) {
			arg = has = typed = 0;
			continue;
		}
		int count = has ? arg : 1, page = has ? arg : view;
		int batch = has;
		long number = typed ? arg : 0;
		arg = has = typed = 0;
		if (k == 'q')
			break;
		command(k, count, page, batch, number, &pending);
	}
	cooked();
	return 0;
}
