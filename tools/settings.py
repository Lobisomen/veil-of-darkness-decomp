"""Where the programs are that this project uses:  settings.py [NAME]

Without NAME it lists all settings. They come from settings.ini in the main folder, see settings.example.ini. An environment
variable such as VEIL_DOSBOX wins over the file; what is in neither has the value in USUAL.
"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FILE = os.path.join(ROOT, 'settings.ini')
USUAL = {
    'game': os.path.join(ROOT, 'original'),                     # folder with VEIL.COM, CODE.1 and CODE.2
    'dosbox': 'C:/Program Files (x86)/DOSBox-0.74-3',           # folder of DOSBox.exe
    'compilers': '',                                            # folders with the original compilers, separated by ;
}


def read():
    """The lines "name = value" of settings.ini"""
    found = {}
    for number, line in enumerate(open(FILE, encoding='utf-8-sig') if os.path.exists(FILE) else [], 1):
        line = line.strip()
        if not line or line[0] == '#':
            continue
        name, equals, value = (part.strip() for part in line.partition('='))
        if not equals:
            raise SystemExit('settings.ini, line %d: expected a name, then = and a folder' % number)
        found[name.lower()] = value.strip('"')
    return found


def get(name):
    return os.environ.get('VEIL_' + name.upper()) or read().get(name) or USUAL.get(name, '')


if __name__ == '__main__':
    if len(sys.argv) > 1:
        print(get(sys.argv[1]))
    else:
        for name in {**USUAL, **read()}:
            print('%-10s %s' % (name, get(name) or '(not set)'))
