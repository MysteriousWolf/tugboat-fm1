#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Can Rust and Tugboat's C call each other on pi32v2? tests/rust_abi/lib.rs (pi32v2 Rust) is linked with
tests/rust_abi/abi.c built by JieLi's compiler and by the pi32v2 LLVM; in the pi32v2-isa simulator
abi_check(seed) calls every Rust function and its C twin (and the Rust code calls C) and must return 0.
Also once with cross-language LTO (clang -flto and rustc -C linker-plugin-lto: ld.lld inlines across).

    tests/rust_abi.py [--seeds N]

Needs PI32V2_RUST (default ~/.pi32v2-rust/toolchain) and what tests/simrender.py needs."""
import argparse
import os
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import simrender as sr  # noqa: E402

RUST = Path(os.environ.get("PI32V2_RUST", Path.home() / ".pi32v2-rust" / "toolchain"))
OUT = sr.SRC / "build" / "rust_abi"
T = sr.SRC / "tests" / "rust_abi"
RUSTFLAGS = ["--edition", "2024", "--crate-type", "staticlib", "--target", "pi32v2-unknown-none",
             "-C", "opt-level=s", "-C", "panic=abort"]
CFLAGS = ["-Os", "-ffunction-sections", "-w"]


def build():
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "sim.ld").write_text(sr.LD_SCRIPT)
    rt = next((sr.LLVM / "lib" / "clang").glob("*/lib/pi32v2/libclang_rt.builtins.a"))
    lld = sr.LLVM / "bin" / "ld.lld"
    sr.run([RUST / "bin" / "rustc", *RUSTFLAGS, T / "lib.rs", "-o", OUT / "librs.a"])
    sr.run([RUST / "bin" / "rustc", *RUSTFLAGS, "-C", "linker-plugin-lto", T / "lib.rs", "-o", OUT / "librs_lto.a"])
    sr.run([sr.LLVM / "bin" / "clang", "--target=pi32v2", "-mcpu=ac791n", *CFLAGS, "-c", T / "abi.c",
            "-o", OUT / "llvm.o"])
    sr.run([sr.LLVM / "bin" / "clang", "--target=pi32v2", "-mcpu=ac791n", *CFLAGS, "-flto", "-c", T / "abi.c",
            "-o", OUT / "lto.o"])
    native = sr.platform.system() == "Linux" and sr.platform.machine() == "x86_64"
    pre = [] if native else ["docker", "run", "--rm", "--platform", "linux/amd64", "-v", f"{sr.SRC}:/work",
                             "-v", f"{sr.JIELI.resolve()}:/opt/jieli:ro", "-w", "/work", "debian:bookworm-slim"]
    clang = (sr.JIELI if native else Path("/opt/jieli")) / "pi32v2" / "bin" / "clang"
    sr.run([*pre, clang, "-target", "pi32v2", *CFLAGS, "-c", "tests/rust_abi/abi.c", "-o", "build/rust_abi/jieli.o"])
    elfs = {}
    for name, obj, lib in (("jieli C + Rust", "jieli.o", "librs.a"), ("llvm C + Rust", "llvm.o", "librs.a"),
                           ("llvm C + Rust, LTO", "lto.o", "librs_lto.a")):
        elf = OUT / (obj.replace(".o", "") + ".elf")
        sr.run([lld, "-T", OUT / "sim.ld", "-e", "abi_check", "--gc-sections", OUT / obj, OUT / lib, rt, "-o", elf])
        elfs[name] = elf
    return elfs


def job(args):
    elf, seeds = args
    sys.path.insert(0, str(sr.ISA))
    sys.path.insert(0, str(sr.ISA / "tools" / "llvm"))
    sys.path.insert(0, str(sr.ISA / "tools" / "hwtest"))
    import sim
    cpu = sim.CPU()
    syms = cpu.load_elf(Path(elf).read_bytes())
    fails = []
    for s in seeds:
        try:
            r = cpu.call(syms["abi_check"], [s & 0xFFFFFFFF])[0]
        except RuntimeError as e:
            r = f"stop: {e}"
        if r != 0:
            fails.append((s, r))
    return fails


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--seeds", type=int, default=200)
    a = p.parse_args()
    elfs = build()
    seeds = [0, 1, -1, 7, 255, 256, 0x7FFFFFFF, -0x80000000] + [(k * 2654435761) & 0xFFFFFFFF for k in range(a.seeds)]
    with ProcessPoolExecutor() as ex:
        got = list(ex.map(job, [(str(e), seeds) for e in elfs.values()]))
    bad = 0
    for (name, elf), fails in zip(elfs.items(), got):
        size = sum(int(ln.split()[1]) for ln in sr.run([sr.LLVM / "bin" / "llvm-size", "-A", elf]).splitlines()
                   if ln.startswith(".text"))
        print(f"   {name:20} {len(seeds) - len(fails)} / {len(seeds)} seeds pass, .text {size} B"
              + (f"; first failure: seed {fails[0][0]:#x} check {fails[0][1]}" if fails else ""))
        bad += bool(fails)
    print(f"rust_abi: {len(elfs) - bad} / {len(elfs)} builds agree with C")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
