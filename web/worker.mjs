// The worker of the page: translates the source with cbelle.wasm for the target chosen, both with WASI over a file
// system in memory (wasi.mjs); a program for wasm32-wasi then runs here, for every other target the page gets the
// files (the program, the map) to download. In a worker so that the page stays usable and Stop can end a program
// that does not end (the page terminates the worker).
//
// in:  { cbelle: ArrayBuffer (once), lib: { name: text } (once), source, args, stdin, target, name, map }
// out: { kind: 'compile' | 'output', text }, { kind: 'compiled', code, ms, size }, { kind: 'exit', code, ms },
//      { kind: 'files', files: [{ name, data }] }, { kind: 'error', text }
import { MemWasi } from './wasi.mjs';

let cbelle = null;              // the module of cbelle.wasm
let lib = null;
const saved = new Map();        // the files the programs wrote (runs.c counts its runs in one): kept from run to run
const encoder = new TextEncoder();

function post(kind, fields, transfer) {
    self.postMessage({ kind, ...fields }, transfer ?? []);
}

// the output of a program in pieces: at most every 50 ms a message (a put_char each would be too many)
function batcher(kind) {
    let text = '', last = performance.now();
    const flush = () => {
        if (text !== '') post(kind, { text });
        text = '';
        last = performance.now();
    };
    const add = more => {
        text += more;
        if (text.length > 65536 || performance.now() - last > 50) flush();
    };
    return { add, flush };
}

// the folder of the library of a target: lib/windows for windows-x86, lib/pico for pico ...
function system(target) {
    const s = target.split('-')[0];
    return s === 'wasm32' ? 'wasi' : s;
}

// the name of the program: name.exe on Windows, name.wasm for WebAssembly, name alone on Linux, macOS and the boards
function programName(name, target) {
    if (target.startsWith('windows')) return name + '.exe';
    if (target === 'wasm32-wasi') return name + '.wasm';
    return name;
}

self.onmessage = event => {
    const m = event.data;
    try {
        if (m.cbelle) cbelle = new WebAssembly.Module(m.cbelle);
        if (m.lib) lib = m.lib;
        if (m.source === undefined) return;
        const target = m.target ?? 'wasm32-wasi';
        const files = new Map();
        for (const [name, source] of Object.entries(lib)) files.set(name, encoder.encode(source));
        for (const [name, data] of saved) files.set(name, data);
        const source = (m.name ?? 'program') + '.c';
        const program = programName(m.name ?? 'program', target);
        const map = (m.name ?? 'program') + '.map';
        files.set(source, encoder.encode(m.source));
        // translate
        let t = performance.now();
        const messages = batcher('compile');
        const args = ['cbelle', source, program, '--target', target, '-I', `lib/${system(target)}`, '-I', 'lib'];
        if (m.map && target !== 'wasm32-wasi') args.push('--map', map);
        const code = new MemWasi({ args, files, stdout: messages.add }).run(cbelle);
        messages.flush();
        const bytes = files.get(program);
        post('compiled', { code, ms: performance.now() - t, size: bytes ? bytes.length : 0 });
        if (code !== 0 || !bytes) return;
        if (target !== 'wasm32-wasi') {
            const out = [{ name: program, data: bytes }];
            if (files.has(map)) out.push({ name: map, data: files.get(map) });
            post('files', { files: out });
            return;
        }
        // run
        t = performance.now();
        const module = new WebAssembly.Module(bytes);
        const words = m.args.trim() === '' ? [] : m.args.trim().split(/\s+/);
        const output = batcher('output');
        const run = new MemWasi({
            args: [program, ...words],
            files,
            stdout: output.add,
            stdin: encoder.encode(m.stdin ?? ''),
        });
        let exit;
        try {
            exit = run.run(module);
        } finally {
            output.flush();
            for (const [name, data] of files) {
                if (!name.startsWith('lib/') && name !== source && name !== program) saved.set(name, data);
            }
        }
        post('exit', { code: exit, ms: performance.now() - t });
    } catch (e) {
        post('error', { text: String(e && e.stack ? e.stack : e) });
    }
};
