# bobbin-dev — Apple II C on a Raspberry Pi

Write C for the Apple II, compile it with cc65, and run it instantly in
bobbin — everything lives on the Pi. SSH in, edit a `.c` file, `make run`,
and you're watching 1979 on your laptop screen. No real Apple II hardware
required.

- [cc65](https://github.com/cc65/cc65) — the standard C cross-compiler for
  6502 machines, with first-class Apple II support (targets `apple2` and
  `apple2enh`).
- [bobbin](https://github.com/micahcowan/bobbin) — a terminal-driven Apple
  II emulator built for developers: line-oriented stdio interface, binaries
  that hot-reload, output straight to your terminal.

## Quick start

```
make run
```

builds `src/hello.c` and runs it. Expected output:

```
[Bobbin "simple" interactive mode.
 Ctrl-D at input to exit.
 Ctrl-C *TWICE* to enter debugger.]

]HELLO FROM THE APPLE II!
2 + 2 = 4
```

The `.-= !!! REPORT SUCCESS !!! =-.` line (on stderr) means the program
exited cleanly; bobbin's exit status is 0.

## Make targets

| command                        | does                                        |
|--------------------------------|---------------------------------------------|
| `make`                         | build every `src/*.c` into `bin/<target>/`  |
| `make run`                     | build + run `src/hello.c`                   |
| `make run PROG=foo`            | build + run `src/foo.c`                     |
| `make watch PROG=foo`          | build + run with auto-reload (below)        |
| `make tty PROG=foo`            | build + run on the full-screen (curses) interface — renders real screen memory, for programs that draw the screen directly (below) |
| `make debug`                   | enter a running bobbin's debugger (below)   |
| `make TARGET=apple2 run PROG=foo` | classic Apple ][+ target (uppercase only) |
| `make clean`                   | delete `bin/`                               |

## Writing a program

1. Create `src/foo.c` — ordinary C, compiled by cc65 for the 6502. The
   standard library (stdio, string, stdlib, conio, ...) is available, but
   there's no OS beyond the machine firmware: think "console program in
   1979 memory" — about 35 KB of code+data, no file access (see Quirks).
2. `make run PROG=foo`

Example `src/count.c`:

```c
#include <stdio.h>

int main(void)
{
    int i;
    for (i = 1; i <= 5; i++)
        printf("COUNT %d\n", i);
    return 0;
}
```

## The watch loop (hot reload)

```
# terminal 1
make watch PROG=hello

# terminal 2 — edit src/hello.c, then:
make PROG=hello
```

bobbin stats `bin/apple2enh/hello.bin` once a second; when your rebuild lands it
reboots the emulated machine and runs the new binary — no restart needed.
Stop the session with Ctrl-C twice, then `q`.

Note: after each auto-reboot the first line of the re-run can be swallowed
by bobbin's prompt-output suppression (Quirks #3). From the second line on,
everything displays.

## Entering the debugger

bobbin's debugger inspects the emulated machine mid-run: registers,
disassembly, single-stepping. The gesture is **Ctrl-C twice** in bobbin's
terminal — but typed ^C^C is racy: bobbin's input loop can reset its
interrupt counter between the two presses and lose the pair. `make debug`
scripts the reliable version — two SIGINTs ~50 ms apart — from a second
shell:

```
# terminal 1
make watch PROG=hello

# terminal 2
make debug              # or: make debug BPID=<pid>, if several bobbins are up
```

The debugger prompt (`>`) appears in terminal 1: `c` continues execution,
`q` quits bobbin, `r`/`w` warm-reset, `rr` cold-reset, `SPC` single-steps
(one instruction). bobbin's own README (`/usr/local/share/doc/bobbin/`)
has the full debugger command list.

## The two video interfaces

bobbin can show your program's output two ways, and the choice matters:

- **`run`/`watch` (`--simple`)** streams only what goes through the ROM's
  COUT1 character-output routine — i.e. everything `printf`/`putchar`/`puts`
  (stdio) print — as a terminal text flow. Writes straight to screen memory
  (conio's `cputs`, or poking `$0400` yourself) are **invisible** here.
- **`tty` (curses — bobbin's default interface)** renders the real 40x24
  text page inside your terminal. Everything on the emulated screen shows:
  stdio, conio, and direct screen-memory writes. Use it for programs that
  draw the screen: `make tty PROG=stars`.

Rule of thumb: printf-driven programs → `run`; screen-memory programs →
`tty`. Both need a real terminal (ssh is fine).

Sample programs in `src/`: `hello.c` (output), `prompt.c` (keyboard in —
`make run PROG=prompt`), `stars.c` (full-screen control — `make tty PROG=stars`).

## Targets

- `apple2enh` (default) — enhanced //e: 65C02, real lowercase. The
  comfortable choice for C.
- `apple2` — classic Apple ][+: 6502, no lowercase (text is displayed
  uppercased), 40 columns.

The Makefile maps each cc65 target to the matching bobbin machine
(`enhanced` / `plus`).

## What is installed on this Pi

| piece                | where                                                              | version             |
|----------------------|--------------------------------------------------------------------|---------------------|
| cc65 tools + libs    | `/usr/local/bin`, `/usr/local/share/cc65`                          | master @ `0264732` (reports V2.19) |
| cc65 source          | `~/src/github.com/cc65/cc65`                                       |                     |
| bobbin               | `/usr/local/bin/bobbin`, ROMs in `/usr/local/share/bobbin/roms`    | main @ `e331ff2`    |
| bobbin source        | `~/src/github.com/micahcowan/bobbin`                               |                     |
| ncurses-devel        | via xbps (6.6_1) — bobbin's optional full-screen interface         |                     |

## Setting this up from scratch (another Void Linux machine)

Neither tool is in Void's repos; both build from source in minutes.

```sh
# 1. prerequisites
sudo xbps-install -S base-devel ncurses-devel git

# 2. cc65
git clone https://github.com/cc65/cc65 ~/src/github.com/cc65/cc65
cd ~/src/github.com/cc65/cc65
make -j4 PREFIX=/usr/local          # NOTE: PREFIX at *build* time, not just install
sudo make install PREFIX=/usr/local
cl65 --version

# 3. bobbin
git clone https://github.com/micahcowan/bobbin ~/src/github.com/micahcowan/bobbin
cd ~/src/github.com/micahcowan/bobbin
autoreconf --install                # git checkouts only; release tarballs ship ./configure
./configure                         # needs the ncurses headers (--without-curses if you must)
make -j4
sudo make install
bobbin --version
```

**The cc65 PREFIX gotcha:** cc65 bakes the prefix into the binaries at
*compile* time — it's how `cl65` finds `stdio.h` and the target libraries.
If you build with a plain `make` and only pass `PREFIX=/usr/local` to
`make install`, the tools look in `/share/cc65` and die with
`Include file 'stdio.h' not found`. Pass `PREFIX` to both steps.

## Working over SSH

SSH into the Pi (on your LAN, or via a VPN/Tailscale overlay) and work
there: nano/vim on the Pi, or VS Code Remote-SSH. bobbin's `--simple`
interface is line-oriented, so it behaves well over ssh — your program's
output arrives as plain text.

bobbin also has a full-screen curses interface (its default when stdin is a
tty) that renders the real 40x24 Apple screen inside your terminal:

```sh
bobbin -m enhanced --delay-until INPUT --load bin/apple2enh/hello.bin \
       --load-at 803 --jump-to 803 --trap-success 0x03D0
```

## How it works

- `cl65 -t apple2enh -O --ld-args "-D__EXEHDR__=0"` compiles and links.
  Since cc65 2.17 the Apple II output is wrapped in an AppleSingle
  container by default; `-D__EXEHDR__=0` turns that off, producing the flat
  binary bobbin's `--load` wants. Programs link to start at **$803**, the
  cc65 default Apple II address.
- `bobbin --simple -m enhanced --delay-until INPUT --load bin/apple2enh/hello.bin
  --load-at 803 --jump-to 803` boots the emulated //e into AppleSoft,
  waits until the firmware reaches the keyboard-wait point (`INPUT` = the
  monitor's KEYIN at $FD1B, so the machine is fully initialized), loads the
  binary into RAM at $803, and jumps to it.
- **Exit:** when `main()` returns, the cc65 runtime jumps to `DOSWARM`
  ($03D0) — the DOS 3.3 warm-start entry. A diskless bobbin boot has no DOS
  there, and the CPU would wander through garbage RAM. So `make run` adds
  `--trap-success 0x03D0`: bobbin exits with status 0 the moment a finished
  program reaches $03D0.
- **Watch:** `make watch` can't trap (the trap would end the session), so
  instead a 3-byte stub sits at $03D0 — `6c fc ff` = `JMP ($FFFC)` — which
  sends a finished program back to the BASIC prompt and keeps bobbin alive.
  `--watch` reboots the machine with the new binary when the file changes.

## Quirks and limits

1. **~35 KB program limit.** The default cc65 Apple II layout puts
   code+data in $803–$95FF (Applesoft occupies the rest of the 64K).
   Bigger programs fail at link time with `Segment 'RODATA' overflows
   memory area 'MAIN'`. (Verified: a 30 KB program links and runs; 37 KB
   fails.) The language-card and ProDOS layouts go larger — not set up
   here.
2. **No lowercase on the `apple2` target.** The ][+ character generator
   lacks it; text displays uppercased. Use `apple2enh` for normal C output.
3. **First line can vanish when not on a terminal.** When bobbin's stdin
   isn't a tty (piped/redirected), or after a watch-mode auto-reboot, it
   suppresses output up to the first carriage return at each BASIC prompt —
   designed to avoid echoing the prompt when piping BASIC programs in.
   Interactive ssh sessions (the normal `make run`) show everything. If the
   first line matters in those modes, start the program with a throwaway
   `printf("\n");`.
4. **Exiting bobbin:** Ctrl-D at the prompt, or Ctrl-C twice, then `q` in
   the command interface.
5. **Crashes look like garbage.** A wild jump leaves the emulated CPU
   wandering through RAM and you'll see nonsense. Recover with Ctrl-C twice
   then `q`. To diagnose, add `--debug-on-brk` to the bobbin command or use
   the debugger (Ctrl-C twice while running — or `make debug` from another
   shell, see above).
6. **Text only.** bobbin has no graphics or sound yet — fine for console
   programs.

## Next steps (not built)

- **Disk images:** bobbin boots ProDOS/DOS 3.3 (`.po`/`.dsk` images ship in
  the bobbin source tree under `disk/`). With
  [AppleCommander](https://applecommander.github.io/) you can place binaries
  on an image — that unlocks file I/O and the larger ProDOS memory layout
  (loads at $2000, ~40 KB).
- **Real hardware:** the same flat binaries can be transferred to a real
  Apple II (serial cable, or ADTPro audio transfer).
- A Makefile target for the full-screen curses interface, if you want it
  wired in.

## Repo layout

```
bobbin-dev/
├── LICENSE         # MIT
├── Makefile        # build / run / watch / tty / debug / clean — comments are the docs
├── README.md
├── src/
│   ├── hello.c     # sample: output
│   ├── prompt.c    # sample: keyboard in (level 1)
│   └── stars.c     # sample: full-screen control (level 2)
└── bin/            # build output: bin/apple2enh/, bin/apple2/ (gitignored)
```

The repo lives at `git@github.com:0xAD/bobbin-dev.git` (branch `main`).

## License

MIT — see [LICENSE](LICENSE).