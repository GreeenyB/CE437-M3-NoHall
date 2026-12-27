"""Cross-build or run pure C host tests. Paths are relative to this project, not cwd."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build"
def run(*cmd):
    print("+", subprocess.list2cmdline([str(x) for x in cmd]), flush=True)
    subprocess.run(cmd, cwd=ROOT, check=True)

def program(name, env=None):
    val = os.environ.get(env, name) if env else name
    path = shutil.which(val)
    if not path: raise SystemExit(f"Missing '{val}': add its bin directory to PATH" + (f" or set {env} to the executable." if env else "."))
    return path

def firmware(mode):
    out = OUT / mode
    out.mkdir(exist_ok=True, parents=True)
    pre = os.environ.get("CROSS_COMPILE", "arm-none-eabi-")
    cc, oc, size = (program(pre + x) for x in ("gcc", "objcopy", "size"))
    arch = ["-mcpu=cortex-m4", "-mthumb", "-mfloat-abi=soft"]
    flags = ["-std=c11", "-Og", "-g3", "-Wall", "-Wextra", "-Werror", "-ffreestanding","-DSTM32F407xx", "-fno-builtin", "-ffunction-sections", "-fdata-sections", "-Iinclude", f"-DENC_AB={int(mode=='ab')}"]
    objects = []
    for src in ("src/startup.S", "src/main.c", "src/hw.c", "src/bench.c"):
        obj = out / (Path(src).stem + ".o")
        run(cc, *arch, *(flags if src.endswith(".c") else ["-g3"]), "-c", src, "-o", obj)
        objects.append(obj)
    elf = out / "ce437_bench_f407ve.elf"
    run(cc, *arch, "-nostdlib", "-T", "f407ve.ld", "-Wl,--gc-sections,-z,noexecstack", "-Wl,-Map=" + str(out / "ce437_bench_f407ve.map"), *objects, "-lgcc", "-o", elf)
    run(oc, "-O", "binary", elf, out / "ce437_bench_f407ve.bin")
    run(size, elf)

def host():
    out = OUT / "host"; out.mkdir(exist_ok=True, parents=True)
    exe = out / ("bench_tests.exe" if os.name == "nt" else "bench_tests")
    run(program("gcc", "HOST_CC"), "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-Iinclude", "src/bench.c", "tests/test_bench.c", "-o", exe)
    run(exe)
    suite = unittest.defaultTestLoader.discover(str(ROOT / "tests"), "test_*.py")
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful(): raise SystemExit(1)

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("action", choices=["firmware", "host-test", "clean"])
    p.add_argument("--encoder", choices=["hall", "ab"], default="hall")
    a = p.parse_args()
    if a.action == "firmware": firmware(a.encoder)
    elif a.action == "host-test": host()
    elif OUT.exists(): shutil.rmtree(OUT)

