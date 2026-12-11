# GraileOS Tide

GraileOS Tide is an independent, source-built Linux operating system for x86-64 PCs. Tide is its desktop environment. The operating system is not based on another distribution.

**Development preview.** No stable release or installable image is published here yet.

| Component | Verified so far |
| --- | --- |
| Installed system | GraileOS booted from an ext4 virtual disk with installation media detached. |
| GraileBrowser | The non-Chromium WebKitGTK frontend ran as an ordinary user inside GraileOS. Local HTTPS, JavaScript, WebAssembly, tab workflows, and invalid-certificate rejection passed in VM tests. |
| GraileDroid | Android Package Manager listed packages during a test boot. Full Android boot and APK execution remain unverified. |
| Hardware | These results are from QEMU. Physical hardware compatibility is not yet verified. |

This repository is intended for reviewed source, build recipes, and reproducible test instructions. Build caches, VM disks, signing keys, credentials, and private test data are excluded.

[Phase 22 build source and instructions](phase22/README.md) · [Extracted ISO file subset](phase22/iso-extracted/README.md)
