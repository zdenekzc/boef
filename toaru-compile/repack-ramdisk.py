#!/usr/bin/env python3
"""repack-ramdisk.py - the ramdisk of ToaruOS (a tar of its root file system) with some files
replaced or added.

    python3 repack-ramdisk.py IN.tgz OUT.tgz TREE

Every file of the directory TREE (mod/ata.ko, bin/cat, lib/libc.so ...) takes the place of the
member of the same path in IN.tgz, with the owner, the mode and the time of that member; a
file that IN.tgz does not have is added with the mode of the file and the owner of the
directory it goes to. The other members are copied as they are. (The archive is not
compressed, as the ramdisk.tgz that build-kernel.sh takes out of the ISO.)
"""
import os, sys, tarfile

if len(sys.argv) != 4:
    sys.exit(__doc__)
src, dst, tree = sys.argv[1:]
new = {}
for d, _, files in os.walk(tree):
    for f in files:
        p = os.path.join(d, f)
        new[os.path.relpath(p, tree)] = p

replaced, added = 0, 0
with tarfile.open(src) as tin, tarfile.open(dst, "w", format=tarfile.USTAR_FORMAT) as tout:
    owners = {}
    for m in tin.getmembers():
        name = m.name.lstrip("/")
        if m.isdir():
            owners[name.rstrip("/")] = (m.uid, m.gid, m.uname, m.gname, m.mtime)
        if m.isfile() and name in new:
            path = new.pop(name)
            m.size = os.path.getsize(path)
            with open(path, "rb") as f:
                tout.addfile(m, f)
            replaced += 1
        elif m.isfile():
            tout.addfile(m, tin.extractfile(m))
        else:
            tout.addfile(m)
    for name, path in sorted(new.items()):
        # (the directories of a new file that the archive does not have: members of their own)
        parts = os.path.dirname(name).split("/") if os.path.dirname(name) else []
        for k in range(1, len(parts) + 1):
            d = "/".join(parts[:k])
            if d not in owners:
                owners[d] = owners.get(os.path.dirname(d), owners.get("", (0, 0, "root", "root", 0)))
                dm = tarfile.TarInfo(d + "/")
                dm.type = tarfile.DIRTYPE
                dm.mode = 0o755
                dm.uid, dm.gid, dm.uname, dm.gname, dm.mtime = owners[d]
                tout.addfile(dm)
        m = tarfile.TarInfo(name)
        m.size = os.path.getsize(path)
        m.mode = os.stat(path).st_mode & 0o777
        m.uid, m.gid, m.uname, m.gname, m.mtime = owners.get(os.path.dirname(name), (0, 0, "root", "root", 0))
        with open(path, "rb") as f:
            tout.addfile(m, f)
        added += 1
print("repack-ramdisk.py: %s - %d files replaced, %d added" % (dst, replaced, added))
