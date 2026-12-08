// The WASI of the page (wasi.mjs) in Node, without a browser: cbelle.wasm from web/out translates each example of
// files.json in the file system in memory, the program runs, its output must be the // expect-output: lines of the
// example; then cbelle.wasm translates cbelle.c there into the bytes of bin/cbelle.exe and of bin/cbelle.wasm.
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

const source = fs.readFileSync(path.join(root, 'cbelle.c'));
for (const [args, want] of [[['cbelle.c', 'c.exe'], 'cbelle.exe'],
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
