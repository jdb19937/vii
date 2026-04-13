# VII — Vi Improved

A complete, self-contained text editor in pure C. No ncurses. No termcap. No dependencies whatsoever — just a C compiler and `make`. VII gives you everything you actually use in vi, in a single `.c` file that compiles in under a second on any POSIX system.

Every other "minimal vi" clone either depends on ncurses (dragging in thousands of lines of terminal abstraction you don't need) or implements so little of vi that you can't actually edit files with it. VII hits the sweet spot: real modal editing, real motion commands, real search, real undo — everything a working programmer reaches for a hundred times a day — in a binary small enough to fit on a floppy disk.

## What You Get

The commands your fingers already know:

- **Modal editing** — normal, insert, command-line, and search modes, exactly like vi
- **Full motion set** — `h`/`j`/`k`/`l`, `w`/`b`/`e`, `0`/`$`, `gg`/`G`, Ctrl-U/Ctrl-D, page up/down
- **Insert commands** — `i`, `a`, `A`, `I`, `o`, `O` — enter insert mode from anywhere, any way
- **Editing operations** — `x`, `dd`, `r`, `J`, undo with `u`
- **Search** — `/pattern`, then `n`/`N` to cycle through matches
- **Command line** — `:w`, `:q`, `:wq`, `:q!`, `:w filename`, jump to line with `:42`
- **Tab expansion** — tabs render at configurable width without corrupting the buffer
- **Status line** — filename, modification flag, current position, mode indicator

## Building

```bash
make -f Faceplica        # builds vii
make -f Faceplica purga  # clean
```

No `./configure`. No CMake. No pkg-config. One source file, one header, one binary.

## Usage

```bash
vii                     # open empty editor
vii myfile.c            # edit a file
```

Once inside, you're in normal mode. Press `i` to type, `Esc` to return to normal mode, `:wq` to save and quit. If you've used vi, you already know how to use VII.

## Why VII

The world has enough text editors with plugin systems, package managers, and configuration languages. Sometimes you just need to edit a file on a machine where nothing is installed. VII compiles anywhere a C99 compiler exists, produces a static binary with zero runtime dependencies, and implements exactly the vi feature set that matters — nothing more, nothing less.

Other minimal editors sacrifice usability for minimalism. VII doesn't. You get word motions, search with wrap-around, undo, line joining, proper tab handling, and a status bar that tells you where you are. It's not a toy — it's a tool.

## License

Free. Public domain. Use however you like.
