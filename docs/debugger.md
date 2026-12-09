# The `b8emu` debugger

```
b8emu --debug prog.bin [--sym FILE] [--dbg FILE] [--source-dir DIR] [--input FILE] [--commands FILE]
      [--base 0xNNNN] [--root DIR] [--time SECONDS] [--clock HZ | --realtime] [--max-steps N]
```

`--debug` runs the image under a debugger instead of straight through. The image is loaded and reset
as without it (`--base`, `--root`, `--time` and `--max-steps` mean what they always mean); `--trace` does not go
with `--debug`. Under `--clock HZ` or `--realtime` every run command — `continue`, `finish`, `next`,
`nexti`, and `step` by line — runs at that clock, paced from where the command starts, so the time
spent at the prompt is not owed; `stepi`, and `step` without line information, run unpaced. The debugger is the `emu` library's `Debugger`, driven by command lines with its
answers written to a writer; `b8emu` only feeds it lines.

It works **by source line** when the program has line information — a `.dbg` file, which a `b8cc -g`
link writes (§ Source lines) — and **by instruction** when it has none, exactly as it did before line
information existed.

## Symbols

The symbols come from `--sym FILE`, or else from the `.sym` beside the image — `prog.bin` gives
`prog.sym`, and a name without `.bin` has `.sym` added — which `b8ld` and `b8cc` write
(`object-format.md` § Outputs). A `--sym` file that cannot be read or a `.sym` that is malformed is an
error (status 2); with no `.sym` beside the image the debugger says so and works with addresses alone.

An address is shown as `0x0216 <count+4>`: the nearest symbol at or below it and the distance in
bytes. Among several symbols at one address a plain name is preferred to a local label's qualified
name (`copy.loop`), and that to a reserved `__` name. With no symbol at or below, the address is bare.

## Source lines

The line information comes from `--dbg FILE`, or else from the `.dbg` beside the image (`prog.bin`
gives `prog.dbg`), read by `obj`'s `parse_dbg` (`object-format.md` § The `.dbg` file). The startup line
says what was loaded:

```
b8emu: debugging prog.bin; 61 symbols from prog.sym; line information from prog.dbg (2 files, 3 functions, 14 lines)
```

- With **no `.dbg` beside the image** nothing is said and the session is the instruction-level one,
  startup line included.
- A **`.dbg` beside the image that cannot be read or parsed** is named on stderr with the reader's
  message — `b8emu: prog.dbg: line 2: 'line 0041 1 3' names file 1, which no earlier line gives;
  debugging by instruction` — and the session goes on by instruction.
- A **`--dbg` file that cannot be read or parsed is an error** (status 2), as a `--sym` file is: it was
  asked for by name.
- A `.dbg` with no line entries is said to have none, and the session is by instruction.

**A place** is shown as `fact (main.c:7)`: the function whose range holds the address and the line of
the statement it is in, each file named as the `.dbg` names it. An address in no function has no line
when the line entry below it is in one — it is past that function, in code linked without line
information, such as a C library built without `-g` — though `.dbg`'s own reading
(`DebugTable.line_at`) would give it that entry's.

**A source file is looked for**, the first time it is wanted, in order:

1. beside the `.dbg` file — under its name when that is relative, then under its last component;
2. at its name as given (relative to the current directory when relative);
3. under `--source-dir DIR` — under its name when relative, then under its last component.

The first that reads is used for the rest of the session. A file found nowhere is shown without text:
a stop prints its place alone, and `list` and `info source` say where it was looked for. A line past
the file's end (a source edited since the build) has no text either.

## Input and output

The debugger's commands are read from stdin, one per line, after those of `--commands FILE` (a `quit`
in the file ends the session there). The end of the input quits, as `quit` does. When stdin is a
terminal each command is prompted for with `(b8) `; otherwise each is echoed after the prompt, so the
output reads as a transcript.

The program's console input, fd 0 for the `read` system call, is the `--input` file, or is at its
end when there is none; fd 0 is never a terminal to the program. Its fd 1 output goes to stdout,
interleaved with the debugger's in the order it happens, and its fd 2 output to stderr. Every answer
of the debugger, its errors included (`error: …`), goes to stdout.

`b8emu --debug` exits with the program's status once the program has ended — the low byte of its
`exit` status, 134 for `abort`, 3 for a TRAP naming no system call — and 0 when the session is quit
before then.

## Commands

