"""Says what is there, what is missing, and whether the game can be built.

    python tools/ready.py

Nothing is changed. The files of the game are compared with config/game_files.txt, the original compilers with config/compilers.txt.
"""
import hashlib
import importlib.metadata
import os

import settings
import unpack

ROOT = settings.ROOT
PACKAGES = {'capstone': '5.0.9'}


def tell(good, what, help_=''):
    print('%-8s %s' % ('ok' if good else 'MISSING', what))
    if not good:
        for line in help_.split('\n'):
            print('         ' + line)
    return good


def packages():
    good = True
    for name, tested in PACKAGES.items():
        try:
            there = importlib.metadata.version(name)
        except importlib.metadata.PackageNotFoundError:
            there = None
        good &= tell(there is not None, 'Python package %s %s%s' % (name, there or tested, '' if there in (None, tested) else ' (tested with %s)' % tested),
                     'python -m pip install -r requirements.txt')
    return good


def game_files():
    folder, absent, other = settings.get('game'), [], []
    known, version = {}, ''
    for line in open(os.path.join(ROOT, 'config', 'game_files.txt'), encoding='ascii'):
        if line[0] != '#':
            digest, name, *where = line.split()
            known.setdefault(name, {})[digest] = ''.join(where)
    for name, digests in known.items():
        path = os.path.join(folder, name)
        if not os.path.exists(path):
            absent.append(name)
        else:
            digest = hashlib.sha256(open(path, 'rb').read()).hexdigest()
            if digest not in digests:
                other.append(name)
            version = version or digests.get(digest, '')
    good = tell(not absent, 'programs of the game in %s (%d of %d)' % (folder, len(known) - len(absent), len(known)),
                'Write the folder of the installed game into settings.ini: game = ...' + ('\nNot found: ' + ', '.join(absent) if len(absent) < len(known) else ''))
    if good:
        good = tell(not other, {'GOG': 'the version from GOG', 'disks': 'the version of the disks of 1993'}.get(version, 'a known version'), 'These files are not the known ones: ' + ', '.join(other))
    return good


def dosbox():
    program = os.path.normpath(os.path.join(settings.get('dosbox'), 'DOSBox.exe'))
    return tell(os.path.exists(program), 'DOSBox: ' + program, 'Install DOSBox 0.74-3, or write its folder into settings.ini: dosbox = ...')


def compilers():
    good = True
    for _, needed, title, absent in unpack.missing():
        if needed:
            good &= tell(not absent, title, 'Run tools/unpack.py, see README.md. Not found: ' + ', '.join(absent))
    return good


def main():
    good = [packages(), game_files(), dosbox(), compilers()]
    print()
    print('ready, run tools/build.py' if all(good) else 'not ready yet')
    raise SystemExit(0 if all(good) else 1)


if __name__ == '__main__':
    main()
