# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Mushfiqur Rahman
CC ?= cc
CFLAGS ?= -Os -Wall -Wextra
LDFLAGS ?= -s

OBJ = src/main.o src/term.o src/dir.o src/draw.o src/search.o src/fileops.o \
      src/regexop.o src/create.o src/wdired.o src/external.o src/keys.o \
      src/minibuf.o src/options.o src/help.o

tdired: $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $(OBJ)

$(OBJ): src/tdired.h

# put each object next to its source file
.c.o:
	$(CC) $(CFLAGS) $(CPPFLAGS) -c -o $@ $<

clean:
	rm -f tdired $(OBJ)

.PHONY: clean
