#!/usr/bin/env python3
"""M3 analysis. 'replay' = synthetic, host-only DR C core; 'rig' = user-supplied measurements."""
import argparse
import csv
import io
import math
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
R = 6371000.0
# Analytic truth is independent of the DR code and of the last available fix.
# Local ENU with x=east, y=north and zero initial yaw=east.
LAT0, LON0 = 10., 106.
MASK_START = 2000
DT = 50


def truth_at(t_ms, duration, route):
    u = min(max((t_ms - MASK_START) / 1000., 0.), duration)
    v = 0.5
    if route == "straight":
        return v*u, 0., v*u, 0.
    leg = (duration-1.)/2.
    x = v*min(u, leg)
    y = v*max(0., u-leg-1.)
    q = u-leg
    # Smooth, stationary turn over exactly 1 s; analytic integral = 90 deg.
    gz = 90.*(1.-math.cos(2.*math.pi*q)) if 0. <= q <= 1. else 0.
    return x, y, x+y, gz


def fixture(duration, route):
    latest = (0, 0)
    for n,t in enumerate(range(0, MASK_START + duration*1000 + 1050, DT)):
        x,y,d,gz = truth_at(t, duration, route)
        if t % 1000 == 0:
            latest = (round((LAT0 + math.degrees(y/R))*1e7),
                      round((LON0 + math.degrees(x/(R*math.cos(math.radians(LAT0)))))*1e7))
        mask = int(MASK_START <= t < MASK_START+duration*1000)
        # 25 mm per edge as generated; estimator assumes 25.25 mm (+1%).
        # Gyro has a deliberate unmodelled +0.10 degree/s constant bias.
        yield (n, t, round(d/0.025), round((gz+0.10)*1000), *latest, t%1000, mask), (x,y)


def compile_runner(outdir, cc):
    exe = outdir/("m3_replay.exe" if os.name == "nt" else "m3_replay")
    core = ROOT/"stm32_nav_ecu"
    cmd = [cc, "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror",
           "-I"+str(core/"include"), str(ROOT/"tools/replay_runner.c"),
           str(core/"src/dr2d.c"), "-lm", "-o", str(exe)]
    subprocess.run(cmd, check=True)
    return exe


def run_case(exe, route, seconds, trace):
    data = list(fixture(seconds, route))
    txt = "".join(",".join(map(str, a))+"\n" for a,_ in data)
    raw = subprocess.run([str(exe)], input=txt, text=True, capture_output=True, check=True)
    results = list(csv.DictReader(io.StringIO(raw.stdout)))
    if len(results) != len(data):
        raise ValueError("DR runner row count mismatch")
    outrows, hold, summary = [], None, None
    for ((seq,t,count,gz,lat,lon,age,mask),(tx,ty)),r in zip(data, results):
        if t != int(r["t_ms"]):
            raise ValueError("DR runner timestamp mismatch")
        x,y = float(r["x_m"]),float(r["y_m"])
        recover = r["recovery"] == "1"
        if recover:
            if summary or hold is None or not r["pre_x_m"] or r["pre_chain_ok"] != "1":
                raise ValueError("missing or invalid pre-recovery chain")
            if t != MASK_START + seconds*1000:
                raise ValueError(f"unexpected recovery time {t}")
            px,py = float(r["pre_x_m"]),float(r["pre_y_m"])
            dr_e = math.hypot(px-tx,py-ty)
            hold_e = math.hypot(hold[0]-tx,hold[1]-ty)
            summary = dict(source="SYNTHETIC_HOST", route=route, mask_s=seconds,
                           recovery_t_ms=t, truth_x_m=tx, truth_y_m=ty,
                           pre_x_m=px, pre_y_m=py, hold_x_m=hold[0], hold_y_m=hold[1],
                           dr_error_m=dr_e, hold_error_m=hold_e,
                           dr_beats_hold=int(dr_e < hold_e))
        if mask and (r["gps_used"] == "1" or r["mode"] != "OUTAGE"):
            raise ValueError("masked fix used or OUTAGE not reached")
        # Freeze last *used GPS anchor*, not last integrated output during outage.
        # At recovery, preserve old baseline in this trace row before snapping.
        if hold is None or (not recover and r["gps_used"] == "1"):
            hold = x,y
        outrows.append(dict(source="SYNTHETIC_HOST", seq=seq,t_ms=t,enc_count=count,
            gz_mdps=gz,raw_lat_e7=lat,raw_lon_e7=lon,gps_age_ms=age,mask=mask,
            mode=r["mode"],gps_used=r["gps_used"],recovery=r["recovery"],
            x_mm=round(1000*x),y_mm=round(1000*y),yaw_mrad=round(1000*float(r["yaw_rad"])),
            pre_x_m=r["pre_x_m"],pre_y_m=r["pre_y_m"],
            truth_x_m=tx,truth_y_m=ty,hold_x_m=hold[0],hold_y_m=hold[1],flags=r["flags"]))
        if recover:
            hold = x,y
    if not summary:
        raise ValueError("missing recovery; not scoring post-correction coordinates")
    csv_out(trace, outrows)
    return summary


