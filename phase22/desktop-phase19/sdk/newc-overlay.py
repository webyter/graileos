#!/usr/bin/env python3
"""Write a reproducible, root-owned, regular/directory/symlink-only overlay."""
import pathlib, stat, sys

base = pathlib.Path(sys.argv[1]).resolve(strict=True)
out = sys.stdout.buffer
def item(i, name, mode, data):
    encoded = name.encode('utf-8') + b'\0'
    fields = (i, mode, 0, 0, 1, 0, len(data), 0, 0, 0, 0, len(encoded), 0)
    out.write(b'070701' + ''.join(f'{v:08x}' for v in fields).encode('ascii'))
    out.write(encoded)
    out.write(b'\0' * (-(110 + len(encoded)) % 4))
    out.write(data)
    out.write(b'\0' * (-len(data) % 4))
for index, path in enumerate(sorted(base.rglob('*')), 1):
    mode = path.lstat().st_mode & ~(stat.S_ISUID | stat.S_ISGID)
    if stat.S_ISLNK(mode):
        data = path.readlink().as_posix().encode('utf-8')
    elif stat.S_ISDIR(mode):
        data = b''
    elif stat.S_ISREG(mode):
        data = path.read_bytes()
    else:
        raise ValueError(f'unsupported overlay entry: {path}')
    item(index, path.relative_to(base).as_posix(), mode, data)
item(0, 'TRAILER!!!', 0, b'')
