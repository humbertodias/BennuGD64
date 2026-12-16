#!/usr/bin/env python3
"""Replace the RomFS inside a BennuGD64 Switch NRO with a game tree."""

import argparse
import os
import shutil
import struct
import sys
import tempfile

ROMFS_ENTRY_EMPTY = 0xFFFFFFFF
ROMFS_FILE_PARTITION = 0x200


def _align(value, alignment):
    return (value + alignment - 1) & ~(alignment - 1)


def _hash_count(num_entries):
    if num_entries < 3:
        return 3
    if num_entries < 19:
        return num_entries | 1
    count = num_entries
    while any(count % prime == 0 for prime in (2, 3, 5, 7, 11, 13, 17)):
        count += 1
    return count


def _path_hash(parent, name, count):
    digest = (parent ^ 123456789) & 0xFFFFFFFF
    for byte in name:
        digest = ((digest >> 5) | (digest << 27)) & 0xFFFFFFFF
        digest ^= byte
    return digest % count


def _entry_span(name_len, header):
    return header + _align(name_len, 4)


def _collect(root_dir):
    root = {"name": b"", "rel": "", "dirs": [], "files": []}
    dirs = [root]
    files = []

    for dirpath, dirnames, filenames in os.walk(root_dir):
        dirnames.sort()
        filenames.sort()
        rel = os.path.relpath(dirpath, root_dir)
        node = root if rel == "." else _lookup_dir(root, rel)
        for dirname in dirnames:
            child = {"name": dirname.encode(), "rel": _join(rel, dirname), "dirs": [], "files": []}
            node["dirs"].append(child)
            dirs.append(child)
        for filename in filenames:
            path = os.path.join(dirpath, filename)
            child = {
                "name": filename.encode(),
                "rel": _join(rel, filename),
                "path": path,
                "size": os.path.getsize(path),
            }
            node["files"].append(child)
            files.append(child)

    dirs.sort(key=lambda item: item["rel"])
    files.sort(key=lambda item: item["rel"])
    return root, dirs, files


def _join(parent, name):
    if parent in ("", "."):
        return name
    return parent + "/" + name


def _lookup_dir(root, rel):
    node = root
    for part in rel.split("/"):
        node = next(child for child in node["dirs"] if child["name"] == part.encode())
    return node


