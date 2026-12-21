#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Does the synth sound the same built by each pi32v2 compiler? tests/simrender.c (engines, voices, FX,
the mix) is built for the host and for pi32v2 by JieLi's compiler and by the pi32v2 LLVM; the pi32v2
builds run in the pi32v2-isa simulator (its instructions are models fitted to the FM-1). Each engine's
first preset plays a short phrase; the hash of the output must be the host's for every build.

    tests/simrender.py [--blocks N] [--engines 0,3,...] [--opt -Os] [--only llvm]

Also prints, per build, the instructions run and an estimate of cycles from the costs measured on the
FM-1 (pi32v2-isa docs/LLVM.md "Speed": ALU 1, load 2, store 1.5, multiply 3, taken branch 8.75, ...). An
estimate: the simulator sees no flash, cache or pairing. The FM-1 is the measure of speed.

Needs: PI32V2_LLVM (tools/get_llvm.sh), PI32V2_ISA (a checkout of github.com/jvitkauskas/pi32v2-isa,
default ~/.pi32v2-isa), and for the JieLi build JIELI_TOOLCHAIN (Docker on macOS). Run after ./build.sh
(build/gen)."""
import argparse
import os
import platform
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
OUT = SRC / "build" / "simrender"
LLVM = Path(os.environ.get("PI32V2_LLVM", Path.home() / ".pi32v2-llvm" / "toolchain"))
ISA = Path(os.environ.get("PI32V2_ISA", Path.home() / ".pi32v2-isa"))
JIELI = Path(os.environ.get("JIELI_TOOLCHAIN", Path.home() / ".jieli" / "toolchain"))
CFLAGS = ["-ffunction-sections", "-fno-builtin", "-w", "-Ibuild/gen", "-Ifirmware/src"]
LD_SCRIPT = """SECTIONS {
  . = 0x02000000;
  .text : { *(.text*) *(.ram_text*) *(.c1_text*) }
  .rodata : { *(.rodata*) }
  .data : { *(.data*) *(.sdata*) *(.lowram*) }
  .bss : { *(.bss*) *(.sbss*) *(COMMON) *(.noinit*) *(.pool*) }
}
"""
# cycles by the table's group (and load / store), from pi32v2-isa docs/LLVM.md "Speed"
COST = {"memory.ld": 2.0, "memory.st": 1.5, "multiply": 3.0, "fpu": 2.0, "stack": 2.0}
TAKEN = 8.75                    # a taken branch, call or return: 7.5 to 10
DIV = 10.0                      # an integer divide: not measured there; a guess


def run(cmd):
    r = subprocess.run([str(c) for c in cmd], cwd=SRC, capture_output=True, text=True)
    if r.returncode:
        raise RuntimeError(f"{' '.join(map(str, cmd))[:200]}\n{r.stdout}{r.stderr}")
    return r.stdout


def build(only, opt):
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "sim.ld").write_text(LD_SCRIPT)
    rt = next((LLVM / "lib" / "clang").glob("*/lib/pi32v2/libclang_rt.builtins.a"))
    run(["cc", "-O2", "-DSIMRENDER_HOST", *CFLAGS, "tests/simrender.c", "-o", OUT / "host"])
    elfs = {}
    for name in ("jieli", "llvm"):
        if only and name != only:
            continue
        obj = OUT / f"{name}.o"
        if name == "llvm":
            run([LLVM / "bin" / "clang", "--target=pi32v2", "-mcpu=ac791n", *opt.split(), *CFLAGS, "-c", "tests/simrender.c",
                 "-o", obj])
        else:
            rel = [*opt.split(), *CFLAGS, "-c", "tests/simrender.c", "-o", str(obj.relative_to(SRC))]
            native = platform.system() == "Linux" and platform.machine() == "x86_64"
            pre = [] if native else ["docker", "run", "--rm", "--platform", "linux/amd64", "-v", f"{SRC}:/work",
                                     "-v", f"{JIELI.resolve()}:/opt/jieli:ro", "-w", "/work", "debian:bookworm-slim"]
            clang = (JIELI if native else Path("/opt/jieli")) / "pi32v2" / "bin" / "clang"
            run([*pre, clang, "-target", "pi32v2", *rel])
        elf = OUT / f"{name}.elf"
        run([LLVM / "bin" / "ld.lld", "-T", OUT / "sim.ld", "-e", "sr_run", obj, rt, "-o", elf])
        elfs[name] = elf
    return elfs


def phrase(call, e, nb):
    call("sr_setup", e, 0)
    call("sr_note", 60, 100)
    call("sr_run", nb // 2)
    call("sr_note", 64, 90)
    call("sr_run", nb // 4)
    call("sr_note", 60, 0)
    return call("sr_run", nb - nb // 2 - nb // 4)


def sim_job(args):
    """(engine, hash, instructions, estimated cycles) of one build in the simulator"""
    elf, e, nb = args
    sys.path.insert(0, str(ISA))
    sys.path.insert(0, str(ISA / "tools" / "llvm"))
    sys.path.insert(0, str(ISA / "tools" / "hwtest"))
    import sim
    cpu = sim.CPU()
    syms = cpu.load_elf(Path(elf).read_bytes())
    cyc = [0.0]
    step = cpu.step

    def counted():
        pc = cpu.pc
        insn, _, size = cpu.decode(pc)
        step()
        g = insn.group
        if g == "memory":
            g = "memory.st" if insn.id.startswith("st") else "memory.ld"
        c = COST.get(g, 1.0)
        if insn.id.startswith("div"):
            c = DIV
        if cpu.pc not in (pc + size, cpu.seq):
            c = max(c, TAKEN)
        cyc[0] += c
    cpu.step = counted
    start = cpu.steps
    h = phrase(lambda f, *a: cpu.call(syms[f], list(a), limit=500_000_000)[0], e, nb)
    return e, h, cpu.steps - start, cyc[0]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--blocks", type=int, default=32)
    p.add_argument("--engines", default="")
    p.add_argument("--opt", default="-Os")
    p.add_argument("--only", choices=("jieli", "llvm"))
    a = p.parse_args()
    if not (ISA / "tools" / "llvm" / "sim.py").exists():
        raise SystemExit(f"simrender: no pi32v2-isa at {ISA} (git clone https://github.com/jvitkauskas/pi32v2-isa)")
    elfs = build(a.only, a.opt)
    engines = ([int(x) for x in a.engines.split(",")] if a.engines
               else list(range(int(run([OUT / "host"]).strip()))))
    host = {e: run([OUT / "host", e, 0, a.blocks]).strip() for e in engines}
    jobs = [(str(elf), e, a.blocks) for elf in elfs.values() for e in engines]
    with ProcessPoolExecutor() as ex:
        got = list(ex.map(sim_job, jobs))
    bad = 0
    tot = {k: [0, 0.0] for k in elfs}
    for k, name in enumerate(elfs):
        for e, h, ins, cyc in got[k * len(engines):(k + 1) * len(engines)]:
            ok = f"{h:08x}" == host[e]
            bad += not ok
            tot[name][0] += ins
            tot[name][1] += cyc
            print(f"   {name:5} engine {e:2}: {h:08x} {'same as the host' if ok else 'DIFFERENT, host ' + host[e]}"
                  f"  {ins:9} instructions, ~{cyc:11.0f} cycles")
    for name, (ins, cyc) in tot.items():
        print(f"simrender: {name}: {ins} instructions, ~{cyc:.0f} cycles ({a.opt})")
    print(f"simrender: {len(got) - bad} / {len(got)} renders sound as the host's")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