| Command | Short | What it does |
| --- | --- | --- |
| `break LOC` | `b` | stop before the instruction at LOC — at every statement of LOC's line |
| `watch LOC [LEN]` | | stop after an instruction writes any of the LEN bytes (1) from LOC |
| `delete [N]` | `d` | delete breakpoint or watchpoint N, or every one |
| `info break` | `i b` | list the breakpoints and watchpoints with their places and hit counts |
| `info line [LOC]` | | where the code of LOC's line (PC's) starts and ends |
| `info source` | | the line information, the current source file and where it was read |
| `continue` | `c` | run until something stops the program |
| `step [N]` | `s` | run N source lines (1), into calls with line information; without it, `stepi` |
| `next [N]` | `n` | run N source lines (1), over calls; without line information, `nexti` |
| `stepi [N]` | `si` | run N steps (1): instructions, or interrupt entries |
| `nexti [N]` | `ni` | as `stepi`, but a CALL or interrupt entry runs until it returns |
| `finish` | `fin` | run until the current call returns, then show D and where it returned to |
| `bt` | | PC and each open call's return address, innermost first, with their places |
| `list [LOC]` | `l` | ten source lines around LOC; without it, the next ten, or around PC after a stop |
| `regs` | `r` | A, B, D, X, Y, SP, PC, and F with each flag by name, H (the half carry) among them |
| `set REG VALUE` | | set A, B, D, X, Y, SP, PC or F (any case); VALUE a number or a LOC |
| `x LOC [LEN]` | | dump LEN bytes (16) from LOC, 16 a row, in hex and ASCII |
| `print LOC` | `p` | LOC's address, its first 8 bytes and its first word |
| `disas [LOC [N]]` | | N instructions (8) from LOC, or around PC, each statement headed `; file:line` |
| `help` | `h` | the command table |
| `quit` | `q` | leave the debugger |

**LOC** is one of:

| Form | Names |
| --- | --- |
| `0xNNNN` | the address |
| `symbol`, `symbol+offset` | the symbol's address, plus the offset in decimal or `0x` hex |
| `FILE:LINE` | the statements of line LINE of FILE, matched by its full name or its last component |
| `LINE` | the statements of line LINE of the current file |

**A bare decimal number is a line**, in the current file: the file of the last stop with a line, or
of the last `list`, and before either `main`'s. (It was once refused, an address being written
`0xNNNN`; nothing used the refusal.) Without line information a bare number is refused: `'512' is a
line number, and no line information is loaded`. A count or a VALUE is decimal or `0x` hex.

**A line names every address `addresses_of` gives it** — a `for` line has its first clause, its test
and its third clause. `break` sets a breakpoint on each, one number for all (`breakpoint 1 at
main.c:14, 4 locations: 0x0067 <main+1>, …`), and any of them stops it; the other commands take the
first. **A line with no code** — a blank line, a declaration without an initializer, a statement the
peephole pass left without an instruction of its own (`cc.md` § Debug information) — moves to the
next line of the file with some, and the command says so first: `main.c:18 has no code; using
main.c:19`. A FILE two files share the last component of is refused, naming both; the full name
chooses.

Location errors are exact: `bad address '0x10000': past 0xFFFF`, `no symbol 'nowhere'`, `bad line in
'main.c:0': lines count from 1`, `bad line in 'main.c:65536': past 65535`, `no file 'nowhere.c' in the
line information`, `'x.h' names 2 files: a/x.h, b/x.h`, `no code at or after main.c:99`, `'7' is a line
number, and there is no current source file; write FILE:LINE`.

**An empty line repeats the previous command when it was a `step`, `next`, `stepi` or `nexti`**, with
its count, and **a `list`** as `list` with no location, going on; otherwise it does nothing. A command
the debugger does not know, or one given the wrong arguments, is an error message, and the session
goes on.

Breakpoints and watchpoints share one numbering, from 1. A breakpoint at an address a breakpoint
already has is refused, for any of a line's addresses.

## Stops

Every stop prints its reason on one line; with line information, PC's place and the line's text
(when the file is found); then the instruction at PC, marked `=>`, as `disas` shows it:

```
breakpoint 1
fact (main.c:9)
9	    return n * fact(n - 1);
=> 0x0056 <fact.L3+0>  LD X, [SP+2]
```

Where PC has no line — the start-up code, a library function built without `-g` — the place and text
lines are left out, as they are in every stop without line information:

```
breakpoint 1
=> 0x0018 <inner+0>  LD A, [0x0021]
```

| Reason | When |
| --- | --- |
| `entry` | the session opens, before the first instruction |
| `breakpoint N` | PC reached breakpoint N |
| `watchpoint N: LOC written by …, now BYTES` | a step wrote the watched bytes; PC is after the writer |
| `step`, `next` | the count ran out |
| `finish: returned, D = 0xNNNN` | the current call returned; the place is where it returned to |
| `exited with status S` | the program called `exit`; S is the low byte `b8emu` exits with |
| `aborted by the TRAP at LOC` | the program called `abort` |
| `the TRAP at LOC names service K, …` | a TRAP named no system call |
| `halted: HLT with interrupts off` | HLT with I clear: nothing can wake it |
| `halted: HLT waits for an interrupt, …` | HLT with I set; the emulator raises no IRQ |
| `step limit N reached` | `--max-steps` steps have run |

**After `exit`, `abort` or a TRAP naming no system call the program has ended**: the stop says so,
and the debugger takes only `quit`, `regs` and `x`. A HLT stop and the step limit are not ends: a
further run command stops there again, and `set pc` (which also takes the machine out of HLT) moves on.

**A breakpoint stops the program before its instruction executes.** Resuming — `continue`, `step`,
`next`, `nexti`, `finish` — never stops at the breakpoint PC already stands on, except the session's
first run command: the program stands at its entry with nothing having stopped it there, so a
breakpoint on the entry point stops such a command at once, before anything runs. `stepi` stops after
its count even where a breakpoint is; every other run command stops at any breakpoint it reaches on
the way, inside the calls it runs over included. A step that ends where a breakpoint is reports the
step.

