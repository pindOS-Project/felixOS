#!/usr/bin/env python3
"""Build a newc-format cpio archive from a directory tree (deterministic)."""
import os, sys

def pad(f, n=4):
    while f.tell() % n:
        f.write(b'\0')

def entry(f, name, data=b'', mode=0o100644):
    hdr = b'070701'
    fields = [
        b'00000000',                      # ino (ignored by our parser)
        b'%08X' % mode,                   # mode: 0100644 file / 0040755 dir
        b'00000000', b'00000000',         # uid, gid
        b'00000001',                      # nlink
        b'00000000',                      # mtime
        b'%08X' % len(data),              # filesize
        b'00000000',                      # devmajor
        b'00000000',                      # devminor
        b'00000000',                      # rdevmajor
        b'00000000',                      # rdevminor
        b'%08X' % (len(name) + 1),        # namesize
        b'00000000',                      # check
    ]
    f.write(hdr + b''.join(fields))
    f.write(name.encode() + b'\0')
    pad(f)
    f.write(data)
    pad(f)

def main(src, out):
    with open(out, 'wb') as f:
        names = []
        for root, dirs, files in os.walk(src):
            rel = os.path.relpath(root, src)
            if rel == '.':
                names.append(('', True, None, None))
            else:
                names.append((rel.replace(os.sep, '/'), True, None, None))
            for d in sorted(dirs):
                rel_d = os.path.relpath(os.path.join(root, d), src)
                names.append((rel_d.replace(os.sep, '/'), True, None, None))
            for fn in sorted(files):
                full = os.path.join(root, fn)
                rel_f = os.path.relpath(full, src).replace(os.sep, '/')
                with open(full, 'rb') as rf:
                    names.append((rel_f, False, rf.read(), full))
        seen = set()
        for rel, is_dir, data, full in sorted(names):
            if rel in seen:
                continue
            seen.add(rel)
            path = '/' + rel if rel else '/'
            if is_dir:
                entry(f, path, b'', 0o0040755)
            else:
                entry(f, path, data, 0o100644)
        entry(f, 'TRAILER!!!', b'', 0o0)

if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
