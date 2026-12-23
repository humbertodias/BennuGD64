#!/usr/bin/env python3
"""Checks, without macOS, that the page hashes of each Mach-O match its code signature (LC_CODE_SIGNATURE).

macOS on Apple Silicon kills a process whose pages do not match: install_name_tool from osxcross changes the
binaries without signing them again. Usage: macho_signature_check.py <file>... (exit status 1 if one fails).
Special slots (Info.plist, requirements, entitlements) and the CMS signature are not checked.
"""
import hashlib, struct, sys

LC_CODE_SIGNATURE = 0x1d
CSMAGIC_EMBEDDED_SIGNATURE = 0xfade0cc0
CSMAGIC_CODEDIRECTORY = 0xfade0c02
CODEDIRECTORY_SLOTS = {0} | set(range(0x1000, 0x1005))
HASHES = {1: ('sha1', 20), 2: ('sha256', 32), 3: ('sha256', 20), 4: ('sha384', 48)}

def slices(data):
    """(offset, size) of each architecture of a thin or fat Mach-O."""
    magic = struct.unpack_from('>I', data)[0]
    if magic in (0xcafebabe, 0xcafebabf):
        count = struct.unpack_from('>I', data, 4)[0]
        if magic == 0xcafebabe:
            return [struct.unpack_from('>8xII4x', data, 8 + 20 * i) for i in range(count)]
        return [struct.unpack_from('>8xQQ8x', data, 8 + 32 * i) for i in range(count)]
    return [(0, len(data))]

def signature(macho):
    """(dataoff, datasize) of LC_CODE_SIGNATURE, or None."""
    magic = struct.unpack_from('<I', macho)[0]
    if magic not in (0xfeedfacf, 0xfeedface):
        raise ValueError('not a Mach-O (magic %#x)' % magic)
    ncmds = struct.unpack_from('<I', macho, 16)[0]
    at = 32 if magic == 0xfeedfacf else 28
    for _ in range(ncmds):
        cmd, size = struct.unpack_from('<II', macho, at)
        if cmd == LC_CODE_SIGNATURE:
            return struct.unpack_from('<II', macho, at + 8)
        at += size
    return None

def check_code_directory(macho, cd):
    version, _, hash_offset, _, _, n_code, limit = struct.unpack_from('>7I', cd, 8)
    hash_size, hash_type, _, page_bits = struct.unpack_from('>4B', cd, 36)
    if version >= 0x20300:
        limit = struct.unpack_from('>Q', cd, 56)[0] or limit
    if hash_type not in HASHES or HASHES[hash_type][1] != hash_size:
        raise ValueError('unknown hash type %d' % hash_type)
    page = 1 << page_bits if page_bits else limit
    algorithm = HASHES[hash_type][0]
    bad = 0
    for i in range(n_code):
        recorded = cd[hash_offset + i * hash_size:hash_offset + (i + 1) * hash_size]
        actual = hashlib.new(algorithm, macho[i * page:min((i + 1) * page, limit)]).digest()[:hash_size]
        bad += recorded != actual
    if (n_code * page if page_bits else page) < limit:
        raise ValueError('the signature covers %d of %d bytes' % (n_code * page, limit))
    return bad, n_code

def check(path):
    data = open(path, 'rb').read()
    problems = []
    for offset, size in slices(data):
        macho = data[offset:offset + size]
        found = signature(macho)
        if not found:
            problems.append('not signed')
            continue
        blob = macho[found[0]:found[0] + found[1]]
        magic, _, count = struct.unpack_from('>III', blob)
        if magic != CSMAGIC_EMBEDDED_SIGNATURE:
            problems.append('bad signature magic %#x' % magic)
            continue
        directories = 0
        for i in range(count):
            slot, at = struct.unpack_from('>II', blob, 12 + 8 * i)
            if slot not in CODEDIRECTORY_SLOTS or struct.unpack_from('>I', blob, at)[0] != CSMAGIC_CODEDIRECTORY:
                continue
            length = struct.unpack_from('>I', blob, at + 4)[0]
            bad, pages = check_code_directory(macho, blob[at:at + length])
            directories += 1
            if bad:
                problems.append('%d of %d pages do not match' % (bad, pages))
        if not directories:
            problems.append('no code directory')
    return problems

def main(paths):
    failed = 0
    for path in paths:
        try:
            problems = check(path)
        except (ValueError, struct.error) as e:
            problems = [str(e)]
        print('%s: %s' % (path, '; '.join(problems) if problems else 'signature OK'))
        failed += bool(problems)
    return 1 if failed else 0

if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
