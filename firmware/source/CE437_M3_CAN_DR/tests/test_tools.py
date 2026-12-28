"""Offline tests. No fixtures are board measurements, no third-party modules required."""
import csv
import io
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/"tools"))
import capture_serial as cap
import analyze as an


class PacketTests(unittest.TestCase):
    HEADER = b"#t_ms,x_mm,y_mm,mode,seq\r\n"

    def test_sync_chunk_and_missing_xy(self):
        d = cap.PacketReader()
        self.assertEqual(list(d.feed(b"boot\n1,2,3,1,23\n#info\n#t_ms,x_mm,")), [])
        self.assertEqual(list(d.feed(b"y_mm,mode,seq\n50,,,")), [])
        self.assertEqual(list(d.feed(b"0,1\r\n")),[dict(t_ms="50",x_mm="",y_mm="",mode="0",seq="1")])
        self.assertEqual(d.before_header,2)

    def test_bad_bytes_long_invalid_recovery(self):
        d = cap.PacketReader()
        rows = list(d.feed(self.HEADER+b"\xff\n"+b"x"*4096+b"\n50,0,0,1\n50,cat,0,1,1\n50,1,2,1,1\n"))
        self.assertEqual(d.bad,4)
        self.assertEqual(len(rows),1)

    def test_schema_switch_explicit(self):
        d = cap.PacketReader()
        self.assertEqual(list(d.feed(self.HEADER*2)), [])
        self.assertEqual(d.headers,2)
        with self.assertRaises(ValueError):
            list(d.feed(b"t_ms,x_mm,y_mm,mode,other\n"))

    def test_capture_actual_bytes_from_mock(self):
        class Port(io.BytesIO):
            @property
            def in_waiting(self): return len(self.getbuffer())-self.tell()
        with tempfile.TemporaryDirectory() as td:
            out = Path(td)/"capture.csv"
            with patch.object(cap,"open_port",return_value=Port(self.HEADER+b"50,100,200,2,5\r\n")):
                self.assertEqual(cap.capture("MOCK",out,0.02),1)
            self.assertEqual(out.with_suffix(".raw.log").read_bytes(),self.HEADER+b"50,100,200,2,5\r\n")
            self.assertEqual(out.read_text().splitlines(),["t_ms,x_mm,y_mm,mode,seq","50,100,200,2,5"])
            with self.assertRaises(FileExistsError): cap.capture("MOCK",out,1)

    def test_raw_output_must_be_fresh_and_distinct(self):
        with tempfile.TemporaryDirectory() as td:
            out=Path(td)/"sample.csv"
            raw=Path(td)/"sample.raw"
            with self.assertRaises(ValueError): cap.capture("MOCK",out,1,raw=out)
            raw.touch()
            with self.assertRaises(FileExistsError): cap.capture("MOCK",out,1,raw=raw)
            self.assertFalse(out.exists())


class AnalysisTests(unittest.TestCase):
    def test_independent_calibration(self):
        with tempfile.TemporaryDirectory() as td:
            f = Path(td)/"input.csv"
            dest = Path(td)/"out.csv"
            f.write_text("run_id,phase,d_ref_mm,ticks\na,cal,500,10\nb,cal,255,5\nc,test_same,250,5\nd,test_any,22,0\n")
            rows = an.rig(f,dest)
            self.assertEqual(len(rows),2)
            self.assertAlmostEqual(rows[0]["mm_per_tick"],755/15)
            self.assertEqual(rows[0]["meets_10pct"],1)
            self.assertEqual(rows[1]["meets_10pct"],"")
            self.assertEqual(rows[1]["error_pct"],100)
            with self.assertRaises(FileExistsError): an.rig(f,dest)

    def test_reject_missing_or_nonfinite_calibration(self):
        with tempfile.TemporaryDirectory() as td:
            f=Path(td)/"in.csv"
            for line in ["a,test_same,500,10","a,cal,nan,10","a,cal,500,0","a,cal,100,2"]:
                f.write_text("run_id,phase,d_ref_mm,ticks\n"+line+"\n")
                with self.assertRaises(ValueError): an.rig(f,None)

    def test_replay_six_synthetic_comparisons_use_precorrection(self):
        with tempfile.TemporaryDirectory() as td:
            dest=Path(td)
            subprocess.run([sys.executable,str(ROOT/"tools/analyze.py"),"replay","--out-dir",str(dest)],check=True)
            with (dest/"summary_synthetic.csv").open(newline="") as f:
                rows=list(csv.DictReader(f))
            self.assertEqual(len(rows),6)
            for r in rows:
                s, route = int(r["mask_s"]),r["route"]
                self.assertIn(s,(5,10,20))
                self.assertEqual(int(r["recovery_t_ms"]),2000+1000*s)
                self.assertEqual(r["source"],"SYNTHETIC_HOST")
                self.assertEqual(r["dr_beats_hold"],"1")
                # Cố ý tạo lệch xung + bias gyro; không được che mất khi chấm x/y đã snap.
                self.assertGreater(float(r["dr_error_m"]),0.01)
                self.assertLess(float(r["dr_error_m"]),float(r["hold_error_m"]))
                with (dest/f"synthetic_{route}_{s}s.csv").open(newline="") as f:
                    trace=list(csv.DictReader(f))
                masked=[v for v in trace if v["mask"]=="1"]
                self.assertEqual(len(masked),s*20)
                self.assertTrue(all(v["gps_used"]=="0" and v["mode"]=="OUTAGE" for v in masked))
                rec=[v for v in trace if v["recovery"]=="1"]
                self.assertEqual(len(rec),1)
                self.assertAlmostEqual(float(rec[0]["pre_x_m"]),float(r["pre_x_m"]))
            self.assertEqual({(r["route"],r["mask_s"]) for r in rows},
                             {(a,str(b)) for a in ("straight","L") for b in (5,10,20)})


if __name__ == "__main__":
    unittest.main()
