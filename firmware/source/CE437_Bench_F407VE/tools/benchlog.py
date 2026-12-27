"""STM32 bench capture/check. No PySerial required for 'check' or host tests."""
import argparse
import csv
from pathlib import Path
import sys
import time

HEADER = "seq,t_ms,enc_count,imu_ok,gz_raw,gz_mdps,gps_valid,gps_age_ms,lat_e7,lon_e7,gps_used,gps_bad,gps_rx_err,imu_err,gps_bytes,gps_rmc".split(",")
def value(s, lo, hi, blank=False):
    if s == "" and blank: return None
    if not s.isascii() or not s or not (s.isdecimal() or (s.startswith("-") and s[1:].isdecimal())):
        raise ValueError(f"bad integer: {s!r}")
    n = int(s)
    if not lo <= n <= hi: raise ValueError(f"out of range: {n}")
    return n

def decode(cols):
    if len(cols) != len(HEADER): raise ValueError("wrong number of columns")
    u = (0, 2**32-1)
    limits = [u,u,(-2**31,2**31-1),(0,1),(-32768,32767),(-250138,250138),(0,1),u,(-900000000,900000000),(-1800000000,1800000000),(0,0),u,u,u,u,u]
    a = [value(x,*bounds,i in (4,5,7,8,9)) for i,(x,bounds) in enumerate(zip(cols, limits))]
    if (a[3] == 1) != (a[4] is not None) or (a[4] is None) != (a[5] is None):
        raise ValueError("inconsistent imu_ok")
    if a[4] is not None and a[5] != ((abs(a[4])*1000+65)//131)*(1 if a[4]>=0 else -1):
        raise ValueError("gyro scale mismatch")
    if (a[6] == 1) != (a[8] is not None) or (a[8] is None) != (a[9] is None):
        raise ValueError("inconsistent gps_valid")
    if a[6] and (a[7] is None or a[7] > 2500): raise ValueError("stale/missing GPS age")
    return a

def inspect_file(path, min_span=0.0, sensors=False):
    first = last = None
    count = imu = fix = 0
    lo = hi = None
    with open(path, newline="", encoding="ascii") as f:
        rows = csv.reader(f)
        if next(rows,None) != HEADER: raise ValueError("wrong/missing CSV header")
        for i,row in enumerate(rows,2):
            try:
                a = decode(row)
                if last and (a[0] != last[0] + 1 or a[1] <= last[1]): raise ValueError("gap, duplicate or reset in seq/t_ms")
            except ValueError as err: raise ValueError(f"line {i}: {err}") from err
            first = a if first is None else first
            last = a; count += 1; imu += a[3]; fix += a[6]
            lo=a[2] if lo is None else min(lo,a[2]);hi=a[2] if hi is None else max(hi,a[2])
    if count<2: raise ValueError("need at least two samples")
    span=(last[1]-first[1])/1000
    if span < min_span: raise ValueError(f"duration {span:.3f}s < {min_span}s")
    if sensors and (not imu or not fix or hi==lo): raise ValueError(f"missing sensor evidence: imu rows={imu}, valid GPS rows={fix}, encoder range={hi-lo}")
    if sensors and last[11:14]!=first[11:14]: raise ValueError(f"error counters increased: {first[11:14]} -> {last[11:14]}")
    return f"{count} rows; MCU span={span:.3f}s; imu_ok={imu}; gps_valid={fix}; encoder=[{lo},{hi}]; final gps_bad/rx_err/imu_err={last[11:14]}; GPS bytes/RMC={last[14:]}"
def capture(args):
    try: import serial
    except ImportError: raise SystemExit("Capture needs pyserial: python -m pip install pyserial")
    if args.output.exists(): raise FileExistsError(f"will not overwrite {args.output}")
    port=serial.Serial(port=None, baudrate=115200, timeout=.35, rtscts=False, dsrdtr=False)
    port.dtr=False;port.rts=False;port.port=args.port
    deadline=time.monotonic()+30
    with port, args.output.open("x", newline="", encoding="ascii") as f:
        csvout=csv.writer(f)
        print("Port open. Press RESET on the bench board NOW (BOOT0=0). Waiting 30s for header.",flush=True)
        while time.monotonic() < deadline:
            if port.read_until(b'\n',256).rstrip(b'\r\n') == ",".join(HEADER).encode("ascii"):break
        else: raise ValueError("no firmware header after reset; check port, PA2 -> adapter RX, ground, baud")
        csvout.writerow(HEADER);f.flush()
        first=None;end=time.monotonic()+args.seconds*1.2+6
        while time.monotonic() < end:
            line=port.read_until(b'\n',256)
            if not line: continue
            if not line.endswith(b'\n'): raise ValueError("partial/oversized UART row")
            cols=line.decode("ascii").rstrip("\r\n").split(",")
            a=decode(cols);csvout.writerow(cols)
            if first is None: first=a[1]
            if a[1] < first: raise ValueError("target reset or tick wrap during capture")
            if (a[1]-first)/1000 >= args.seconds: break
        else: raise ValueError("not enough MCU time/data; partial file retained, do not call it a pass")
    print(inspect_file(args.output,args.seconds,False))
def main():
    p=argparse.ArgumentParser(description=__doc__); cmds=p.add_subparsers(dest="cmd",required=True)
    c=cmds.add_parser("capture");c.add_argument("--port",required=True);c.add_argument("--seconds",type=float,default=60)
    c.add_argument("--output",type=Path,required=True)
    c=cmds.add_parser("check");c.add_argument("csvfile",type=Path);c.add_argument("--min-seconds",type=float,default=0)
    c.add_argument("--sensors",action="store_true",help="require gyro samples, a fresh fix, wheel movement and no counter increase")
    a=p.parse_args()
    try:
        if a.cmd=="capture":
            if not 0 < a.seconds <= 86400: p.error("--seconds: use (0,86400]")
            capture(a)
        else: print(inspect_file(a.csvfile,a.min_seconds,a.sensors))
    except (ValueError,OSError) as err: sys.exit(f"FAIL: {err}")
if __name__=="__main__":main()
