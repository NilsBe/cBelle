// Runs a program of cbelle --target wasm32-wasi in Node (node:wasi): its arguments behind it, the current folder as
// its folder; the exit code of the program is the one of node.
//
//     node tests/wasm_run.mjs <program>.wasm [arguments]
import fs from 'node:fs';

// (node calls WASI experimental: its warning would stand in the output of the program)
process.removeAllListeners('warning');
const { WASI } = await import('node:wasi');
const file = process.argv[2];
if (!file) {
    console.error('usage: node wasm_run.mjs <program>.wasm [arguments]');
    process.exit(2);
}
const wasi = new WASI({
    version: 'preview1',
    args: [file, ...process.argv.slice(3)],
    env: {},
    preopens: { '.': '.' },
    returnOnExit: true,
});
const module = new WebAssembly.Module(fs.readFileSync(file));
const instance = new WebAssembly.Instance(module, wasi.getImportObject());
process.exitCode = wasi.start(instance);
