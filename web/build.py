"""The page "cBelle in the browser" into web/out/ (or the folder given): the page itself (index.html, app.mjs,
worker.mjs, wasi.mjs, board.mjs, serial.mjs, editor.mjs with editor.css, there with the extension .js: every web
server sends .js as JavaScript, which a module needs), bin/cbelle.wasm, cbelle.c (the example of the compiler
itself, fetched when it is chosen), files.json with the library (lib/*.c and the folder of every system) and the
examples, and for the boards cbrun.wasm (cbrun/cbrun.c, translated here by the cbelle of bin/ for this system) with
the consoles of cbrun/consoles and their list consoles/consoles.json. The page translates and runs in the browser;
it needs a web server (fetch, a module worker), for a test on this computer:

    python web/build.py [folder]
    python -m http.server 8000 --directory web/out      (then http://127.0.0.1:8000/)

The page "a program onto the board" (web/flash/) has its own build.py, which takes the functions of this one. The
page of the language (web/language/, not in the public repository) goes to language/, with pages at its old path
sprache/ that lead there.
"""
import hashlib
import json
import os
import re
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


# a short hash of the modules and styles of the folders given (web/*.mjs, *.css, web/flash/..., without the tests;
# the page of the language takes web/ and web/language): as ?v= behind the name of a module or a style sheet, so
# that a browser loads the new ones after an upload and not the old ones from its cache (the server sends no
# Cache-Control)
def module_version(folders=('', 'flash')):
    h = hashlib.sha1()
    for folder in (os.path.join(HERE, f) for f in folders):
        if not os.path.isdir(folder):       # web/flash is not in the public repository of cBelle
            continue
        for name in sorted(os.listdir(folder)):
            if name.endswith(('.mjs', '.css')) and not name.startswith('test_'):
                h.update(text(os.path.join(folder, name)).encode('utf-8'))
    return h.hexdigest()[:10]


# the files of a page from the folder src into out, a module .mjs as .js (also where the others name it); where a
# page names a module or a style sheet in quotes ('./board.mjs', '../editor.mjs', src="app.mjs", href="editor.css"),
# with ?v= and the version of the modules and styles (of the folders given)
def write_pages(out, src, names, folders=('', 'flash')):
    v = module_version(folders)
    for name in names:
        page = re.sub(r'''(['"])((?:\.\.?/)*[\w-]+)\.(mjs|css)\1''',
                      lambda m: f"{m[1]}{m[2]}.{'js' if m[3] == 'mjs' else 'css'}?v={v}{m[1]}",
                      text(os.path.join(src, name)))
        page = page.replace('.mjs', '.js')
        with open(os.path.join(out, name.replace('.mjs', '.js')), 'w', encoding='utf-8', newline='\n') as f:
            f.write(page)


# cbrun.wasm (the uploader of the boards) and the consoles it writes onto them, with their list consoles.json
def write_boards(out):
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


# the library: lib/*.c, the headers of lib/include (with its folders, such as sys/timeb.h) and the folders of the
# systems (all, or those named), { 'lib/pico/console.c': text }
def library(systems=None):
    lib = {}
    folders = ['lib'] + ['lib/' + d for d in sorted(os.listdir(os.path.join(ROOT, 'lib')))
                         if os.path.isdir(os.path.join(ROOT, 'lib', d)) and d != 'delphi'
                         and (systems is None or d in systems or d == 'include')]
    include = os.path.join(ROOT, 'lib', 'include')
    if 'lib/include' in folders:
        folders += sorted('lib/include/' + os.path.relpath(d, include).replace(os.sep, '/')
                          for d, _, _ in os.walk(include) if d != include)
    for folder in folders:
        for name in sorted(os.listdir(os.path.join(ROOT, folder))):
            if name.endswith('.c') or name.endswith('.h'):
                lib[f'{folder}/{name}'] = text(os.path.join(ROOT, folder, name))
    return lib


# the page of the language (web/language), German (index.html) and English (en.html): its examples
# (examples/de/*.c, examples/en/*.c) in examples.json, { 'de': { 'hello': text }, 'en': ... }; it uses the
# worker, the editor, cbelle.wasm and files.json of the page one folder up. Its old address sprache/ leads here.
def write_language(out):
    src = os.path.join(HERE, 'language')
    if not os.path.isdir(src):
        return
    dest = os.path.join(out, 'language')
    os.makedirs(dest, exist_ok=True)
    # its own version (with the worker and the editor it uses), so that a change here leaves the version of the
    # other pages
    write_pages(dest, src, ('index.html', 'en.html', 'language.css', 'language.mjs'), ('', 'language'))
    for page in ('index.html', 'en.html'):
        moved(out, 'sprache/' + page, 'language/' + page)
    examples = {}
    for lang in ('de', 'en'):
        folder = os.path.join(src, 'examples', lang)
        examples[lang] = {name[:-2]: text(os.path.join(folder, name)) for name in sorted(os.listdir(folder))
                          if name.endswith('.c')}
    with open(os.path.join(dest, 'examples.json'), 'w', encoding='utf-8', newline='\n') as f:
        json.dump(examples, f, ensure_ascii=False)


# a page that has moved: at its old path (old, in out) a small page that leads to the new one (new; both relative to
# out), with the ?query and #anchor of the link; without JavaScript the meta refresh, for a search engine the
# canonical link
def moved(out, old, new):
    target = '../' * old.count('/') + new
    if target.endswith('index.html'):
        target = target[:-len('index.html')]
    os.makedirs(os.path.dirname(os.path.join(out, old)), exist_ok=True)
    page = f'''<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<meta name="robots" content="noindex">
<title>Moved</title>
<link rel="canonical" href="{target}">
<meta http-equiv="refresh" content="0; url={target}">
<script>location.replace('{target}' + location.search + location.hash);</script>
</head>
<body><p>This page has moved: <a href="{target}">{target}</a></p></body>
</html>
'''
    with open(os.path.join(out, old), 'w', encoding='utf-8', newline='\n') as f:
        f.write(page)


def size_of(out):
    return sum(os.path.getsize(os.path.join(d, n)) for d, _, ns in os.walk(out) for n in ns)


def main():
    if len(sys.argv) > 2 or (len(sys.argv) == 2 and sys.argv[1].startswith('-')):
        sys.exit(__doc__)
    out = os.path.abspath(sys.argv[1]) if len(sys.argv) == 2 else OUT
    os.makedirs(out, exist_ok=True)
    write_pages(out, HERE, ('index.html', 'app.mjs', 'worker.mjs', 'wasi.mjs', 'board.mjs', 'serial.mjs', 'editor.mjs',
                            'editor.css'))
    shutil.copyfile(os.path.join(ROOT, 'bin', 'cbelle.wasm'), os.path.join(out, 'cbelle.wasm'))
    shutil.copyfile(os.path.join(ROOT, 'cbelle.c'), os.path.join(out, 'cbelle.c'))
    write_boards(out)
    write_language(out)
    lib = library()
    examples = [{'name': name, 'source': text(example_path(name))} for name in EXAMPLES]
    examples.append({'name': 'cbelle', 'file': 'cbelle.c', 'note': 'the compiler itself'})
    with open(os.path.join(out, 'files.json'), 'w', encoding='utf-8', newline='\n') as f:
        json.dump({'lib': lib, 'examples': examples}, f, ensure_ascii=False)
    print(f'{os.path.relpath(out)}: {len(os.listdir(out))} files, {size_of(out) // 1024} KB ({len(lib)} library '
          f'files, {len(examples)} examples)')


if __name__ == '__main__':
    main()
