// The worker of the page: translates the source with cbelle.wasm and runs the program, both with WASI over a file
// system in memory (wasi.mjs). In a worker so that the page stays usable and Stop can end a program that does not
// end (the page terminates the worker).
//
// in:  { cbelle: ArrayBuffer (once), lib: { name: text } (once), source, args }
// out: { kind: 'compile' | 'output', text }, { kind: 'compiled', code, ms, size }, { kind: 'exit', code, ms },
//      { kind: 'error', text }
import { MemWasi } from './wasi.mjs';

let cbelle = null;              // the module of cbelle.wasm
let lib = null;
const saved = new Map();        // the files the programs wrote (runs.c counts its runs in one): kept from run to run
const encoder = new TextEncoder();

function post(kind, fields) {
    self.postMessage({ kind, ...fields });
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

self.onmessage = event => {
    const m = event.data;
    try {
        if (m.cbelle) cbelle = new WebAssembly.Module(m.cbelle);
        if (m.lib) lib = m.lib;
        if (m.source === undefined) return;
        const files = new Map();
        for (const [name, source] of Object.entries(lib)) files.set(name, encoder.encode(source));
        for (const [name, data] of saved) files.set(name, data);
        files.set('program.c', encoder.encode(m.source));
        // translate
        let t = performance.now();
        const messages = batcher('compile');
        const compiler = new MemWasi({
            args: ['cbelle', 'program.c', 'program.wasm', '--target', 'wasm32-wasi', '-I', 'lib/wasi', '-I', 'lib'],
            files,
            stdout: messages.add,
        });
        const code = compiler.run(cbelle);
        messages.flush();
        const program = files.get('program.wasm');
        post('compiled', { code, ms: performance.now() - t, size: program ? program.length : 0 });
        if (code !== 0 || !program) return;
        // run
        t = performance.now();
        const module = new WebAssembly.Module(program);
        const args = m.args.trim() === '' ? [] : m.args.trim().split(/\s+/);
        const output = batcher('output');
        const run = new MemWasi({
            args: ['program', ...args],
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
                if (!name.startsWith('lib/') && !name.startsWith('program.')) saved.set(name, data);
            }
        }
        post('exit', { code: exit, ms: performance.now() - t });
    } catch (e) {
        post('error', { text: String(e && e.stack ? e.stack : e) });
    }
};
