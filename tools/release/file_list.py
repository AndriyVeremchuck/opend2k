#!/usr/bin/env python3
"""Writes the per-file list of a release archive: <archive>.files next to it.

    tools/release/file_list.py ARCHIVE [--name NAME] [--version V] [--prefix auto|DIR/|""] [--out FILE]

The game and the OpenD2K Launcher compare this list with the installed files and fetch only new / changed
files, as HTTP Range requests into the published zip (format: src/formats/file_list.hpp; design:
docs/art-pipeline.md "Incremental updates", docs/launcher.md). For a zip every entry gets the offset of its
stored bytes; for a .tar.gz the offsets are "-" (the list then only carries the checksums: a .tar.gz is
always downloaded whole). Prints the output path, the file count and the list's sha256.
Directories are left out; symbolic links fail for a zip (the zip readers refuse them) and are left out of a
tar list (the launcher recreates them by unpacking the whole archive).
"""

import argparse
import hashlib
import os
import struct
import sys
import tarfile
import zipfile


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def safe(path):
    parts = [p for p in path.replace("\\", "/").split("/") if p not in ("", ".")]
    if not parts or any(p == ".." or ":" in p for p in parts) or path.startswith("/"):
        return None
    if any(c in path for c in "\t\n\r\0"):
        return None
    return "/".join(parts)


def auto_prefix(names):
    tops = {n.split("/", 1)[0] for n in names}
    if len(tops) == 1 and all("/" in n for n in names):
        return tops.pop() + "/"
    return ""


def zip_entries(path):
    out = []
    with zipfile.ZipFile(path) as z, open(path, "rb") as raw:
        for info in z.infolist():
            if info.is_dir():
                continue
            name = safe(info.filename)
            if name is None:
                sys.exit("unsafe path in %s: %r" % (path, info.filename))
            mode = (info.external_attr >> 16) & 0o170777 if info.create_system == 3 else 0
            if (mode & 0o170000) == 0o120000:
                sys.exit("symbolic link in %s: %s (the zip readers refuse links)" % (path, info.filename))
            if info.compress_type not in (0, 8):
                sys.exit("%s: compression method %d (only stored / deflate)" % (info.filename, info.compress_type))
            raw.seek(info.header_offset)
            lh = raw.read(30)
            if lh[:4] != b"PK\x03\x04":
                sys.exit("%s: bad local header" % info.filename)
            name_len, extra_len = struct.unpack("<HH", lh[26:30])
            offset = info.header_offset + 30 + name_len + extra_len
            h = hashlib.sha256()
            with z.open(info) as f:
                for block in iter(lambda: f.read(1 << 20), b""):
                    h.update(block)
            out.append((name, info.file_size, h.hexdigest(), offset, info.compress_size, info.compress_type,
                        bool(mode & 0o111)))
    return out


def tar_entries(path):
    out = []
    with tarfile.open(path, "r:*") as t:
        for m in t.getmembers():
            if not m.isfile():
                continue  # folders, links (recreated by unpacking the archive)
            name = safe(m.name)
            if name is None:
                sys.exit("unsafe path in %s: %r" % (path, m.name))
            h = hashlib.sha256()
            f = t.extractfile(m)
            for block in iter(lambda: f.read(1 << 20), b""):
                h.update(block)
            out.append((name, m.size, h.hexdigest(), None, m.size, 0, bool(m.mode & 0o111)))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("archive")
    ap.add_argument("--name", default="")
    ap.add_argument("--version", default="")
    ap.add_argument("--prefix", default="auto")
    ap.add_argument("--out", default="")
    a = ap.parse_args()
    path = a.archive
    is_zip = zipfile.is_zipfile(path)
    entries = zip_entries(path) if is_zip else tar_entries(path)
    prefix = auto_prefix([e[0] for e in entries]) if a.prefix == "auto" else a.prefix
    if prefix and not prefix.endswith("/"):
        prefix += "/"
    rows = []
    seen = set()
    for name, size, sha, offset, stored, method, exe in entries:
        if not name.startswith(prefix) or name == prefix.rstrip("/"):
            continue
        rel = name[len(prefix):]
        if rel in seen:
            sys.exit("duplicate path %s" % rel)
        seen.add(rel)
        rows.append("%s\t%d\t%s\t%d\t%d\t%s\t%s" % (sha, size, "-" if offset is None else str(offset), stored, method,
                                                 "x" if exe else "-", rel))
    head = ["OpenD2K-files 1", "name=" + a.name, "version=" + a.version, "archive=" + os.path.basename(path),
            "archive_size=%d" % os.path.getsize(path), "archive_sha256=" + sha256_file(path), "prefix=" + prefix,
            "count=%d" % len(rows), ""]
    out = a.out or path + ".files"
    text = "\n".join(head + rows) + "\n"
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    print("%s\t%d files\t%s\t%d" % (out, len(rows), hashlib.sha256(text.encode("utf-8")).hexdigest(), len(text.encode("utf-8"))))


if __name__ == "__main__":
    main()
