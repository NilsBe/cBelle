// The WASI of the page (wasi.mjs) in Node, without a browser: cbelle.wasm from web/out translates each example of
// files.json in the file system in memory, the program runs, its output must be the // expect-output: lines of the
// example; hello.c for every other target (with the library of its system); then cbelle.wasm translates cbelle.c there
// into the bytes of every cbelle of bin/ (Windows, Linux, macOS, WebAssembly).
//
//     python web/build.py && node web/test_web.mjs
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { MemWasi } from './wasi.mjs';

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.dirname(here);
const out = path.join(here, 'out');
const cbelle = new WebAssembly.Module(fs.readFileSync(path.join(out, 'cbelle.wasm')));
const { lib, examples } = JSON.parse(fs.readFileSync(path.join(out, 'files.json'), 'utf8'));
const encoder = new TextEncoder();
let failed = 0;

// cbelle.wasm with these arguments in a file system with the library and the files given; its exit code, output, files
function cbelleRun(args, more) {
    const files = new Map(Object.entries(lib).map(([n, s]) => [n, encoder.encode(s)]));
    for (const [n, data] of Object.entries(more)) files.set(n, data);
    let text = '';
    const code = new MemWasi({ args: ['cbelle', ...args], files, stdout: t => (text += t) }).run(cbelle);
    return { code, text, files };
}

for (const e of examples) {
    if (e.source === undefined) continue;       // cbelle.c: fetched by the page, below from the repository
    const t = performance.now();
    const c = cbelleRun(['program.c', 'program.wasm', '--target', 'wasm32-wasi', '-I', 'lib/wasi', '-I', 'lib'],
                        { 'program.c': encoder.encode(e.source) });
    if (c.code !== 0) {
        console.log(`${e.name}: not translated: ${c.text}`);
        failed++;
        continue;
    }
    let text = '';
    const code = new MemWasi({ args: ['program'], files: c.files, stdout: s => (text += s) })
        .run(new WebAssembly.Module(c.files.get('program.wasm')));
    const expected = e.source.split('\n').filter(l => l.startsWith('// expect-output:')).map(l => l.slice(18));
    const lines = text.replace(/\n$/, '').split('\n');
    const ok = code === 0 && expected.every((l, i) => (lines[i] ?? '').trimEnd() === l.trimEnd());
    if (!ok) failed++;
    console.log(`${e.name}: ${ok ? 'ok' : 'WRONG'} (${expected.length} lines expected, exit code ${code}, ` +
                `${Math.round(performance.now() - t)} ms)`);
}

const TARGETS = ['windows-x86', 'windows-x64', 'windows-arm', 'windows-arm64', 'linux-x86', 'linux-x64', 'linux-arm',
                 'linux-arm64', 'macos-x64', 'macos-arm64', 'esp32', 'esp32s3', 'esp32c3', 'esp32s31', 'pico', 'pico2'];
const hello = examples.find(e => e.name === 'hello');
const sizes = [];
for (const target of TARGETS) {
    const system = target.split('-')[0];
    const c = cbelleRun(['hello.c', 'hello', '--target', target, '-I', `lib/${system}`, '-I', 'lib'],
                        { 'hello.c': encoder.encode(hello.source) });
    const ok = c.code === 0 && c.files.get('hello')?.length > 0;
    if (!ok) {
        failed++;
        console.log(`hello.c for ${target}: WRONG (exit code ${c.code}) ${c.text}`);
    } else sizes.push(`${target} ${c.files.get('hello').length}`);
}
console.log(`hello.c for ${sizes.length} of ${TARGETS.length} targets (bytes): ${sizes.join(', ')}`);

const source = fs.readFileSync(path.join(root, 'cbelle.c'));
for (const [args, want] of [[['cbelle.c', 'c.exe'], 'cbelle.exe'],
                            [['cbelle.c', 'c', '--target', 'linux-x64'], 'cbelle-linux-x64'],
                            [['cbelle.c', 'c', '--target', 'macos-x64'], 'cbelle-macos-x64'],
                            [['cbelle.c', 'c', '--target', 'macos-arm64'], 'cbelle-macos-arm64'],
                            [['cbelle.c', 'c.wasm', '--target', 'wasm32-wasi'], 'cbelle.wasm']]) {
    const t = performance.now();
    const c = cbelleRun(args, { 'cbelle.c': source });
    const got = c.files.get(args[1]);
    const ok = c.code === 0 && got && Buffer.compare(Buffer.from(got), fs.readFileSync(path.join(root, 'bin', want))) === 0;
    if (!ok) failed++;
    console.log(`cbelle.c -> ${want}: ${ok ? 'the same bytes' : 'WRONG'} (${Math.round(performance.now() - t)} ms)`);
}
console.log(failed === 0 ? 'OK' : `${failed} failed`);
process.exitCode = failed === 0 ? 0 : 1;
