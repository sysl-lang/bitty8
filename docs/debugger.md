# The `b8emu` debugger

```
b8emu --debug prog.bin [--sym FILE] [--input FILE] [--commands FILE] [--base 0xNNNN] [--root DIR] [--max-steps N]
```

`--debug` runs the image under an instruction-level debugger instead of straight through. The image
is loaded and reset as without it (`--base`, `--root` and `--max-steps` mean what they always mean);
`--trace` does not go with `--debug`. The debugger is the `emu` library's `Debugger`, driven by
command lines with its answers written to a writer; `b8emu` only feeds it lines.

## Symbols

The symbols come from `--sym FILE`, or else from the `.sym` beside the image — `prog.bin` gives
`prog.sym`, and a name without `.bin` has `.sym` added — which `b8ld` and `b8cc` write
(`object-format.md` § Outputs). A `--sym` file that cannot be read or a `.sym` that is malformed is an
error (status 2); with no `.sym` beside the image the debugger says so and works with addresses alone.

An address is shown as `0x0216 <count+4>`: the nearest symbol at or below it and the distance in
bytes. Among several symbols at one address a plain name is preferred to a local label's qualified
name (`copy.loop`), and that to a reserved `__` name. With no symbol at or below, the address is bare.

There is **no source-level debugging**: the object format carries no line information, so a C program
is debugged at its instructions, its functions and globals by name.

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
| `break LOC` | `b` | stop before the instruction at LOC executes |
| `watch LOC [LEN]` | | stop after an instruction writes any of the LEN bytes (1) from LOC |
| `delete [N]` | `d` | delete breakpoint or watchpoint N, or every one |
| `info break` | `i b` | list the breakpoints and watchpoints with their hit counts |
| `continue` | `c` | run until something stops the program |
| `step [N]` | `s` | run N steps (1): instructions, or interrupt entries |
| `next [N]` | `n` | as `step`, but a CALL or interrupt entry runs until it returns |
| `finish` | `fin` | run until the current call returns, then show D |
| `regs` | `r` | A, B, D, X, Y, SP, PC, and F with each flag by name |
| `set REG VALUE` | | set A, B, D, X, Y, SP, PC or F (any case); VALUE a number or a LOC |
| `x LOC [LEN]` | | dump LEN bytes (16) from LOC, 16 a row, in hex and ASCII |
| `print LOC` | `p` | LOC's address, its first 8 bytes and its first word |
| `disas [LOC [N]]` | | N instructions (8) from LOC, or around PC |
| `help` | `h` | the command table |
| `quit` | `q` | leave the debugger |

LOC is an address `0xNNNN`, a symbol, or `symbol+offset` with the offset in decimal or `0x` hex. A
bare decimal number is not an address. A count or a VALUE is decimal or `0x` hex. **An empty line
repeats the previous command when it was a `step` or `next`**, with its count, and otherwise does
nothing. A command the debugger does not know, or one given the wrong arguments, is an error message,
and the session goes on.

Breakpoints and watchpoints share one numbering, from 1. A second breakpoint at an address is refused.

## Stops

Every stop prints its reason on one line, then the instruction at PC, marked `=>`, as `disas` shows
it:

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
| `finish: returned, D = 0xNNNN` | the current call returned |
| `exited with status S` | the program called `exit`; S is the low byte `b8emu` exits with |
| `aborted by the TRAP at LOC` | the program called `abort` |
| `the TRAP at LOC names service K, …` | a TRAP named no system call |
| `halted: HLT with interrupts off` | HLT with I clear: nothing can wake it |
| `halted: HLT waits for an interrupt, …` | HLT with I set; the emulator raises no IRQ |
| `step limit N reached` | `--max-steps` steps have run |

**After `exit`, `abort` or a TRAP naming no system call the program has ended**: the stop says so,
and the debugger takes only `quit`, `regs` and `x`. A HLT stop and the step limit are not ends: a
further run command stops there again, and `set pc` (which also takes the machine out of HLT) moves on.

**A breakpoint stops the program before its instruction executes.** Resuming — `continue`, `next`,
`finish` — never stops at the breakpoint PC already stands on, except the session's first run
command: the program stands at its entry with nothing having stopped it there, so a breakpoint on the
entry point stops `continue`, `next` or `finish` at once, before anything runs. `step` stops after its
count even where a breakpoint is; `next` and `finish` stop at any breakpoint they reach on the way,
inside the call they run over included.

**A watchpoint sees every byte the machine writes**: a store, a PUSH, CALL's return address, an
interrupt entry's pushes (`written by the interrupt entry`), and the bytes a system call stores — a
`read` into a buffer fires a watchpoint over the buffer at its TRAP, showing what was read. A `read`
at the end of the input stores nothing and fires nothing. Loading the image is not a write.

A TRAP is listed with its service byte, `TRAP  ; service 3, write`, and steps as one instruction
with the system call done. A CALL or JMP to a symbol, and every branch, name where they go. `disas`
with no location starts up to three instructions before PC, decoded from the start of PC's symbol
when that is within 64 bytes and the decoding lands on PC, and otherwise at PC.

## Calls: `next` and `finish`, and why there is no `bt`

The debugger keeps the **open frames**: the SP just after each CALL and each interrupt entry not yet
returned from, recorded as it steps from reset. A RET or RETI closes the frame whose SP it pops from,
and with it any deeper frames a `longjmp` abandoned. `next` over a step that opens a frame runs until
that frame closes; `finish` runs until the innermost open frame closes, and is refused at the top
level, where no frame is open. A RET that closes no open frame (a computed jump through the stack)
changes nothing.

There is **no `bt`**. A backtrace walks the frames on the stack, and the ABI makes them unwalkable:
there is no frame pointer (`abi.md` § Stack and frames — Y is a callee-saved register, not a frame
link), each function addresses its locals at SP offsets the compiler tracks, and nothing in the image
records a function's frame size, so a return address cannot be found from SP or Y. The open frames
above are the debugger's own record of calls it watched, which is enough to finish a call but would
not show its callers' arguments or locals.
