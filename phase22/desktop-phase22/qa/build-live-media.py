#!/usr/bin/env python3
"""Create a new additive live preview; preserve all Phase 20 entries and bytes."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import subprocess
import tempfile

p = argparse.ArgumentParser(description=__doc__)
for n in ("baseline", "overlay", "output"):
    p.add_argument(n, type=Path)
a = p.parse_args()
base, layer, out = a.baseline.resolve(strict=True), a.overlay.resolve(strict=True), a.output.absolute()
with base.open("rb") as f:
    if hashlib.file_digest(f, "sha256").hexdigest() != "38bb0f343be5bb8b271852131cb54aaa7ed5fb75d565b72d5435fed52946c99f":
        p.error("Exact verified Phase 20 live ISO required")
if os.path.lexists(out):
    p.error("Output exists")
def go(*args):
    subprocess.run(args, check=True, timeout=150)
with tempfile.TemporaryDirectory(prefix="tide22-media-") as d:
    old, new = (Path(d) / n for n in ("original.cfg", "grub.cfg"))
    go("xorriso", "-no_rc", "-osirrox", "on", "-indev", base, "-extract", "/boot/grub/grub.cfg", old)
    cfg = old.read_text()
    prev, cur = "graileos-phase20-lab", "graileos-phase22-lab"
    body = re.search(r"^menuentry .*--id " + prev + r" \{\n(.*?)^\}", cfg, re.M | re.S)
    if not body or cur in cfg:
        p.error("Expected a pristine Phase 20 menu")
    lines, added = re.subn(r"^([ \t]+initrd[ \t]+[^\n]+)$", r"\1 /boot/tide22-preview.cpio.gz",
                           body[1], count=1, flags=re.M)
    cfg, default = re.subn(r"^set default=" + prev + r"$", "set default=" + cur, cfg, flags=re.M)
    if not added or not default:
        p.error("Baseline menu is not suitable")
    new.write_text(cfg + "\nmenuentry 'GraileOS Tide Phase 22 compatibility preview' --id " +
                   cur + " {\n" + lines + "\n}\n")
    go("grub-script-check", new)
    epoch = int(os.environ.get("SOURCE_DATE_EPOCH", "0"))
    os.utime(new, (epoch, epoch))
    # Normalize the mapped file's mtime without touching the caller's overlay.
    staged_layer = Path(d) / "tide22-preview.cpio.gz"
    staged_layer.write_bytes(layer.read_bytes())
    os.utime(staged_layer, (epoch, epoch))
    go("xorriso", "-no_rc", "-indev", base, "-outdev", out, "-boot_image", "any", "replay",
       "-map", new, "/boot/grub/grub.cfg", "-map", staged_layer, "/boot/tide22-preview.cpio.gz")
with out.open("rb") as f:
    print(hashlib.file_digest(f, "sha256").hexdigest())
