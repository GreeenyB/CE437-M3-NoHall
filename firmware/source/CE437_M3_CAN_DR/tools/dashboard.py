#!/usr/bin/env python3
"""Plot one CSV (including synthetic replay traces), or watch one live serial port."""
import argparse
import csv
import math
from collections import deque
from pathlib import Path

from capture_serial import PacketReader, open_port

NAMES = {"0": "WAIT_FIX", "1": "GPS_TRACK", "2": "OUTAGE", "3": "RECOVERY"}
COLORS = {"GPS_TRACK": "#267b58", "OUTAGE": "#be5a12", "RECOVERY": "#6c3fa8"}


def plot_rows(ax, rows, label):
    ax.clear()
    # Break the path at gaps, time resets and missing/invalid coordinates.
    last = None
    used = set()
    segments = {name: [] for name in COLORS}
    points = {name: [] for name in COLORS}
    latest = None
    for r in rows:
        mode = NAMES.get(str(r.get("mode")), r.get("mode"))
        try:
            t = int(r["t_ms"])
            x, y = float(r["x_mm"]) / 1000, float(r["y_mm"]) / 1000
        except (TypeError, ValueError, KeyError):
            last = None
            continue
        if mode not in COLORS or not math.isfinite(x + y):
            last = None
            continue
        points[mode].append((x, y))
        if last and 0 < t - last[0] <= 250:
            segments[mode].append([(last[1], last[2]), (x, y)])
        last = (t, x, y)
        latest = (r, x, y, mode)
        used.add(mode)
    from matplotlib.collections import LineCollection
    for mode, color in COLORS.items():
        if mode in used:
            pts = points[mode]
            ax.scatter([v[0] for v in pts], [v[1] for v in pts], s=9, color=color, label=mode)
            ax.add_collection(LineCollection(segments[mode], colors=color, linewidths=1))
    subtitle = "No positioned samples"
    if latest:
        r,x,y,mode = latest
        subtitle = (f"{mode}  ({x:.3f}, {y:.3f}) m  |  yaw={r.get('yaw_mrad','?')} mrad"
                    f"  |  v={r.get('speed_mm_s', '?')} mm/s")
    if used:
        ax.legend(loc="best")
    ax.set_title(label + "\n" + subtitle, fontsize=10)
    ax.set_xlabel("x (m)")
    ax.set_ylabel("y (m)")
    ax.set_aspect("equal", adjustable="datalim")
    ax.grid(alpha=0.25)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    g = p.add_mutually_exclusive_group(required=True)
    g.add_argument("--csv", type=Path)
    g.add_argument("--port")
    p.add_argument("--save", type=Path, help="Headless PNG from --csv")
    p.add_argument("--baud", type=int, default=115200)
    a = p.parse_args()
    if a.port and a.save:
        p.error("use --csv for a saved image")
    if a.save and a.save.exists():
        p.error("refusing to replace output image")
    import matplotlib
    if a.save:
        matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    fig,ax = plt.subplots(figsize=(7,5))
    if a.csv:
        with a.csv.open(encoding="utf-8-sig", newline="") as f:
            data = csv.DictReader(f)
            if not {"t_ms","x_mm","y_mm","mode"} <= set(data.fieldnames or []):
                p.error("expected captured M3 telemetry or one synthetic trace, not a summary")
            plot_rows(ax, data, a.csv.name)
        fig.tight_layout()
        if a.save:
            fig.savefig(a.save, dpi=140)
        else:
            plt.show()
    else:
        from matplotlib.animation import FuncAnimation
        rows = deque(maxlen=3000)
        decoder = PacketReader()
        # Serial exclusively owned by this process. For the report, capture first,
        # then plot its CSV. Use two physical ports only for independent sessions.
        with open_port(a.port, a.baud, 0) as port:
            def update(_):
                n = min(port.in_waiting, 8192)
                if n:
                    rows.extend(decoder.feed(port.read(n)))
                plot_rows(ax, rows, a.port + " | live serial (last 3000 samples)")
            anim = FuncAnimation(fig, update, interval=250, cache_frame_data=False)
            plt.show()
            del anim


if __name__ == "__main__":
    main()