def csv_out(path, rows):
    with path.open("x", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=rows[0].keys())
        w.writeheader()
        w.writerows(rows)


def replay(args):
    routes = ["straight", "L"] if args.route == "both" else [args.route]
    args.out_dir.mkdir(parents=True,exist_ok=True)
    paths = [(r,d,args.out_dir/f"synthetic_{r}_{d}s.csv") for r in routes for d in (5,10,20)]
    summary_path = args.out_dir/"summary_synthetic.csv"
    if any(p.exists() for _,_,p in paths) or summary_path.exists():
        raise FileExistsError("replay outputs exist; choose a new directory")
    with tempfile.TemporaryDirectory(prefix="ce437-replay-") as tm:
        exe = compile_runner(Path(tm),args.cc)
        sums = [run_case(exe,r,d,p) for r,d,p in paths]
    csv_out(summary_path, sums)
    print("SYNTHETIC HOST ONLY | pre-correction Euclidean endpoint error (metres)")
    for s in sums:
        print(f"{s['route']:8} {s['mask_s']:2d}s  DR={s['dr_error_m']:.4f}  hold={s['hold_error_m']:.4f}")
    print(summary_path)


def rig(path, output):
    # Each row is a separate forward run. Never calibrate on validation rows.
    # Count differences should be taken *within the same ECU boot*.
    with path.open(encoding="utf-8-sig", newline="") as f:
        rd = csv.DictReader(f)
        if not {"run_id","phase","d_ref_mm","ticks"} <= set(rd.fieldnames or ()):
            raise ValueError("need run_id,phase,d_ref_mm,ticks; phase=cal|test_same|test_any")
        rows = list(rd)
    sums = [0.,0]
    names = set()
    for r in rows:
        k = r["phase"].strip().lower()
        if not r["run_id"].strip() or r["run_id"] in names:
            raise ValueError("missing/duplicate run_id")
        names.add(r["run_id"])
        r["phase"] = k
        d,n = float(r["d_ref_mm"]),int(r["ticks"])
        if not math.isfinite(d) or d <= 0 or n < 0 or k not in {"cal","test_same","test_any"}:
            raise ValueError("invalid distance, ticks or phase")
        if k == "cal":
            if n == 0:
                raise ValueError("calibration with zero edges")
            sums[0] += d
            sums[1] += n
    if sums[1] == 0:
        raise ValueError("missing 'cal' run")
    scale = sums[0] / sums[1]
    checks = []
    for r in rows:
        if r["phase"] != "cal":
            d,n = float(r["d_ref_mm"]),int(r["ticks"])
            est = scale*n
            err = abs(est-d)
            checks.append(dict(run_id=r["run_id"],phase=r["phase"],d_ref_mm=d,
                               ticks=n,mm_per_tick=scale,d_est_mm=est,
                               abs_error_mm=err,error_pct=100*err/d,
                               meets_10pct=int(err/d<=0.10) if r["phase"]=="test_same" else ""))
    if not checks:
        raise ValueError("need independent test_same or test_any rows")
    if output:
        csv_out(output,checks)
    print(f"Scale = {scale:.6f} mm/tick (calibration rows only).")
    for r in checks:
        print(f"{r['run_id']}: {r['phase']}: {r['d_est_mm']:.2f} vs {r['d_ref_mm']:.2f} mm; "
              f"|error|={r['abs_error_mm']:.2f} mm ({r['error_pct']:.2f}%)")
    return checks


def main():
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest="cmd", required=True)
    q = sub.add_parser("replay",help="compile real DR2D on host, exercise 5/10/20 s masked GPS")
    q.add_argument("--out-dir", type=Path, required=True)
    q.add_argument("--route", choices=["straight","L","both"], default="both")
    q.add_argument("--cc", default=os.environ.get("CC","gcc"),help="host C compiler, not ARM GCC")
    q = sub.add_parser("rig",help="measure scale and errors using independent rig runs")
    q.add_argument("csv", type=Path)
    q.add_argument("--output", type=Path)
    a = p.parse_args()
    try:
        if a.cmd == "replay":
            replay(a)
        else:
            rig(a.csv,a.output)
    except (OSError, ValueError, subprocess.CalledProcessError) as e:
        p.exit(2,f"analyze: {e}\n")


if __name__ == "__main__":
    main()
