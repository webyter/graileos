# Phase 22 ISO file subset

These files were extracted from the existing Phase 22 live-preview ISO.
This directory is not a bootable ISO, is not a new release, and is missing
the earlier boot layers and kernel. GRUB configuration shows the original
boot chain; the Phase 22 layer is the exact artifact built by
[the rebuild checkpoint](../README.md).

```text
815de8db5440bdafd2df8012e5f7dc851c31d492acd755dc3ef4f28a9614de1b  boot/tide22-preview.cpio.gz
b605eba2a883c3e860492bf2d2ababf564d922c602a08ef9bc62152b9b4c3908  boot/grub/grub.cfg
f7a69b44ead2d331d6e4a6ec6d4f0488f04840c1770dff48dae591ad3f0e06f8  boot/graileos-media.id
```
