# bobbin-dev — Apple II C dev environment (cc65 + bobbin) on Raspberry Pi
#
#   make               build every program in src/ into bin/<target>/
#   make run           build + run one program:   make run PROG=hello
#   make watch         build + run with auto-reload (see README):
#                      edit src/, run `make` in another shell, bobbin
#                      reboots the emulated machine with the new binary
#   make tty           build + run on the full-screen (curses) interface —
#                      renders real screen memory, for programs that draw
#                      the screen directly (see README)
#   make debug         send ^C^C to a running bobbin from another shell —
#                      enters its debugger (see README: Entering the debugger)
#   make clean         delete build products
#
#   make TARGET=apple2 run        classic Apple ][+  (6502, UPPERCASE only)
#   make TARGET=apple2enh run     enhanced //e       (65C02, lowercase) [default]
#
# Binaries live in bin/<target>/ so switching TARGET always rebuilds —
# the two targets produce incompatible machine code.

TARGET ?= apple2enh
PROG   ?= hello
BPID   ?=
# BPID: for `make debug` — signal one specific bobbin process instead of
# every running one (e.g. make debug BPID=1234).

# cc65 target -> matching bobbin machine
ifeq ($(TARGET),apple2)
MACHINE := plus
else
MACHINE := enhanced
endif

BINDIR := bin/$(TARGET)

# -D__EXEHDR__=0: link a flat binary instead of cc65's default AppleSingle
# container — that's the raw format bobbin --load expects.
# Programs are linked to run at $803, cc65's default Apple II start address.
#
# The cc65 runtime ends with `jmp DOSWARM` ($03D0), the DOS 3.3 warm-start
# entry. A diskless bobbin boot has no DOS there, so `run` traps $03D0:
# bobbin exits with status 0 the moment a finished program reaches it.
CL65FLAGS := -t $(TARGET) -O --ld-args "-D__EXEHDR__=0"
LOADAT    := 803
EXITVEC   := 0x03D0

SRC := $(wildcard src/*.c)
BIN := $(SRC:src/%.c=$(BINDIR)/%.bin)

.PHONY: all run watch debug tty clean

all: $(BIN)

$(BINDIR):
	mkdir -p $@

$(BINDIR)/%.bin: src/%.c | $(BINDIR)
	cl65 $(CL65FLAGS) -o $@ $<

run: $(BINDIR)/$(PROG).bin
	bobbin --simple -m $(MACHINE) --delay-until INPUT \
	       --load $(BINDIR)/$(PROG).bin --load-at $(LOADAT) --jump-to $(LOADAT) \
	       --trap-success $(EXITVEC)

# Watch mode can't trap (the trap would end the session). Instead a 3-byte
# stub sits at $03D0 — JMP ($FFFC), which sends a finished program back to
# the emulated BASIC prompt — and --watch reboots the machine whenever the
# binary changes. Stop the session with Ctrl-C twice, then q.
watch: $(BINDIR)/$(PROG).bin $(BINDIR)/exitstub.bin
	bobbin --simple -m $(MACHINE) --delay-until INPUT --watch \
	       --load $(BINDIR)/$(PROG).bin --load-at $(LOADAT) --jump-to $(LOADAT) \
	       --load $(BINDIR)/exitstub.bin --load-at 3D0

$(BINDIR)/exitstub.bin: | $(BINDIR)
	printf '\154\374\377' > $@    # 6c fc ff = JMP ($FFFC)

# Full-screen (curses/tty) interface: bobbin renders the real text-page
# memory as a 40x24 screen inside your terminal, so programs that draw the
# screen directly (poke $0400+, stars.c) are visible. `run`/`watch` use the
# --simple interface, which only streams ROM COUT1 output (printf & friends)
# as a terminal text flow. Needs a real terminal — ssh is fine.
tty: $(BINDIR)/$(PROG).bin
	bobbin -m $(MACHINE) --delay-until INPUT \
	       --load $(BINDIR)/$(PROG).bin --load-at $(LOADAT) --jump-to $(LOADAT) \
	       --trap-success $(EXITVEC)

# Drop a running bobbin session into its debugger — the "Ctrl-C twice"
# gesture, scripted. bobbin's simple interface enters the debugger on two
# consecutive Ctrl-C's, but typed ^C^C is racy: bobbin's input loop can
# reset its interrupt counter between the two presses and the pair is lost.
# Two SIGINTs ~50ms apart are deterministic (the pause lets the first one
# get fully consumed before the second arrives).
#
# Run this from ANOTHER shell while `make run`/`make watch` is going; the
# debugger prompt (>) then appears in that terminal — c = continue, q = quit.
#   make debug            signal every running bobbin (the normal case: one)
#   make debug BPID=1234  signal one specific session
debug:
	@pids="$(BPID)"; \
	if [ -z "$$pids" ]; then pids=$$(pgrep -x bobbin); fi; \
	if [ -z "$$pids" ]; then \
		echo "make debug: no bobbin process found."; \
		echo "  start one first: make run PROG=hello  (or: make watch PROG=hello)"; \
		exit 1; \
	fi; \
	for p in $$pids; do \
		echo "make debug: sending ^C^C to bobbin (pid $$p)"; \
		kill -INT "$$p" || { echo "make debug: cannot signal pid $$p"; exit 1; }; \
		sleep 0.05; \
		kill -INT "$$p" || { echo "make debug: cannot signal pid $$p"; exit 1; }; \
	done; \
	echo "make debug: the debugger prompt (>) should appear in that terminal"

clean:
	rm -rf bin