**A watchpoint sees every byte the machine writes**: a store, a PUSH, CALL's return address, an
interrupt entry's pushes (`written by the interrupt entry`), and the bytes a system call stores — a
`read` into a buffer fires a watchpoint over the buffer at its TRAP, showing what was read. A `read`
at the end of the input stores nothing and fires nothing. Loading the image is not a write.

A TRAP is listed with its service byte, `TRAP  ; service 3, write`, and steps as one instruction
with the system call done. A CALL or JMP to a symbol, and every branch, name where they go. `disas`
with no location starts up to three instructions before PC, decoded from the start of PC's symbol
when that is within 64 bytes and the decoding lands on PC, and otherwise at PC. With line
information an instruction at which a statement begins is headed by its line, as `b8objdump` heads
it:

```
; main.c:7
   0x004A <fact+0>  LD D, [SP+2]
```

## Calls: the open frames

The debugger keeps the **open frames**: for each CALL and interrupt entry not yet returned from, the
SP just after it and the address it returns to, recorded as it steps from reset. A RET or RETI closes
the frame whose SP it pops from, and with it any deeper frames a `longjmp` abandoned. `nexti` over a
step that opens a frame runs until that frame closes; `finish` runs until the innermost open frame
closes, and is refused at the top level, where no frame is open. A RET that closes no open frame (a
computed jump through the stack) changes nothing.

**`bt` prints those frames**, not an unwinding of the stack. The ABI makes the stack unwalkable:
there is no frame pointer (`abi.md` § Stack and frames — Y is a callee-saved register, not a frame
link), each function addresses its locals at SP offsets the compiler tracks, and nothing in the image
records a function's frame size, so a return address cannot be found from SP or Y. The debugger
instead watched every call open, so it lists them:

```
#0  0x004A <fact+0>  fact (main.c:7)
#1  0x005D <fact.L3+7>  fact (main.c:9)
#2  0x0095 <main.L7+16>  main (main.c:15)
#3  0x003F <_start.main+3>
```

Line 0 is PC; each further line is a frame's return address, with the place of the call — the
instruction before the return address, so a call that ends its statement is shown on its own line —
and an interrupted frame marked `[interrupted]`, its place the instruction the interrupt came in
before. Without line information the places are left out. It shows calls, not their arguments or
locals, and it is only as good as the watching: a `set pc` or `set sp` that leaves a call behind, or
code that switches stacks, leaves frames the debugger cannot know are gone.

## Stepping by line

With line information `step` and `next` run until a **line step** ends, N times:

- **At the depth it began**, at the start of a line entry of another line. Entries of the same line
  do not end it, so a loop written on one line — `for (i = 1; i <= 3; i++) total += i;` — runs to its
  end, and a `for` line's test and third clause, at the top and bottom of the loop, are one line. A
  jump into the middle of a statement does not end it either; the step ends at the next statement
  begun.
- **Inside a call the line made**, `step` ends at the first line entry it reaches — the called
  function's first statement when it has line information. A function without it (a C library built
  without `-g`) is run through, and a function with line information it calls back is stopped in.
  `next` runs every call to its return, recursion included: the depth is the debugger's own frame
  count, so a recursive call's run of the same lines is a deeper depth and never ends the step.
- **When the frame it began in closes** — a return, or a `longjmp` out of it — it ends in the caller,
  in the middle of the statement that made the call (`finish` too), when the caller has line
  information; when it has none (the start-up code `main` returns to) the step goes on from there as
  though begun there.
- **Begun where there is no line information** (the entry, a library function), the step ends at the
  first line entry reached at any depth, or in a caller with line information once the frame closes:
  `next` from the entry ends at `main`'s first line.

At `-O1` a statement can have no line entry (`cc.md` § Debug information): the peephole pass took its
instructions, or they begin a line entry of a later statement. Such a statement is never a line
step's end, and a breakpoint on its line moves to the next line with code. `main`'s closing `}` has
two entries, its implicit 0 and the way out every `return` jumps to, so a step from a `return` ends
at the `}`. A `longjmp` from a call `next` runs over ends that call's frame and the deeper ones; the
step then ends at the first statement begun after `setjmp` returns the second time.

## Listing

`list LOC` prints ten lines of the file — from five before LOC's line, or from line 1 — and `list`
alone the ten after the last listed; right after a stop, `list` alone lists around PC's line, and
before any stop with a line, around `main`'s. PC's line is marked `=>`:

```
   1	static int twice(int x) {
=> 2	    return x + x;
   3	}
```

A listing stops at the file's end; one starting past it is an error, `line 20 is past the end of
main.c (19 lines)`. `info line LOC` says where each statement of LOC's line starts and ends (`main.c:7
starts at 0x004A <fact+0> and ends at 0x0052 <fact+8>`), or, for an address, the statement it is in;
`info source` gives the `.dbg` and its counts, the current source file, and where it was read from
or looked for.
