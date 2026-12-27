// SPDX-License-Identifier: GPL-3.0-or-later
/* Copyright (C) 2026 Mushfiqur Rahman */
/* options.c - command line flags, table sizes and self-removal */
#include "tdired.h"

#define LIMIT_MIN 100
#define LIMIT_MAX 1000000
#define USAGE                                                                  \
	"usage: td [--limit N] [directory]\n"                                  \
	"       td --uninstall\n"

int maxe = 24576;
size_t poolsize;

/* delete the running binary, and the "td" link beside it */
static int uninstall(void)
{
	char exe[PATH_MAX], td[PATH_MAX], to[16], yn[8];
	ssize_t l = readlink("/proc/self/exe", exe, sizeof exe - 1);
	char *name;

	if (l < 0) {
		perror("/proc/self/exe");
		return 1;
	}
	exe[l] = 0;
	name = strrchr(exe, '/');
	if (!name || strcmp(name + 1, "tdired")) {
		fprintf(stderr, "%s is not an installed tdired\n", exe);
		return 1;
	}
	printf("Remove %s? (y/n) ", exe);
	fflush(stdout);
	if (!fgets(yn, sizeof yn, stdin) || (*yn != 'y' && *yn != 'Y')) {
		puts("cancelled");
		return 0;
	}
	if (unlink(exe)) {
		perror(exe);
		if (errno == EACCES || errno == EPERM)
			fputs("try: sudo td --uninstall (or doas)\n", stderr);
		return 1;
	}
	snprintf(td, sizeof td, "%.*s/td", (int)(name - exe), exe);
	l = readlink(td, to, sizeof to - 1);
	if (l > 0) {
		to[l] = 0;
		if (!strcmp(to, "tdired") && unlink(td))
			perror(td);
	}
	puts("removed; the source in ~/.local/src/tdired is kept");
	return 0;
}

static void tables(void)
{
	poolsize = (size_t)maxe * 16;
	if (poolsize < 64 * 1024)
		poolsize = 64 * 1024;
	/* pages that are never written cost no RAM */
	arena = calloc(maxe, sizeof *arena);
	pool = calloc(1, poolsize);
	runav = calloc(maxe + 5, sizeof *runav);
	if (!arena || !pool || !runav) {
		fputs("tdired: not enough memory for that limit\n", stderr);
		exit(1);
	}
}

/* handle the flags; returns the directory argument, or NULL */
const char *options(int argc, char **argv)
{
	const char *dir = NULL;
	int flags = 1;

	for (int i = 1; i < argc; i++) {
		const char *a = argv[i];

		if (!flags || *a != '-') {
			dir = a;
		} else if (!strcmp(a, "--")) {
			flags = 0;
		} else if (!strcmp(a, "--uninstall")) {
			exit(uninstall());
		} else if (!strcmp(a, "--limit") && i + 1 < argc) {
			char *end;
			long v = strtol(argv[++i], &end, 10);

			if (*end || v < LIMIT_MIN || v > LIMIT_MAX) {
				fprintf(stderr, "--limit takes %d to %d\n",
					LIMIT_MIN, LIMIT_MAX);
				exit(2);
			}
			maxe = v;
		} else {
			int help = !strcmp(a, "--help");

			fputs(USAGE, help ? stdout : stderr);
			exit(help ? 0 : 2);
		}
	}
	tables();
	return dir;
}
