# tdired

A small file manager that runs in the terminal. You see your files as a list,
move with the arrow keys, and press one key to do something.

You do not need to know terminal commands to use it. Read "Stay safe" and
"Your first five minutes" before anything else.

## Screenshots

### Interface
![Interface](screenshots/interface.jpg)

### Bulk Editing (`wdired` mode)
Press `C-x C-q` to open `wdired` mode (like Emacs' `dired`).

![wdired mode](screenshots/wdired.jpg)

### Performance (10,000 directories & 10,000 `.c` files)
![Time to open 10000 directories and 10000 .c files](screenshots/startup-benchmark.jpg)

### Memory Usage
![Total RAM usage](screenshots/ram-usage.jpg)

## Stay safe

1. **There is no undo and no trash can.** A deleted file is gone for good.
2. **When it asks `(y/n)`, press `n` if you are not sure.** Only a small `y`
   means yes. Any other key means no.
3. **Lost or confused?** Hold `Ctrl` and press `g` to cancel. Then press `q`
   to quit. Quitting does not undo or delete anything.
4. **Small and capital letters do different things.** `d` only flags a file.
   `D` asks to delete it right away. Check that Caps Lock is off.
5. **Do not paste text into the file list.** Every pasted letter is treated as
   a key press.
6. **Never start it with `sudo` or `doas`.** That lets you damage the system.
7. **Practice in an empty folder first** (shown below).

## Install

This is for Linux, or Android with Termux. Open a terminal (on Android, open
Termux). Type each line, then press `Enter`.

If you cloned it with git, `cd` into that folder and skip to `sh install.sh`.

Go to the folder that holds `tdired.zip`. It is often `Downloads`:

    cd ~/Downloads

Unpack it and go inside:

    unzip tdired.zip
    cd tdired

Install:

    sh install.sh

If it asks for a password, type your login password and press `Enter`. Nothing
appears while you type it. That is normal. Do **not** type `sudo` in front of
the command; the script asks for that permission only when it needs it.

If it says `a C compiler and make are needed`, it also shows a command that
installs them. Run that command, then run `sh install.sh` again. That command
needs administrator rights: put `sudo ` (or `doas `) in front of it, except in
Termux.

When you see `installed`, you are done. Type `cd` and press `Enter` to go back
to your home folder.

## Where everything goes

| What | Where |
|---|---|
| The program | `/usr/local/bin/tdired` (Termux: `$PREFIX/bin/tdired`) |
| The short name `td` | a link next to the program |
| A copy of the source code | `~/.local/src/tdired` (the `.c` files are in `src/`) |

`~` means your home folder.

The installer **copies** the source there. The folder you installed from stays
as it is. (If `~/.local/src/tdired` is itself a git checkout, nothing is copied
over it.)

To read this README again:

    less ~/.local/src/tdired/README.md

Press `q` to close it.

## Your first five minutes

Make an empty practice folder and open it:

    mkdir ~/practice
    td ~/practice

If `td` does not work, type `tdired` instead.

Now try these, in order:

1. Press `+`, type `photos`, press `Enter`. You made a folder.
2. Press `Ctrl`+`x`, then `Ctrl`+`f`. Type `note.txt`, press `Enter`. You made
   an empty file.
3. Move up and down with the arrow keys.
4. Put the cursor on `photos` and press `Enter`. You are inside it.
5. Press the left arrow (or `^`) to go back out.
6. Put the cursor on `note.txt`. Press `C` (capital), type `copy.txt`, press
   `Enter`. You copied it.
7. Put the cursor on `copy.txt`. Press `d`. A `D` appears beside it. Nothing
   is deleted yet.
8. Press `x`, read the question, press `y`. Now it is deleted.
9. Press `h` to see all the keys. `Space` scrolls down, `q` comes back.
10. Press `q` to quit.

To open your real home folder, type `td ~`.

## Everyday keys

### Looking around (safe)

| Key | What it does |
|---|---|
| Up, Down | move the cursor |
| `Enter` or Right | open a folder, or **edit** a file |
| Left or `^` | go to the folder above |
| `v` | view a file without changing it (`q` closes the view) |
| `/` | search by name; press `Enter` when found |
| `Alt`+`o` | show or hide hidden files (names starting with `.`) |
| `s` | change the order: name, time, size |
| `(` | show or hide file details |
| `g` | reload the list |
| `Ctrl`+`x`, then `d` | jump to a folder or file you type |
| `h` or `?` | help (scroll with the arrows, `q` goes back) |
| `q` | quit |

Search is case sensitive: `Note` does not find `note`.

### Copy, move, rename, make

| Key | What it does |
|---|---|
| `C` | copy: type the new name or a folder |
| `R` | rename or move: type the new name or a folder |
| `rc`, then `z` | copy here: press `r` `c`, go to a folder, press `z` |
| `rr`, then `z` | move here: press `r` `r`, go to a folder, press `z` |
| `+` | make a folder |
| `Ctrl`+`x`, `Ctrl`+`f` | make an empty file |

While typing a name, `Tab` completes it, `Backspace` erases, and `Esc` or
`Ctrl`+`g` cancels.

Three things to watch:

- **`~` means your home folder**, as in `~/Documents`. `~name` for another
  user is not supported. For a file that is really named `~`, type `./~`.
- **A misspelled folder name becomes a new file name.** If you move `a.txt` to
  `Documnets`, the file is renamed to `Documnets`. Press `Tab` to avoid typos.
- **Copying a folder onto a folder of the same name merges them.** tdired asks
  first. After `y`, same-named files are replaced and the other files stay.
  Moving does this only to another disk; on the same disk it works only if the
  target folder is empty.

### Choosing several files

| Key | What it does |
|---|---|
| `m` | mark the file (a `*` appears) |
| `u` | unmark it |
| `U` | unmark everything |

If any file is marked, commands like `C`, `R` and `D` act on **all marked
files**, not on the one under the cursor. Some may be off the screen. Press
`U` first if you are not sure.

### Deleting

| Key | What it does |
|---|---|
| `d` | flag for deletion (a `D` appears) |
| `u` | remove the flag |
| `x` | delete all flagged files, after asking |
| `D` | delete the marked files, or this one, after asking |

Deleting a folder deletes everything inside it. Read the question before you
press `y`.

## If something goes wrong

**I pressed `Enter` on a file and now I am stuck in an editor.** It is probably
`vi`. Press `Esc`, type `:q!`, press `Enter`. This leaves without saving.

**Use your own editor.** Set `EDITOR` to whichever editor you like, in your
shell startup file (such as `~/.profile`), then log in again:

    export EDITOR=your-editor

For example `nvim`, `vim`, `nano`, or `"emacs -nw"`. If `VISUAL` is set, it is
used instead of `EDITOR`.

**The screen looks broken after a crash.** Type `reset` and press `Enter`, even
if you cannot see what you type.

**A file is missing from the list.** Its name may start with `.`; press
`Alt`+`o`. Or press `g` to reload.

**The top line says `(truncated)`.** The folder has too many files to show.
Start with a higher limit, for example `td --limit 100000 /that/folder`.

## Keys to leave alone at first

These are powerful and can change many files at once. Learn them later.

| Key | What it does |
|---|---|
| `!` and `&` | run any shell command on files |
| `%`, then another key | rename, copy or link by pattern |
| `Ctrl`+`x`, `Ctrl`+`q` | edit many names in a text editor |
| `M`, `O`, `G` | change permissions, owner, group |
| `Z` | compress or unpack (may replace the original file) |

## Uninstall

    td --uninstall

Press `y`, then `Enter`. If it says permission denied, run
`sudo td --uninstall` (or `doas td --uninstall`).

This also works:

    sh ~/.local/src/tdired/install.sh uninstall

Both remove the program and keep the source code. To remove the source code
too (check the line carefully, this cannot be undone):

    rm -r ~/.local/src/tdired

## Update or reinstall

Run `git pull` (or unpack the new zip), then run `sh install.sh` as before. If you had an
older version, you may see loose `.c` files beside `src/` in
`~/.local/src/tdired`. They are not used any more.

## For people who build by hand

    make          # build ./tdired
    make clean    # remove build files

Choose another install place or compiler like this:

    PREFIX=$HOME/.local CC=clang sh install.sh
    PREFIX=$HOME/.local sh install.sh uninstall

Use the same `PREFIX` to uninstall, and make sure `$PREFIX/bin` is in your
`PATH`.

Layout:

    tdired/
      README.md  install.sh  Makefile  LICENSE  .clang-format
      src/       all .c files and tdired.h

## License

GPL-3.0-or-later. Copyright (C) 2026 Mushfiqur Rahman. See `LICENSE`.
