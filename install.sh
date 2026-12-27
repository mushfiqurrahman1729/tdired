#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Mushfiqur Rahman
# install.sh - build tdired for this machine and install it, with "td"
# usage: ./install.sh [uninstall]
# PREFIX=dir and CC=compiler override the defaults.
set -eu

die() {
	echo "install.sh: $*" >&2
	exit 1
}

cd "$(dirname "$0")"

# Termux sets PREFIX itself; elsewhere default to /usr/local
PREFIX=${PREFIX:-/usr/local}
BIN=$PREFIX/bin
CC=${CC:-cc}

# run a command, with root rights only if BIN needs them
as_root() {
	d=$BIN
	while [ ! -d "$d" ]; do
		d=$(dirname "$d")
	done
	if [ -w "$d" ]; then
		"$@"
	elif command -v doas >/dev/null 2>&1; then
		doas "$@"
	elif command -v sudo >/dev/null 2>&1; then
		sudo "$@"
	else
		die "cannot write to $BIN; run as root or set PREFIX"
	fi
}

# true if td is our own link
ours() {
	[ -L "$BIN/td" ] && [ "$(readlink "$BIN/td")" = tdired ]
}

case ${1:-} in
uninstall)
	if ours; then
		as_root rm -f "$BIN/td"
	fi
	as_root rm -f "$BIN/tdired"
	echo "removed tdired from $BIN"
	exit 0
	;;
'') ;;
*)
	die "usage: ./install.sh [uninstall]"
	;;
esac

if ! command -v make >/dev/null 2>&1 || ! command -v "$CC" >/dev/null 2>&1
then
	echo "a C compiler and make are needed; try:" >&2
	if command -v pkg >/dev/null 2>&1 && [ -n "${TERMUX_VERSION:-}" ]; then
		echo "  pkg install clang make" >&2
	elif command -v apk >/dev/null 2>&1; then
		echo "  apk add build-base" >&2
	elif command -v pacman >/dev/null 2>&1; then
		echo "  pacman -S gcc make" >&2
	elif command -v apt-get >/dev/null 2>&1; then
		echo "  apt-get install build-essential" >&2
	elif command -v dnf >/dev/null 2>&1; then
		echo "  dnf install gcc make" >&2
	fi
	exit 1
fi

# link statically if this system can, else dynamically
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
echo 'int main(void) { return 0; }' >"$tmp/t.c"
if "$CC" -static -o "$tmp/t" "$tmp/t.c" >/dev/null 2>&1; then
	ldflags='-s -static'
else
	ldflags='-s'
fi

echo "building for $(uname -m), LDFLAGS=$ldflags"
make clean >/dev/null
make CC="$CC" LDFLAGS="$ldflags"

as_root mkdir -p "$BIN"
as_root rm -f "$BIN/tdired"
as_root cp tdired "$BIN/tdired"
as_root chmod 755 "$BIN/tdired"

# keep a copy of the source in ~/.local/src/tdired; this folder is not touched
src=$HOME/.local/src/tdired
make clean >/dev/null
mkdir -p "$src/src"
if [ "$(cd "$src" && pwd -P)" = "$(pwd -P)" ]; then
	:
elif [ -e "$src/.git" ]; then
	echo "$src is a git checkout, so it was left alone"
else
	for f in src/*.c src/*.h Makefile install.sh README.md LICENSE \
		.clang-format; do
		if [ -f "$f" ]; then
			cp -p "$f" "$src/$f"
		fi
	done
	echo "copied the source to $src"
fi

if ours || { [ ! -e "$BIN/td" ] && ! command -v td >/dev/null 2>&1; }; then
	as_root ln -sf tdired "$BIN/td"
	echo "installed: run td (or tdired)"
else
	echo "installed tdired; another td exists, so it was left alone"
fi
