"""Compile each program, run it traced in the emulator, and count the instructions it executes,
split between compiled C and hand-written assembly, with the objects that execute the most.

usage: python3 bench.py <b8cc> <b8emu> <sysroot> <prog.c>...

Each program is compiled with `<b8cc> --sysroot <sysroot>` into a temporary directory, so the tree is
left as it was. The link map attributes every executed address to its object: a .c file of the
program or a C member of libc.b8a counts as compiled C; crt0, libb8rt, libb8host and yalibc's assembly
members count as hand-written.
"""
import os, re, subprocess, sys, tempfile
from collections import Counter

if len(sys.argv) < 5:
    sys.exit(__doc__)
b8cc, b8emu, sysroot = sys.argv[1:4]
progs = sys.argv[4:]

# yalibc's members written in assembly (libc/arch/bitty8/src/*.s); every other libc member is C.
HAND_LIBC = {"__yalibc_big_half", "__yalibc_big_mul10", "__yalibc_big_mul125", "__yalibc_big_sub",
             "__yalibc_float_hook", "__yalibc_halve12", "__yalibc_quadruple", "__yalibc_scan_hook",
             "__yalibc_scan_wide_hook", "__yalibc_wide_hook", "__yalibc_wscan_hook", "setjmp", "longjmp"}

TRACE = re.compile(r"^([0-9A-F]{4})  ")
MAP_LINE = re.compile(r"^  0x([0-9A-F]{4}) 0x([0-9A-F]{4}) (.*)$")


def classify(obj):
    base = os.path.basename(obj)
    m = re.search(r"\((.*)\.b8o\)$", base)
    member = m.group(1) if m else base
    if base.endswith(".c"):
        return "C", member
    if base.startswith("libc.b8a("):
        return ("asm" if member in HAND_LIBC else "C"), member
    return "asm", member


total = Counter()
hottest = Counter()
work = tempfile.mkdtemp(prefix="b8bench-")

for src in progs:
    out = os.path.join(work, os.path.basename(src)[:-2] + ".bin")
    subprocess.run([b8cc, "--sysroot", sysroot, src, "-o", out], check=True)
    ranges = []
    for line in open(out[:-4] + ".map"):
        m = MAP_LINE.match(line)
        if m and int(m.group(2), 16):
            lo = int(m.group(1), 16)
            ranges.append((lo, lo + int(m.group(2), 16), *classify(m.group(3))))

    def where(addr):
        for lo, hi, cls, member in ranges:
            if lo <= addr < hi:
                return cls, member
        return "asm", "?"

    cache = {}
    n = Counter()
    p = subprocess.Popen([b8emu, "--trace", out], stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT, text=True)
    for line in p.stdout:
        m = TRACE.match(line)
        if not m:
            continue
        addr = int(m.group(1), 16)
        if addr not in cache:
            cache[addr] = where(addr)
        cls, member = cache[addr]
        n[cls] += 1
        hottest[(cls, member)] += 1
    p.wait()
    count = n["C"] + n["asm"]
    print(f"{os.path.basename(src):10s} {count:10d}   C {n['C']:10d}   asm {n['asm']:10d}")
    total.update(n)

T = total["C"] + total["asm"]
print(f"{'all':10s} {T:10d}   C {total['C']:10d} {100 * total['C'] / T:3.0f}%"
      f"   asm {total['asm']:10d} {100 * total['asm'] / T:3.0f}%")
print("\nhottest objects")
for (cls, member), c in hottest.most_common(15):
    print(f"  {c:10d} {100 * c / T:5.1f}%  {cls:3s} {member}")