def build_romfs(root_dir):
    """Build a libnx RomFS image the same way devkitPro build_romfs does."""
    root, dirs, files = _collect(root_dir)

    offset = 0
    for directory in dirs:
        directory["off"] = offset
        offset += _entry_span(len(directory["name"]), 0x18)
    dir_table_size = offset

    offset = 0
    for entry in files:
        entry["off"] = offset
        offset += _entry_span(len(entry["name"]), 0x20)
    file_table_size = offset

    cursor = 0
    for entry in files:
        cursor = _align(cursor, 0x10)
        entry["data_off"] = cursor
        cursor += entry["size"]

    dir_buckets = _hash_count(len(dirs))
    file_buckets = _hash_count(len(files)) if files else _hash_count(0)
    dir_hash = [ROMFS_ENTRY_EMPTY] * dir_buckets
    file_hash = [ROMFS_ENTRY_EMPTY] * file_buckets

    def link(children):
        ordered = sorted(children, key=lambda item: item["name"])
        for current, nxt in zip(ordered, ordered[1:]):
            current["sibling"] = nxt
        if ordered:
            ordered[-1]["sibling"] = None
        return ordered[0] if ordered else None

    for directory in dirs:
        directory["child"] = link(directory["dirs"])
        directory["file"] = link(directory["files"])

    for directory in dirs:
        parent_off = 0 if directory is root else directory_parent(root, directory)["off"]
        directory["hash"] = dir_hash[_path_hash(parent_off, directory["name"], dir_buckets)]
        dir_hash[_path_hash(parent_off, directory["name"], dir_buckets)] = directory["off"]

    for entry in files:
        parent_off = file_parent(root, entry)["off"]
        bucket = _path_hash(parent_off, entry["name"], file_buckets)
        entry["hash"] = file_hash[bucket]
        entry["parent_off"] = parent_off
        file_hash[bucket] = entry["off"]

    dir_hash_off = _align(cursor + ROMFS_FILE_PARTITION, 4)
    dir_table_off = dir_hash_off + 4 * dir_buckets
    file_hash_off = dir_table_off + dir_table_size
    file_table_off = file_hash_off + 4 * file_buckets
    total = file_table_off + file_table_size
    image = bytearray(total)

    header = struct.pack(
        "<10Q",
        0x50,
        dir_hash_off,
        4 * dir_buckets,
        dir_table_off,
        dir_table_size,
        file_hash_off,
        4 * file_buckets,
        file_table_off,
        file_table_size,
        ROMFS_FILE_PARTITION,
    )
    image[: len(header)] = header

    for entry in files:
        with open(entry["path"], "rb") as handle:
            blob = handle.read()
        start = ROMFS_FILE_PARTITION + entry["data_off"]
        image[start : start + len(blob)] = blob

    for index, value in enumerate(dir_hash):
        struct.pack_into("<I", image, dir_hash_off + 4 * index, value)
    for index, value in enumerate(file_hash):
        struct.pack_into("<I", image, file_hash_off + 4 * index, value)

    for directory in dirs:
        parent = root if directory is root else directory_parent(root, directory)
        sibling = directory.get("sibling")
        child = directory.get("child")
        first_file = directory.get("file")
        struct.pack_into(
            "<6I",
            image,
            dir_table_off + directory["off"],
            parent["off"],
            sibling["off"] if sibling else ROMFS_ENTRY_EMPTY,
            child["off"] if child else ROMFS_ENTRY_EMPTY,
            first_file["off"] if first_file else ROMFS_ENTRY_EMPTY,
            directory["hash"],
            len(directory["name"]),
        )
        name_at = dir_table_off + directory["off"] + 24
        image[name_at : name_at + len(directory["name"])] = directory["name"]

    for entry in files:
        sibling = entry.get("sibling")
        struct.pack_into(
            "<IIQQII",
            image,
            file_table_off + entry["off"],
            entry["parent_off"],
            sibling["off"] if sibling else ROMFS_ENTRY_EMPTY,
            entry["data_off"],
            entry["size"],
            entry["hash"],
            len(entry["name"]),
        )
        name_at = file_table_off + entry["off"] + 32
        image[name_at : name_at + len(entry["name"])] = entry["name"]

    return bytes(image)


def directory_parent(root, directory):
    parent_rel = directory["rel"].rsplit("/", 1)[0] if "/" in directory["rel"] else ""
    if parent_rel == "":
        return root
    return _lookup_dir(root, parent_rel)


def file_parent(root, entry):
    parent_rel = entry["rel"].rsplit("/", 1)[0] if "/" in entry["rel"] else ""
    if parent_rel == "":
        return root
    return _lookup_dir(root, parent_rel)


def _set_nacp_name(nacp, title):
    encoded = title.encode()
    if len(encoded) >= 0x200:
        raise SystemExit("NACP title is too long")
    for language in range(16):
        start = language * 0x300
        nacp[start : start + 0x200] = b"\x00" * 0x200
        nacp[start : start + len(encoded)] = encoded


def _read_root_file(data, filename):
    """Return one RomFS root file from an NRO, or None."""
    if data[0x10:0x14] != b"NRO0":
        return None
    nro_size = struct.unpack_from("<I", data, 0x18)[0]
    if nro_size + 4 > len(data) or data[nro_size : nro_size + 4] != b"ASET":
        return None
    _, _, _, _, rom_off, rom_size = struct.unpack_from("<6Q", data, nro_size + 8)
    rom = data[nro_size + rom_off : nro_size + rom_off + rom_size]
    if len(rom) < 0x50:
        return None
    _, _, _, _, _, _, _, file_table_off, file_table_size, file_data_off = struct.unpack_from("<10Q", rom, 0)
    target = filename.encode()
    offset = file_table_off
    end = file_table_off + file_table_size
    while offset + 32 <= end:
        parent, _, data_off, data_size, _, name_len = struct.unpack_from("<IIQQII", rom, offset)
        name = rom[offset + 32 : offset + 32 + name_len]
        if parent == 0 and name == target:
            start = file_data_off + data_off
            return bytes(rom[start : start + data_size])
        offset += 32 + _align(name_len, 4)
    return None


