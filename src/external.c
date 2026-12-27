// SPDX-License-Identifier: GPL-3.0-or-later
/* Copyright (C) 2026 Mushfiqur Rahman */
/* external.c - viewers, editors and shell tools */
#include "tdired.h"

void filetype(void)
{
	int fd[2], s = 0;
	if (!n || pipe(fd))
		return;
	pid_t p = fork();
	if (!p) {
		dup2(fd[1], 1);
		dup2(fd[1], 2);
		close(fd[0]);
		close(fd[1]);
		execlp("file", "file", "--", NAME(cur), (char *)0);
		_exit(127);
	}
	close(fd[1]);
	ssize_t l = read(fd[0], msg, sizeof msg - 1);
	msg[l > 0 ? l : 0] = 0;
	msg[strcspn(msg, "\n")] = 0;
	close(fd[0]);
	if (p > 0)
		waitpid(p, &s, 0);
	if (p > 0 && !(WIFEXITED(s) && WEXITSTATUS(s) == 127))
		return;
	/* no file(1): a small built-in guess */
	mode_t m = ent[cur].mode;
	const char *t = "special file";
	if (S_ISDIR(m))
		t = "directory";
	else if (S_ISLNK(m))
		t = "symbolic link";
	else if (S_ISREG(m)) {
		unsigned char b[512];
		int f = open(NAME(cur), O_RDONLY);
		ssize_t r = f < 0 ? -1 : read(f, b, sizeof b);
		if (f >= 0)
			close(f);
		t = r < 0				? "unreadable"
		    : !r				? "empty"
		    : r > 3 && !memcmp(b, "\177ELF", 4) ? "ELF binary"
		    : r > 1 && !memcmp(b, "#!", 2)	? "script"
		    : memchr(b, 0, r)			? "data"
							: "text";
	}
	say("%s: %s", NAME(cur), t);
}

char **runav;

void run(const char *cmd, int all, int pause)
{
	char **av = runav;
	int a = 0;
	av[a++] = "sh";
	av[a++] = "-c";
	av[a++] = (char *)cmd;
	av[a++] = "sh";
	for (int i = 0; i < n; i++)
		if (all ? target(i, '*') : i == cur)
			av[a++] = NAME(i);
	av[a] = NULL;
	cooked();
	signal(SIGINT, SIG_IGN);
	signal(SIGQUIT, SIG_IGN);
	pid_t p = fork();
	if (!p) {
		signal(SIGINT, SIG_DFL);
		signal(SIGQUIT, SIG_DFL);
		execv("/bin/sh", av);
		_exit(127);
	}
	int s = 0;
	if (p < 0)
		fail("fork");
	else
		while (waitpid(p, &s, 0) < 0 && errno == EINTR)
			;
	signal(SIGINT, SIG_DFL);
	signal(SIGQUIT, SIG_DFL);
	if (pause == 1 || (pause == 2 && s)) {
		out("\n[press Enter]");
		int c;
		do
			c = getchar();
		while (c != '\n' && c != EOF);
	}
	raw();
	if (!WIFEXITED(s) || WEXITSTATUS(s))
		say("exit status %d", WIFEXITED(s) ? WEXITSTATUS(s) : -1);
	if (pause != 3)
		load();
}

void visit(void)
{
	struct stat st;
	if (!n)
		return;
	if (stat(NAME(cur), &st))
		fail(NAME(cur));
	else if (S_ISDIR(st.st_mode))
		go(NAME(cur));
	else if (!S_ISREG(st.st_mode))
		say("not a regular file");
	else {
		const char *ed = getenv("VISUAL");
		if (!ed || !*ed)
			ed = getenv("EDITOR");
		if (!ed || !*ed)
			ed = "vi";
		char cmd[PATH_MAX];
		snprintf(cmd, sizeof cmd, "%s \"./$1\"", ed);
		run(cmd, 0, 0);
	}
}

/* user text reaches the shell only as "$A", never pasted into the command */
void tool(const char *prompt, const char *cmd, int pause, int path)
{
	char a[PATH_MAX] = "";
	if (!n || !(path ? ask_path(prompt, a) : ask(prompt, a, sizeof a)))
		return;
	setenv("A", a, 1);
	run(cmd, 1, pause);
	refresh_other();
}
