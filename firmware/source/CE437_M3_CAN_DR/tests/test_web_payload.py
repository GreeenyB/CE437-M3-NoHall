"""Stdlib-only host verification for the ESP32 JSON payload header."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
class WebPayloadTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cxx = os.environ.get('CXX', 'g++')
        if not shutil.which(cxx):
            raise unittest.SkipTest(f'{cxx} not available')
        with tempfile.TemporaryDirectory() as tmp:
            exe = str(Path(tmp) / ('payload.exe' if os.name == 'nt' else 'payload'))
            subprocess.run([cxx, '-std=c++11', '-Wall', '-Wextra', '-Werror',
                            str(HERE / 'test_web_payload.cpp'), '-o', exe], check=True)
            cls.rows = [json.loads(line) for line in subprocess.check_output([exe], text=True).splitlines()]
    def test_exact_schema(self):
        self.assertEqual(len(self.rows),8)
        fields = set('schema src branch t_ms seq mode x_mm y_mm yaw_mrad speed_mm_s enc_count gps_fix gps_age_ms can_ok wheel_valid unc_cm flags'.split())
        for row in self.rows:
            self.assertEqual(set(row), fields)
            self.assertEqual(row['schema'],'ce437.m3.v1')
            self.assertEqual(row['src'],'esp32')
            self.assertIsNone(row['unc_cm'])
            for k in ('gps_fix','can_ok','wheel_valid'): self.assertIs(type(row[k]),bool)
    def test_live_and_timeout(self):
        a,b,c = self.rows[:3]
        self.assertEqual((a['mode'],a['branch'],a['x_mm'],a['y_mm'],a['yaw_mrad'],a['gps_age_ms']),
                         ('OUTAGE','noHall',5000,120,20,400))
        self.assertTrue(a['can_ok'])
        self.assertFalse(b['can_ok'])
        for k in ('mode','x_mm','y_mm','yaw_mrad','gps_age_ms','flags'): self.assertIsNone(b[k])
        self.assertFalse(b['gps_fix'])
        self.assertFalse(c['can_ok']);self.assertIsNone(c['x_mm']);self.assertEqual(c['yaw_mrad'],20)
    def test_modes_and_invalid_wheel(self):
        a,b,c = self.rows[3:6]
        self.assertEqual(a['mode'],'WAIT_FIX');self.assertIsNone(a['x_mm'])
        self.assertIsNone(b['mode']);self.assertIsNone(b['x_mm']);self.assertIsNone(b['yaw_mrad'])
        self.assertEqual(c['mode'],'RECOVERY')
        self.assertIsNone(c['gps_age_ms']);self.assertIsNone(c['yaw_mrad'])
        self.assertIsNone(c['enc_count']);self.assertIsNone(c['speed_mm_s']);self.assertFalse(c['wheel_valid'])
    def test_wrap_and_bus_off(self):
        a,b=self.rows[6:]
        self.assertTrue(a['can_ok'])
        self.assertEqual((a['t_ms'],a['x_mm'],a['y_mm'],a['enc_count'],a['yaw_mrad'],a['speed_mm_s'],a['branch'],a['gps_age_ms']),
                         (4294967295,-2147483648,2147483647,-2147483648,-32768,32767,'Hall',25400))
        self.assertFalse(b['can_ok']);self.assertIsNone(b['mode']);self.assertIsNone(b['x_mm'])
if __name__ == '__main__': unittest.main()
