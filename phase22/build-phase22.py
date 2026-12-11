#!/usr/bin/env python3
"""Build the Phase 22 source layer and optionally assemble its live ISO."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent
BASE_SHA = "38bb0f343be5bb8b271852131cb54aaa7ed5fb75d565b72d5435fed52946c99f"
LAYER_SHA = "815de8db5440bdafd2df8012e5f7dc851c31d492acd755dc3ef4f28a9614de1b"
INTERPRETER = "/lib64/ld-linux-x86-64.so.2"
DEPS = {"graileapp": {"libc.so.6"}, "grailedoctor": {"libc.so.6"},
        "grailepointer-info": {"libc.so.6", "libXi.so.6", "libX11.so.6"}}


def digest(path):
    with path.open("rb") as data:
        return hashlib.file_digest(data, "sha256").hexdigest()


def run(*args, **kwargs):
    return subprocess.run(args, check=True, timeout=300, **kwargs)


def verify_abi(path):
    result = run("readelf", "-W", "-h", "-l", "-d", path,
                 text=True, capture_output=True, env={**os.environ, "LC_ALL": "C"})
    elf = result.stdout
    if not (re.search(r"Class:\s+ELF64", elf)
            and re.search(r"Data:.*little endian", elf)
            and re.search(r"Machine:\s+Advanced Micro Devices X86-64", elf)
            and "[Requesting program interpreter: " + INTERPRETER + "]" in elf
            and not re.search(r"\((?:RPATH|RUNPATH)\)", elf)
            and set(re.findall(r"\(NEEDED\).*Shared library: \[([^\]]+)\]", elf)) == DEPS[path.name]):
        raise ValueError("Unexpected target ABI, libraries or search path: " + path.name)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--toolchain", type=Path, required=True, help="GraileOS SDK host/bin")
    parser.add_argument("--baseline", type=Path, help="Exact Phase 20 ISO; omit for overlay-only")
    parser.add_argument("--match-checkpoint", action="store_true", help="Require released layer hash")
    parser.add_argument("output", type=Path, help="New output (.iso or .cpio.gz)")
    args = parser.parse_args()
    out = args.output.absolute()
    try:
        if os.path.lexists(out):
            parser.error("Output already exists; will not overwrite it")
        if not out.parent.is_dir():
            parser.error("Output parent directory does not exist")
        expected = ".iso" if args.baseline else ".cpio.gz"
        if not out.name.endswith(expected):
            parser.error("Output must end in " + expected)
        if args.baseline:
            if not args.baseline.is_file() or digest(args.baseline) != BASE_SHA:
                parser.error("Phase 20 baseline checksum mismatch")
        sdk = args.toolchain.resolve(strict=True)
        gcc = sdk / "x86_64-linux-gcc"
        for name in ("readelf", "sh", "gzip", *(("xorriso", "grub-script-check") if args.baseline else ())):
            if shutil.which(name) is None:
                parser.error("Required host tool not found: " + name)
        if not gcc.is_file() or not os.access(gcc, os.X_OK):
            parser.error("GraileOS SDK compiler is missing: " + str(gcc))
        run(gcc, "-dumpmachine")
        run(gcc, "-dumpfullversion")
        with tempfile.TemporaryDirectory(dir=out.parent, prefix=".phase22-build-") as work:
            work = Path(work)
            stage = work / "stage"
            env = {**os.environ, "TOOLCHAIN": str(sdk)}
            run("sh", ROOT / "desktop-phase22/app/build.sh", stage, env=env)
            bindir = stage / "usr/bin"
            run(gcc, "-std=c11", "-Os", "-Wall", "-Wextra", "-Werror", "-o",
                bindir / "grailepointer-info", ROOT / "desktop-phase22/cursor/pointer-info.c",
                "-lXi", "-lX11", env=env)
            for name in DEPS:
                verify_abi(bindir / name)
            raw = work / "overlay.cpio"
            with raw.open("xb") as dst:
                run("python3", ROOT / "desktop-phase19/sdk/newc-overlay.py", stage, stdout=dst)
            layer = work / "tide22-preview.cpio.gz"
            with raw.open("rb") as src, layer.open("xb") as dst:
                run("gzip", "-n", stdin=src, stdout=dst)
            actual = digest(layer)
            print("Overlay SHA-256:", actual, flush=True)
            if args.match_checkpoint and actual != LAYER_SHA:
                parser.error("Overlay differs from the published Phase 22 checkpoint")
            final = layer
            if args.baseline:
                final = work / "preview.iso"
                run("python3", ROOT / "desktop-phase22/qa/build-live-media.py",
                    args.baseline, layer, final,
                    env={**env, "SOURCE_DATE_EPOCH": "1765324800", "TZ": "UTC", "LC_ALL": "C"})
            os.link(final, out)  # atomic no-replace on the same filesystem
            print("Output SHA-256:", digest(out), out)
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        parser.exit(1, f"Build failed: {exc}\n")


if __name__ == "__main__":
    main()
