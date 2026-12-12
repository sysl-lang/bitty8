# Bitty8's port of yalibc

This directory is Bitty8's own part of its C library: what yalibc, a portable C library kept in its
own repository, needs from a target and cannot hold itself.

- `include/` — the headers whose contents are the target's (`fcntl.h`, `setjmp.h`, `sys/b8stubs.h`,
  and the rest).
- `src/` — the system stubs' interface (`__port.h`), and the members Bitty8 supplies in assembly in
  place of the library's portable C (`setjmp`, `longjmp`, the hooks and loops).
- `tests/` — the tests of what is the port's own, in the format of yalibc's `tests/README.md`.

It is a copy of `arch/bitty8/` as it stood in yalibc at commit
`4a0260b41c4ccfaa1aef89876077041280e205e4`, the commit the `libc/` submodule records. yalibc no
longer carries any target's port: a port lives with the project that uses the library.

Nothing reads this directory yet. The build and the tests still take the port from
`libc/arch/bitty8/` inside the submodule, which that commit holds, so the library builds and tests
as before. To move the submodule to a later yalibc, point `cc/sh/sysl/bitty8/cc/libc_sources.sysl`
and `libccheck/` at this directory for the port's files first.

Later port changes that never reached the commit above were written beside yalibc's POSIX work and
are in yalibc's history under `arch/bitty8/` on the branches `posix4-p2` (`sigsetjmp`),
`posix4-p5a` and `posix4-p5b` (`fcntl.h`), and `posix4-p3` (`__port.h`, `uname`).