def _copy_into(path, target):
    if os.path.isdir(path):
        shutil.copytree(path, target)
    else:
        shutil.copy2(path, target)


def _stage(dest, paths, roots, dcb, key2joy):
    for root in roots:
        if not os.path.isdir(root):
            raise SystemExit("not a directory: %s" % root)
        for name in sorted(os.listdir(root)):
            if name == ".DS_Store":
                continue
            _copy_into(os.path.join(root, name), os.path.join(dest, name))
    for path in paths:
        if not os.path.exists(path):
            raise SystemExit("not found: %s" % path)
        _copy_into(path, os.path.join(dest, os.path.basename(os.path.normpath(path))))
    if dcb:
        shutil.copy2(dcb, os.path.join(dest, "main.dcb"))
    cfg = os.path.join(dest, "key2joy.cfg")
    if key2joy is not None and not os.path.exists(cfg):
        with open(cfg, "wb") as handle:
            handle.write(key2joy)
    if not os.path.isfile(os.path.join(dest, "main.dcb")):
        raise SystemExit("pass --dcb or include main.dcb in the game files")


def repack(nro_path, out_path, paths, roots, dcb, title):
    with open(nro_path, "rb") as handle:
        data = handle.read()
    if data[0x10:0x14] != b"NRO0":
        raise SystemExit("%s is not a Switch NRO" % nro_path)
    nro_size = struct.unpack_from("<I", data, 0x18)[0]
    if data[nro_size : nro_size + 4] != b"ASET":
        raise SystemExit("%s has no asset section" % nro_path)

    icon_off, icon_size, nacp_off, nacp_size, _, _ = struct.unpack_from("<6Q", data, nro_size + 8)
    icon = data[nro_size + icon_off : nro_size + icon_off + icon_size]
    nacp = bytearray(data[nro_size + nacp_off : nro_size + nacp_off + nacp_size])
    if title:
        _set_nacp_name(nacp, title)

    staging = tempfile.mkdtemp(prefix="bennugd-repack-")
    try:
        _stage(staging, paths, roots, dcb, _read_root_file(data, "key2joy.cfg"))
        romfs = build_romfs(staging)
    finally:
        shutil.rmtree(staging)

    new_icon_off = 0x38
    new_nacp_off = new_icon_off + len(icon)
    new_rom_off = new_nacp_off + len(nacp)
    header = struct.pack(
        "<4sI6Q",
        b"ASET",
        0,
        new_icon_off,
        len(icon),
        new_nacp_off,
        len(nacp),
        new_rom_off,
        len(romfs),
    )
    out_dir = os.path.dirname(os.path.abspath(out_path))
    if out_dir:
        os.makedirs(out_dir, exist_ok=True)
    with open(out_path, "wb") as handle:
        handle.write(data[:nro_size])
        handle.write(header)
        handle.write(icon)
        handle.write(nacp)
        handle.write(romfs)
    print("wrote %s (%d bytes, romfs %d)" % (out_path, nro_size + len(header) + len(icon) + len(nacp) + len(romfs), len(romfs)))


def main(argv):
    parser = argparse.ArgumentParser(description="Replace the RomFS inside a BennuGD64 Switch NRO.")
    parser.add_argument("nro", help="bennugd64.nro from the Switch release")
    parser.add_argument("paths", nargs="*", help="files and folders copied into the RomFS")
    parser.add_argument("-o", "--output", required=True, help="NRO to write")
    parser.add_argument("--root", action="append", default=[], help="copy this folder's contents into the RomFS root")
    parser.add_argument("--dcb", help="compiled game, stored as main.dcb")
    parser.add_argument("--title", help="name shown in the Homebrew Menu")
    args = parser.parse_args(argv[1:])
    repack(args.nro, args.output, args.paths, args.root, args.dcb, args.title)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
