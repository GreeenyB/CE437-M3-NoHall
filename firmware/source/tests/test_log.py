import sys
from pathlib import Path
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
import benchlog as b

class LogTests(unittest.TestCase):
    a="1,50,0,1,131,1000,1,2,0,0,0,0,0,0,45,1"
    z="2,100,3,1,-131,-1000,1,52,0,0,0,0,0,0,45,1"
    no="3,150,3,0,,,0,2600,,,0,0,0,1,45,1"
    def check(self, rows,**kwargs):
        with tempfile.TemporaryDirectory() as td:
            p=Path(td)/"x.csv"
            p.write_text(",".join(b.HEADER)+"\n"+"\n".join(rows)+"\n",encoding="ascii")
            return b.inspect_file(p,**kwargs)
    def test_sequence_and_sensors(self):self.assertIn("2 rows",self.check([self.a,self.z],sensors=True))
    def test_absent_is_not_zero(self):self.assertIn("imu_ok=2",self.check([self.a,self.z,self.no]))
    def test_repeated(self):
        with self.assertRaises(ValueError):self.check([self.a,self.a])
    def test_gap(self):
        with self.assertRaises(ValueError):self.check([self.a,self.no])
    def test_backward_time(self):
        with self.assertRaises(ValueError):self.check([self.a,self.z.replace("100,3","40,3")])
    def test_flags(self):
        with self.assertRaises(ValueError):b.decode(self.a.replace(",1,2,0,0,",",0,2,0,0,").split(","))
    def test_short_span(self):
        with self.assertRaises(ValueError):self.check([self.a,self.z],min_span=60)
    def test_fault_counters(self):
        with self.assertRaises(ValueError):self.check([self.a,self.z,self.no],sensors=True)
    def test_unfresh(self):
        with self.assertRaises(ValueError):b.decode(self.a.replace(",1,2,0,0,",",1,2600,0,0,").split(","))
    def test_schema_consistency(self):
        header=(ROOT/"include/bench.h").read_text().split('#define BENCH_CSV_HEADER "')[1].split('"')[0]
        self.assertEqual(header,",".join(b.HEADER))

if __name__=="__main__":unittest.main()
