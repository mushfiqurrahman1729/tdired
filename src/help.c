// SPDX-License-Identifier: GPL-3.0-or-later
/* Copyright (C) 2026 Mushfiqur Rahman */
/* help.c - the scrollable help screen */
#include "tdired.h"

/* lines starting with a space are keys, the others are headings */
static const char *const text[] = {
	"tdired help     C-x is Ctrl+x, M-x is Alt+x",
	"",
	"MOVE",
	"  n  C-n  Down  SPC   next line",
	"  p  C-p  Up          previous line",
	"  C-v  PgDn           next page",
	"  M-v  PgUp           previous page",
	"  M-<  Home           first line",
	"  M->  End            last line",
	"  <  >                previous / next directory",
	"  M-{  M-}            previous / next marked file",
	"  ^  Left             parent directory",
	"  C-l                 center the cursor line",
	"  C-s  /              search forward",
	"  C-r                 search backward",
	"",
	"OPEN",
	"  RET  f  e  Right    enter directory or edit file",
	"  v                   view file",
	"  o                   open in the other window",
	"  y                   show file type",
	"",
	"MARK",
	"  m                   mark",
	"  u                   unmark",
	"  DEL                 unmark the line above",
	"  U  M-DEL            unmark all",
	"  t                   toggle marks",
	"  *s                  mark all",
	"  **                  mark executables",
	"  */                  mark directories",
	"  *@                  mark symlinks",
	"  *.                  mark by extension",
	"  *c                  change one mark to another",
	"",
	"DELETE",
	"  d                   flag for deletion",
	"  x                   delete flagged files",
	"  D                   delete marked or current file",
	"  ~                   flag backup files",
	"  #                   flag auto-save files",
	"  .                   flag numbered backups",
	"",
	"FILES",
	"  C                   copy",
	"  R                   rename or move",
	"  rc                  remember files to copy",
	"  rr                  remember files to move (cut)",
	"  z                   paste here",
	"  +                   make directory",
	"  C-x C-f             create or touch a file",
	"  C-u +               create many directories",
	"  C-u C-x C-f         create many files",
	"  S                   symbolic link",
	"  Y                   relative symbolic link",
	"  H                   hard link",
	"  M                   change mode",
	"  O                   change owner",
	"  G                   change group",
	"  T                   update time stamp",
	"  Z                   compress or uncompress",
	"  P                   print",
	"  C-x C-q             edit names in your editor",
	"",
	"REGEXP",
	"  %m                  mark matching",
	"  %d                  flag matching",
	"  %R                  rename",
	"  %C                  copy",
	"  %H                  hard link",
	"  %S                  symbolic link",
	"  %l  %u              lower / upper case names",
	"",
	"SHELL",
	"  !                   run a command on files",
	"  &                   run it in the background",
	"  =                   diff",
	"  A                   grep",
	"",
	"VIEW",
	"  g                   re-read the directory",
	"  s                   sort by name, time or size",
	"  (                   show or hide details",
	"  k                   hide lines from the list",
	"  M-o                 show or hide dot files",
	"",
	"WINDOWS",
	"  C-x d               jump to a directory or file",
	"  C-x 2               split",
	"  C-x o               other window",
	"  C-x 1               keep only this window",
	"  C-x 0               close this window",
	"",
	"AT A PROMPT",
	"  TAB                 complete a file name",
	"  M-p  M-n            history: older / newer",
	"  C-u                 erase what you typed",
	"  C-g  ESC            cancel",
	"",
	"OTHER",
	"  digits or C-u       repeat count, before a command",
	"  C-g                 cancel",
	"  ?  h                this help",
	"  q                   quit",
};

#define LINES ((int)(sizeof text / sizeof *text))

/* q, C-g, ESC, h or ? goes back */
void help(void)
{
	int at = 0;

	for (;;) {
		struct winsize w;

		if (!ioctl(1, TIOCGWINSZ, &w) && w.ws_row)
			rows = w.ws_row, cols = w.ws_col;
		int h = rows > 1 ? rows - 1 : 1;
		int last = LINES > h ? LINES - h : 0;

		if (at > last)
			at = last;
		if (at < 0)
			at = 0;
		out("\033[H\033[2J");
		for (int i = at; i < at + h && i < LINES; i++) {
			if (*text[i] != ' ')
				out("\033[1m");
			out(text[i]);
			out("\033[m\r\n");
		}
		char bar[80];

		snprintf(bar, sizeof bar,
			 "\033[%d;1H\033[7m %s  SPC/M-v page  q back \033[m",
			 rows,
			 !last	      ? "All"
			 : !at	      ? "Top"
			 : at == last ? "End"
				      : "More");
		out(bar);

		int k = readkey();

		if (k == 'q' || k == 7 || k == 27 || k == 'h' || k == '?')
			break;
		if (k == 'n' || k == 14 || k == DOWN || k == '\r')
			at++;
		else if (k == 'p' || k == 16 || k == UP)
			at--;
		else if (k == ' ' || k == 22 || k == PGDN)
			at += h;
		else if (k == PGUP || k == 127)
			at -= h;
		else if (k == HOME)
			at = 0;
		else if (k == END)
			at = last;
	}
	out("\033[H\033[2J");
}
