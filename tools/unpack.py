"""Finds the original DOS compilers in the user's own folders and copies the files that are needed into work/compilers.

    python -I tools/unpack.py [FOLDER ...]

Without FOLDER it looks in the folders that settings.ini names as "compilers". It goes through all files there, also inside
of disk images and of the archives on Borland's disks. The names of folders and images do not matter: config/compilers.txt
says which files are needed, and they are known by their content. The folders stay as they are. None of the compilers is part
of this project.
"""
import hashlib
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TARGET = os.path.join(ROOT, 'work', 'compilers')
LARGEST = 3 << 20                                               # bytes; no disk of that time holds more


def files(disk):
    """The files of a FAT12 disk image as (name, content)."""
    sector, cluster, reserved, fats, entries, _, _, fat_size = struct.unpack_from('<HBHBHHBH', disk, 11)
    fat = disk[reserved * sector:]
    root = (reserved + fats * fat_size) * sector
    data = root + entries * 32

    def chain(number):
        out = []
        while 2 <= number < 0xFF0 and len(out) < 4096:
            out.append(disk[data + (number - 2) * cluster * sector:][:cluster * sector])
            pair, = struct.unpack_from('<H', fat, number * 3 // 2)
            number = pair >> 4 if number & 1 else pair & 0xFFF
        return b''.join(out)

    def folder(raw):
        for at in range(0, len(raw) - 31, 32):
            entry = raw[at:at + 32]
            if entry[0] == 0:
                return
            if entry[0] == 0xE5 or entry[11] & 8:
                continue
            name, ending = entry[:8].decode('cp437').strip(), entry[8:11].decode('cp437').strip()
            name += '.' + ending if ending else ''
            first, size = struct.unpack_from('<HI', entry, 26)
            if not entry[11] & 16:
                yield name, chain(first)[:size]
            elif name[0] != '.':
                yield from folder(chain(first))

    return list(folder(disk[root:data]))


def explode(packed, size, flags):
    """Method 6 of PKZIP 1: Shannon-Fano codes and copies of what came before."""
    at = 0

    def tree():
        nonlocal at
        lengths = []
        end = at + 2 + packed[at]
        for byte in packed[at + 1:end]:
            lengths += [(byte & 15) + 1] * ((byte >> 4) + 1)
        at = end
        codes, code, step, last = {}, 0, 0, 0
        for length, symbol in sorted(((n, s) for s, n in enumerate(lengths)), reverse=True):
            code += step
            if length != last:
                last, step = length, 1 << 16 - length
            codes[length, code >> 16 - length] = symbol
        return codes

    letters = tree() if flags & 4 else None
    lengths, distances = tree(), tree()
    low, least = 7 if flags & 2 else 6, 3 if letters else 2
    stream, left, place = 0, 0, at

    def bits(count):
        nonlocal stream, left, place
        while left < count:
            stream |= packed[place] << left
            place, left = place + 1, left + 8
        value = stream & (1 << count) - 1
        stream, left = stream >> count, left - count
        return value

    def symbol(codes):
        code = length = 0
        while length < 16:
            code, length = code << 1 | bits(1), length + 1
            if (length, code) in codes:
                return codes[length, code]
        raise ValueError('no such code')

    out = bytearray()
    while len(out) < size:
        if bits(1):
            out.append(symbol(letters) if letters else bits(8))
            continue
        back = bits(low)
        back += (symbol(distances) << low) + 1
        count = symbol(lengths)
        if count == 63:
            count += bits(8)
        for _ in range(count + least):
            out.append(out[-back] if back <= len(out) else 0)
    return bytes(out[:size])


def unshrink(packed, size):
    """Method 1 of PKZIP 1: LZW with codes of 9 to 13 bits. Code 256 makes the codes longer or frees those that nothing builds on."""
    stream = int.from_bytes(packed, 'little')
    place, width = 0, 9
    table = {n: (None, n) for n in range(256)}                  # code: (code before it, last byte)
    free = list(range(8191, 256, -1))
    out = bytearray()
    last, first = None, 0

    def code():
        nonlocal place
        value = stream >> place & (1 << width) - 1
        place += width
        return value

    while len(out) < size:
        now = code()
        if now == 256:
            if code() == 1:
                width += 1
            else:
                used = {before for before, _ in table.values()}
                for old in [n for n in table if n > 256 and n not in used]:
                    del table[old]
                free = [n for n in range(8191, 256, -1) if n not in table]
            continue
        text, at = bytearray(), now
        if now not in table:                                    # the code that is only being made now
            text.append(first)
            at = last
        while at is not None:
            at, byte = table[at]
            text.append(byte)
        first = text[-1]
        out += text[::-1]
        if last is not None and free:
            table[free.pop()] = (last, first)
        last = now
    return bytes(out[:size])


def archived(content, names):
    """(name, reader) of the files with these names in a ZIP archive, also if the archive goes on or began on another disk."""
    for match in re.finditer(b'PK\3\4', content):
        at = match.start()
        if at + 30 > len(content):
            return
        flags, method, _, _, check, packed, size, length, extra = struct.unpack_from('<HHHHIIIHH', content, at + 6)
        name = content[at + 30:at + 30 + length].decode('cp437').upper()
        start = at + 30 + length + extra
        if name in names and method in (0, 1, 6) and start + packed <= len(content) and size <= LARGEST:
            data = content[start:start + packed]
            yield name, (check, size), {0: lambda: data, 1: lambda: unshrink(data, size), 6: lambda: explode(data, size, flags)}[method]


def wanted():
    """[(set, needed, title, {name: SHA-256})] from compilers.txt"""
    sets = []
    for line in open(os.path.join(ROOT, 'config', 'compilers.txt'), encoding='ascii'):
        head = re.match(r'\[(\w+)\] (\w+): (.*)', line)
        if head:
            sets.append((head[1], head[2] == 'needed', head[3], {}))
        elif re.match(r'[0-9a-f]{64} ', line):
            digest, name = line.split()
            sets[-1][3][name] = digest
    return sets


def missing():
    """[(set, needed, title, names)] of the files that are not in work/compilers, or are not the right ones"""
    def right(path, digest):
        return os.path.exists(path) and hashlib.sha256(open(path, 'rb').read()).hexdigest() == digest

    return [(name, needed, title, [n for n, digest in content.items() if not right(os.path.join(TARGET, name, n), digest)])
            for name, needed, title, content in wanted()]


def candidates(folder, names):
    """(where, content) of all files with these names in a folder, in the disk images there and in the archives in both"""
    seen = set()
    split = {}                                                  # {archive: {number: part}}, "NAME.CA1" and so on

    def look(where, name, content):
        if name in names:
            yield where, content
        part = re.fullmatch(r'(.+)\.CA(\d)', name)
        if part:                                                # four bytes, the first in part 1 is the number of parts
            parts = split.setdefault((os.path.dirname(where), part[1]), {})
            parts[int(part[2])] = content
            if 1 in parts and len(parts) == parts[1][0]:
                content = b''.join(parts[n][4:] for n in sorted(parts))
        if b'PK\3\4' in content:
            for _, mark, reader in archived(content, names):
                if mark not in seen:
                    seen.add(mark)
                    try:
                        yield where, reader()
                    except (IndexError, KeyError, ValueError):
                        pass

    for path, _, inside in os.walk(folder):
        for name in sorted(inside):
            full = os.path.join(path, name)
            if not 0 < os.path.getsize(full) <= LARGEST:
                continue
            with open(full, 'rb') as file:
                content = file.read()
            if content[:1] in b'\xeb\xe9':                      # a disk's first sector
                try:
                    for one, data in files(content):
                        yield from look(full, one.upper(), data)
                    continue
                except (IndexError, struct.error, UnicodeDecodeError, RecursionError, ZeroDivisionError):
                    pass                                        # it was not an image
            yield from look(full, name.upper(), content)


def main():
    sys.path[:0] = [os.path.join(ROOT, 'tools')]
    import settings
    folders = sys.argv[1:] or [f.strip() for f in settings.get('compilers').split(';') if f.strip()]
    if not folders:
        raise SystemExit('which folder has the original compilers? Name it here, or as "compilers" in settings.ini')
    places = {}                                                 # {SHA-256: where the file has to be}
    for name, _, _, content in wanted():
        for file, digest in content.items():
            places.setdefault(digest, []).append(os.path.join(TARGET, name, file))
    names = {os.path.basename(p) for paths in places.values() for p in paths}
    found = {}
    for folder in folders:
        if not os.path.isdir(folder):
            raise SystemExit('there is no folder ' + folder)
        for where, content in candidates(folder, names):
            for path in places.get(hashlib.sha256(content).hexdigest(), []):
                if path not in found:
                    os.makedirs(os.path.dirname(path), exist_ok=True)
                    with open(path, 'wb') as out:
                        out.write(content)
                    found[path] = where
    complete = True
    for name, needed, title, absent in missing():
        print('%-9s %-8s %s' % (name, 'complete' if not absent else 'MISSING' if needed else '-', title))
        for where in [] if absent and not needed else sorted({w for p, w in found.items() if os.path.basename(os.path.dirname(p)) == name}):
            print('          from ' + where)
        if absent and needed:
            print('          not found: ' + ', '.join(absent))
            complete = False
    print('everything that is needed is in work/compilers' if complete else 'the game cannot be built yet')
    raise SystemExit(0 if complete else 1)


if __name__ == '__main__':
    main()
