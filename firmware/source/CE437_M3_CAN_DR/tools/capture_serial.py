#!/usr/bin/env python3
"""Capture a single board's *actual* 115200-baud CSV. Never synthesizes lost rows."""
import argparse
import csv
import math
import re
import sys
import time
from pathlib import Path

REQUIRED = {"t_ms", "x_mm", "y_mm", "mode"}


class PacketReader:
    """Keep split lines until LF; discard one whole overlong/corrupt line, not its suffix."""
    def __init__(self):
        self.fields = None
        self.buf = bytearray()
        self.dropping = False
        self.bad = self.before_header = self.headers = 0

    def feed(self, chunk):
        for byte in chunk:
            if byte != 10:
                if not self.dropping:
                    if len(self.buf) >= 1024:
                        self.dropping = True
                        self.buf.clear()
                    else:
                        self.buf.append(byte)
                continue
            if self.dropping:
                self.bad += 1
                self.dropping = False
                continue
            raw = bytes(self.buf).rstrip(b"\r")
            self.buf.clear()
            try:
                line = raw.decode("ascii").strip()
            except UnicodeDecodeError:
                self.bad += 1
                continue
            if not line:
                continue
            cells = [v.strip() for v in line.lstrip("# ").split(",")]
            if (REQUIRED <= set(cells) and len(cells) == len(set(cells))
                    and all(re.fullmatch(r"[A-Za-z_]\w*", v) for v in cells)):
                if self.fields is not None and self.fields != cells:
                    raise ValueError("CSV schema changed during capture. Keep one board per file.")
                self.fields = cells
                self.headers += 1
                continue
            if line.startswith("#"):
                continue
            if self.fields is None:
                self.before_header += 1
                continue
            if len(cells) != len(self.fields):
                self.bad += 1
                continue
            row = dict(zip(self.fields, cells))
            try:
                if not 0 <= int(row["t_ms"]) <= 4294967295:
                    raise ValueError("invalid MCU timestamp")
                for k in ("x_mm", "y_mm"):
                    if row[k] != "":
                        int(row[k])
            except ValueError:
                self.bad += 1
                continue
            yield row


def open_port(name, baud, timeout):
    try:
        import serial
    except ImportError:
        raise ValueError("Install pyserial: python -m pip install pyserial") from None
    return serial.serial_for_url(name, baudrate=baud, timeout=timeout)


def capture(port, output, seconds, baud=115200, raw=None):
    if not math.isfinite(seconds) or seconds <= 0:
        raise ValueError("--seconds must be positive")
    raw = raw or output.with_suffix(".raw.log")
    if output.resolve() == raw.resolve():
        raise ValueError("CSV and raw serial paths must differ")
    for path in (output, raw):
        if path.exists():
            raise FileExistsError(f"Refusing to replace {path}")
    reader = PacketReader()
    count = 0
    # Không gọi reset_input_buffer(): header lúc ESP boot có thể đang chờ sẵn.
    with (open_port(port, baud, 0.10) as link,
          output.open("x", encoding="utf-8", newline="") as fp, raw.open("xb") as log):
        writer = None
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            chunk = link.read(max(1, min(4096, link.in_waiting)))
            log.write(chunk)  # Lưu bằng chứng nguyên từng byte, gồm #NMEA/#DIAG/#REC và lỗi.
            for row in reader.feed(chunk):
                if writer is None:
                    writer = csv.DictWriter(fp, fieldnames=reader.fields)
                    writer.writeheader()
                writer.writerow(row)
                count += 1
    print(f"rows={count} header_lines={reader.headers} bad_lines={reader.bad} "
          f"before_header={reader.before_header} trailing_bytes={len(reader.buf)}", file=sys.stderr)
    if not count:
        raise ValueError("No CSV rows. Check baud, COM owner and header; reset target AFTER opening capture.")
    return count


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--port", required=True)
    p.add_argument("--output", required=True, type=Path)
    p.add_argument("--raw-output", "--raw", dest="raw", type=Path, help="Raw serial log (default: <stem>.raw.log)")
    p.add_argument("--seconds", type=float, default=60)
    p.add_argument("--baud", type=int, default=115200)
    a = p.parse_args()
    try:
        capture(a.port, a.output, a.seconds, a.baud, a.raw)
    except (ValueError, OSError) as e:
        p.exit(2, f"capture: {e}\n")


if __name__ == "__main__":
    main()
