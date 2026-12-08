"""The page "cBelle in the browser" into web/out/ (or the folder given): the page itself (index.html, app.mjs,
worker.mjs, wasi.mjs, board.mjs, serial.mjs, there with the extension .js: every web server sends .js as JavaScript,
which a module needs), bin/cbelle.wasm, cbelle.c (the example of the compiler itself, fetched when it is chosen),
files.json with the library (lib/*.c and the folder of every system) and the examples, and for the boards cbrun.wasm
(cbrun/cbrun.c, translated here by the cbelle of bin/ for this system) with the consoles of cbrun/consoles and their
list consoles/consoles.json. The page translates and
runs in the browser; it needs a web server (fetch, a module worker), for a test on this computer:

    python web/build.py [folder]
    python -m http.server 8000 --directory web/out      (then http://127.0.0.1:8000/)
"""
import json
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
OUT = os.path.join(HERE, 'out')

# the examples of the page, in their order: hello and args from the examples of Asmonite when cBelle is inside its
# repository (as check.cmd takes them), the others from examples/common
EXAMPLES = ['hello', 'args', 'hanoi', 'nqueens', 'sudoku', 'mandel', 'life', 'quicksort', 'bigfact', 'tree', 'list',
            'hash', 'base64', 'bf', 'rpn', 'bench', 'runs']


def example_path(name):
    for folder in (os.path.join(ROOT, '..', 'examples', 'common'), os.path.join(ROOT, 'examples', 'common')):
        path = os.path.join(folder, name + '.c')
        if os.path.exists(path):
            return path
    sys.exit(f'build.py: the example {name}.c is not there')


def text(path):
    with open(path, encoding='utf-8', newline='') as f:
        return f.read().replace('\r\n', '\n')


def main():
    if len(sys.argv) > 2 or (len(sys.argv) == 2 and sys.argv[1].startswith('-')):
        sys.exit(__doc__)
    out = os.path.abspath(sys.argv[1]) if len(sys.argv) == 2 else OUT
    os.makedirs(out, exist_ok=True)
    for name in ('index.html', 'app.mjs', 'worker.mjs', 'wasi.mjs', 'board.mjs', 'serial.mjs'):
        page = text(os.path.join(HERE, name)).replace('.mjs', '.js')
        with open(os.path.join(out, name.replace('.mjs', '.js')), 'w', encoding='utf-8', newline='\n') as f:
            f.write(page)
    shutil.copyfile(os.path.join(ROOT, 'bin', 'cbelle.wasm'), os.path.join(out, 'cbelle.wasm'))
    shutil.copyfile(os.path.join(ROOT, 'cbelle.c'), os.path.join(out, 'cbelle.c'))
    # cbrun.wasm (the uploader of the boards) and the consoles it writes onto them
    cbelle = ['sh', os.path.join(ROOT, 'bin', 'cbelle')]
    if os.name == 'nt':
        cbelle = [os.path.join(ROOT, 'bin', 'cbelle.exe')]
    subprocess.run(cbelle + [os.path.join('cbrun', 'cbrun.c'), os.path.join(out, 'cbrun.wasm'), '--target',
                             'wasm32-wasi', '-I', os.path.join('lib', 'wasi'), '-I', 'lib'], cwd=ROOT, check=True)
    consoles = os.path.join(out, 'consoles')
    if os.path.exists(consoles):
        shutil.rmtree(consoles)
    shutil.copytree(os.path.join(ROOT, 'cbrun', 'consoles'), consoles)
    names = sorted(os.path.relpath(os.path.join(d, n), consoles).replace(os.sep, '/')
                   for d, _, ns in os.walk(consoles) for n in ns)
    with open(os.path.join(consoles, 'consoles.json'), 'w', encoding='utf-8', newline='\n') as f:
        json.dump(names, f)
    lib = {}
    folders = ['lib'] + ['lib/' + d for d in sorted(os.listdir(os.path.join(ROOT, 'lib')))
                         if os.path.isdir(os.path.join(ROOT, 'lib', d)) and d != 'delphi']
    for folder in folders:
        for name in sorted(os.listdir(os.path.join(ROOT, folder))):
            if name.endswith('.c'):
                lib[f'{folder}/{name}'] = text(os.path.join(ROOT, folder, name))
    examples = [{'name': name, 'source': text(example_path(name))} for name in EXAMPLES]
    examples.append({'name': 'cbelle', 'file': 'cbelle.c', 'note': 'the compiler itself'})
    with open(os.path.join(out, 'files.json'), 'w', encoding='utf-8', newline='\n') as f:
        json.dump({'lib': lib, 'examples': examples}, f, ensure_ascii=False)
    size = sum(os.path.getsize(os.path.join(d, n)) for d, _, ns in os.walk(out) for n in ns)
    print(f'{os.path.relpath(out)}: {len(os.listdir(out))} files, {size // 1024} KB ({len(lib)} library files, '
          f'{len(examples)} examples)')


if __name__ == '__main__':
    main()
