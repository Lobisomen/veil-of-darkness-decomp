"""Do the checks notice mistakes? Plants errors in copies of the source and runs tools/build.py and tools/check.py on them.

    python tools/selftest.py

The copies are in work/selftest. The source itself is not touched."""
import os, re, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WORK = os.path.join(ROOT, 'work', 'selftest')
# what is wrong, file, text, text in its place, who has to notice: b = build.py, c = check.py
ERRORS = [
    ('a wrong number in a function', 'creature.c', 'by = 1;', 'by = 2;', 'bc'),
    ('a wrong value in a table', 'panels.c', '0, 0, 55, 56, 57', '0, 0, 55, 56, 58', 'b'),
    ('a wrong start value', 'intro.c', 'int castle_wait = 8;', 'int castle_wait = 9;', 'b'),
    ('a variable that is too small', 'pointer.c', 'char pointer_work[640];', 'char pointer_work[638];', 'b'),
    ('a variable that is missing', 'objects.c', 'int unused_after;', '', 'b'),
    ('a wrong address in a header', 'game.h', '/* 6b9d */', '/* 6b9e */', 'bc'),
    ('the wrong variable of the same size', 'pointer.c', 'pointer_at_row = row;\n    pointer_at_column = column;', 'pointer_at_column = row;\n    pointer_at_row = column;', 'bc'),
    ('a function that is not written', 'creature.c', '/* CODE.2 0050:53ab */', '/* here was an address */', 'c'),
    ('nothing', 'creature.c', 'by = 1;', 'by = 1;', ''),
]


def plant(number):
    what, name, old, new, who = ERRORS[number]
    copy = os.path.join(WORK, str(number))
    shutil.rmtree(copy, ignore_errors=True)
    for part in ('src', 'tools', 'config'):
        shutil.copytree(os.path.join(ROOT, part), os.path.join(copy, part))
    shutil.copy(os.path.join(ROOT, 'settings.ini'), copy)
    shutil.copytree(os.path.join(ROOT, 'work', 'compilers'), os.path.join(copy, 'work', 'compilers'))
    path = os.path.join(copy, 'src', name)
    text = open(path, encoding='ascii').read()
    if text.count(old) < 1:
        return what, 'the text to change is not there', False
    open(path, 'w', encoding='ascii').write(text.replace(old, new, 1))
    run = lambda tool: subprocess.run([sys.executable, os.path.join(copy, 'tools', tool)], cwd=copy, capture_output=True, text=True, timeout=100)
    build, check = run('build.py'), run('check.py')
    said = re.search(r'(?m)^(\d+) of (\d+) functions are the same$', check.stdout)
    noticed = ('b' if build.returncode else '') + ('c' if not said or said[1] != said[2] or ', 0 without source' not in check.stdout else '')
    shutil.rmtree(copy, ignore_errors=True)
    good = set(who) <= set(noticed) if who else not noticed
    return what, 'noticed by ' + (' and '.join({'b': 'build.py', 'c': 'check.py'}[x] for x in noticed) or 'nobody'), good


if __name__ == '__main__':
    with ThreadPoolExecutor(2) as pool:
        results = list(pool.map(plant, range(len(ERRORS))))
    for what, how, good in results:
        print('%-7s %s: %s' % ('ok' if good else 'WRONG', what, how))
    sys.exit(0 if all(good for _, _, good in results) else 1)
