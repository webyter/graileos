"""Host fixture tests for the same C source cross-built into GraileOS."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

APP = Path(sys.argv.pop(1)).resolve(strict=True)
DOCTOR = Path(sys.argv.pop(1)).resolve(strict=True)

class Inspection(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)

    def runfile(self,p,rc,token):
        a=subprocess.run([APP,"inspect",str(p)],capture_output=True,text=True,timeout=2)
        self.assertEqual(a.returncode,rc,a.stdout+a.stderr)
        self.assertIn(token,a.stdout+a.stderr)
        return a

    def test_native_real_binary(self):
        self.runfile(DOCTOR,0,"Loader path present")
        r=subprocess.run([DOCTOR,"status"],capture_output=True,text=True,timeout=2,check=True)
        self.assertIn("RAM available:",r.stdout)
        self.assertIn("Root storage available:",r.stdout)
        self.assertIn("No changes made",r.stdout)

    def test_conservative_markers(self):
        data=bytearray(DOCTOR.read_bytes())
        data[8:11]=b"AI\2"
        p=self.root/"test.AppImage";p.write_bytes(data)
        self.runfile(p,3,"Runtime not qualified")
        p=self.root/"x.apk";p.write_bytes(b"PK\3\4fixture")
        self.runfile(p,3,"ZIP with .apk extension")
        p=self.root/"x.gpk";p.write_bytes(b"PK\3\4fixture")
        self.runfile(p,3,"Not verified")
        p=self.root/"x.exe";p.write_bytes(b"MZ"+bytes(58)+struct.pack("<I",64)+b"PE\0\0")
        self.runfile(p,3,"Windows PE marker")

    def test_short_or_out_of_range_elf(self):
        data=bytearray(DOCTOR.read_bytes())
        p=self.root/"broken"
        p.write_bytes(data[:20]);self.runfile(p,2,"malformed")
        struct.pack_into("<Q",data,32,(1<<64)-8)
        p.write_bytes(data);self.runfile(p,2,"malformed")
        data=bytearray(DOCTOR.read_bytes())
        struct.pack_into("<H",data,18,183)
        p.write_bytes(data);self.runfile(p,3,"not x86-64")

    def test_links_fifo_and_empty(self):
        p=self.root/"link";p.symlink_to(DOCTOR)
        self.runfile(p,2,"regular file")
        p=self.root/"fifo";os.mkfifo(p)
        self.runfile(p,2,"regular file")
        p=self.root/"empty";p.touch()
        self.runfile(p,2,"safely inspected")

if __name__=="__main__":
    unittest.main(verbosity=2)
