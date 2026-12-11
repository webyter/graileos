# GraileOS Tide Phase 22 rebuild checkpoint

This small tree contains the source and scripts for the **Phase 22 compatibility layer**. It builds three real GraileOS executables: graileapp, grailedoctor and grailepointer-info. It does not include the previous desktop, a full SDK or a binary ISO. It is independent of the source archive's generated caches.

## Requirements

- Linux x86-64 host with Python 3.11+, a host C compiler, GNU gzip and GNU readelf.
- GraileOS's source-built x86-64 glibc SDK, including X11/XInput2 target headers and libraries. Pass its host/bin directory. The checkpoint was rebuilt using GCC 15.3.0 targeting x86_64-buildroot-linux-gnu.
- ISO path only: xorriso and grub-script-check, and the exact Phase 20 preview ISO. The Phase 20 image is a pinned binary input; this path is not yet a clean-room rebuild of the kernel and desktop from source.
- QEMU and OVMF for UEFI smoke tests. None of these host tools is installed in the GraileOS guest.

## Build

From any fresh copy of this source directory, with the SDK available:

```sh
python3 build-phase22.py --toolchain /path/to/sdk/host/bin \
    --match-checkpoint /path/to/new/tide22-preview.cpio.gz

python3 build-phase22.py --toolchain /path/to/sdk/host/bin \
    --baseline /path/to/Phase-20-Live-Preview.iso \
    --match-checkpoint /path/to/new/GraileOS-Phase22-Rebuilt-QA.iso
```

Without `--match-checkpoint`, an edited layer is permitted; the script still verifies the ELF architecture, loader and expected library set. Existing output is never overwritten, and intermediate build files are removed on exit. The ISO path replays the existing boot layout and normalizes new media timestamps. Do not substitute an older or altered base.

## Verification

- Pinned Phase 20 base: `38bb0f343be5bb8b271852131cb54aaa7ed5fb75d565b72d5435fed52946c99f`.
- Rebuilt layer: `815de8db5440bdafd2df8012e5f7dc851c31d492acd755dc3ef4f28a9614de1b`, byte-identical to the existing Phase 22 layer.
- Two rebuilt ISOs (xorriso 1.5.6 and GRUB script checker 2.12): `f2c0bdeb4669da51c81c4c1f95d2a7b474da335bc84231cde8070b82d5ba12a8`; compared byte by byte, and a third build from a fresh local Git clone matched. This is not the original published Phase 22 ISO hash.
- The first rebuilt ISO booted through OVMF/GRUB into Tide. The desktop capture and serial log are not included in this public source tree. BIOS boot metadata was retained, but BIOS execution and physical hardware were not tested.
- Tampered base and existing output were rejected; the rejected attempts did not create or change outputs.
- This work does not add GraileDroid or GraileBrowser to the Phase 22 ISO; it does not promote a new release.

Remaining bootstrap work: make a documented SDK build/export and reconstruct the
Phase 20 baseline from source with pinned tool versions. This handoff verifies an
incremental build with the existing SDK, not a complete fresh-host bootstrap.

Separate installed-system check: the Phase 22 source-checkpoint installer
populated a new regular-file GPT/ext4 disk using the same, byte-identical
compatibility layer. The VM booted that disk through OVMF with no CD, ISO,
host disk, direct kernel or direct initrd attached. Serial recorded
`GRAILE_LOGIN_ACCEPTED` before the UID 1000 desktop and
`TIDE_NATIVE_DESKTOP_READY`. This was an authenticated disk-only boot,
not a new persistence, graphical-installer or sudo test.

The public repository contains this incremental source path and its exact Phase 22 overlay, not all files required for a full ISO build. The baseline ISO and SDK are separate inputs.
