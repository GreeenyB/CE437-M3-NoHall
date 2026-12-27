"""CE437 M3 reproducible build. No IDE or network needed once compilers are installed."""
import argparse, os, shutil, subprocess, sys, unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
NAV = ROOT / "stm32_nav_ecu"
OUT = ROOT / "build"
COMMON = [ROOT / "common" / s for s in ("can_protocol.c", "wheel_rx.c")]
def run(*cmd):
    args = list(map(str, cmd))
    print("+", subprocess.list2cmdline(args), flush=True)
    subprocess.run(args, cwd=ROOT, check=True)
def exe(name):
    p = shutil.which(name)
    if not p:
        raise SystemExit(f"Missing executable {name!r}; use PATH, HOST_CC or CROSS_COMPILE.")
    return p
def host():
    out=OUT/"host"; out.mkdir(exist_ok=True, parents=True)
    cc=exe(os.environ.get("HOST_CC","gcc"))
    for unit, sources in (
        ("bench", [NAV/"src/bench.c"]),
        ("dr2d", [NAV/"src/dr2d.c"]),
        ("m3", COMMON + [NAV/"src/dr2d.c"])):
        binary=out/(unit+(".exe" if os.name=="nt" else ""))
        run(cc, "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-I"+str(NAV/"include"),
            "-I"+str(ROOT/"common"), *sources, ROOT/"tests"/("test_"+unit+".c"), "-lm", "-o", binary)
        run(binary)
    # TFT HUD host test uses a mock driver. It checks pixel/window bounds,
    # changed-only redraw, validity formatting and the selftest hold; not hardware I/O.
    for selftest in (0,1):
        binary=out/(f"tft_hud_{selftest}"+(".exe" if os.name=="nt" else ""))
        run(cc,"-std=c11","-O2","-Wall","-Wextra","-Werror","-I"+str(NAV/"include"),
            f"-DCE437_TFT_SELFTEST={selftest}", NAV/"src/tft_hud.c", ROOT/"tests/test_tft_hud.c", "-o",binary)
        run(binary)
    # Compile the real TFT driver against a halfword MMIO trace, then use the
    # live renderer on the same bus receiver to detect incorrect CASET/PASET.
    binary=out/("tft_driver_trace"+(".exe" if os.name=="nt" else ""))
    run(cc,"-std=c11","-O2","-Wall","-Wextra","-Werror","-I"+str(NAV/"include"),
        "-DCE437_TFT_PROFILE_F4VE_V2_J1=1","-DCE437_TFT_TRACE_TEST=1","-DCE437_TFT_SELFTEST=0",
        NAV/"src/tft_f4ve.c",NAV/"src/tft_hud.c",ROOT/"tests/test_tft_driver_trace.c","-o",binary)
    run(binary)
    suite=unittest.defaultTestLoader.discover(str(ROOT/"tests"),"test_*.py")
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():raise SystemExit(1)
def firmware(a):
    profile = "f407ve_loopback" if a.loopback else "f407ve"
    if a.tft_f4ve: profile += "_tft_selftest" if a.tft_selftest else "_tft"
    # Keep diagnostic binaries out of the release slot, even if built last.
    if a.local_origin: profile += "_local"
    if a.mask_ms: profile += f"_mask{a.mask_ms}_delay{a.mask_delay_ms}"
    out=OUT/profile;out.mkdir(exist_ok=True,parents=True)
    pre=os.environ.get("CROSS_COMPILE","arm-none-eabi-")
    cc=exe(pre+"gcc");run(cc,"--version")
    arch=["-mcpu=cortex-m4","-mthumb","-mfloat-abi=soft"]
    opts=["-std=c11","-Os","-g","-Wall","-Wextra","-Werror","-ffreestanding","-DSTM32F407xx",
          "-ffunction-sections","-fdata-sections","-I"+str(NAV/"include"),"-I"+str(ROOT/"common"),
          f"-DCAN_LOOPBACK={int(a.loopback)}",f"-DM3_LOCAL_ORIGIN={int(a.local_origin)}",f"-DM3_GPS_MASK_MS={a.mask_ms}u",
          f"-DM3_GPS_MASK_DELAY_MS={a.mask_delay_ms}u",
          f"-DCE437_TFT_PROFILE_F4VE_V2_J1={int(a.tft_f4ve)}", f"-DCE437_TFT_SELFTEST={int(a.tft_selftest)}"]
    objects=[]
    sources=sorted((NAV/"src").glob("*.c"))
    if not a.tft_f4ve: sources=[s for s in sources if not s.name.startswith("tft_")]
    for src in [NAV/"src/startup.S"]+sources+COMMON:
        obj=out/(src.stem+".o")
        run(cc,*arch,*(opts if src.suffix==".c" else ["-g"]),"-c",src,"-o",obj)
        objects.append(obj)
    elf=out/"ce437_m3_f407ve.elf"
    run(cc,*arch,"-nostdlib","-T",NAV/"f407ve.ld","-Wl,--gc-sections,-z,noexecstack","-Wl,-Map="+str(out/"ce437_m3_f407ve.map"),
        *objects,"-Wl,--start-group","-lm","-lc_nano","-lgcc","-Wl,--end-group","-o",elf)
    run(exe(pre+"objcopy"),"-O","binary",elf,out/"ce437_m3_f407ve.bin");run(exe(pre+"size"),elf)
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("action",choices=["host-test","firmware","all","clean"])
    p.add_argument("--loopback",action="store_true",help="silent internal loopback; not two-node validation")
    p.add_argument("--local-origin",action="store_true",help="relative indoor bench, never consume GPS coordinates")
    p.add_argument("--mask-ms",type=int,default=0,help="mask estimator input once after first fix")
    p.add_argument("--mask-delay-ms",type=int,default=5000)
    panel=p.add_mutually_exclusive_group()
    panel.add_argument("--tft-f4ve",dest="tft_f4ve",action="store_true",help="F4VE V2.0 J1-compatible ILI9341 FSMC16 shield (default for this confirmed kit)")
    panel.add_argument("--no-tft",dest="tft_f4ve",action="store_false",help="safe fallback: no TFT code or GPIO/FSMC configuration")
    p.set_defaults(tft_f4ve=True)
    p.add_argument("--tft-selftest",action="store_true",help="hold LCD splash/color selftest instead of live HUD; requires --tft-f4ve")
    a=p.parse_args()
    if a.tft_selftest and not a.tft_f4ve:p.error("--tft-selftest requires --tft-f4ve")
    if a.local_origin and a.mask_ms:p.error("local-origin never consumes GPS; do not combine with mask")
    if not(0<=a.mask_ms<=3600000 and 0<=a.mask_delay_ms<=3600000):p.error("mask values out of range")
    if a.action=="clean":
        if OUT.is_dir(): shutil.rmtree(OUT)
    if a.action in ("host-test","all"):host()
    if a.action in ("firmware","all"):firmware(a)
if __name__=="__main__": main()
