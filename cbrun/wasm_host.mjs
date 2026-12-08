// cbrun.wasm in Node, on a serial port of the system (Linux, macOS: a pseudo terminal of the fakes or a real port) with
// the files of the disk: the same work as the page does with Web Serial, for the tests without a browser.
//
//     node cbrun/wasm_host.mjs <cbrun.wasm> <the arguments of cbrun>
//
// The port is the argument cbrun takes as its port (prepare <port>, --board <board> <port>, else the first one).
// The lines DTR and RTS and the rate are left as they are (a pseudo terminal has none); the fakes do not need them.
// Node 24 or later (JSPI). Exit code: that of cbrun.
import fs from 'node:fs';
import path from 'node:path';
import { MemWasi } from '../web/wasi.mjs';
import { serialImports } from '../web/serial.mjs';

const sleep = ms => new Promise(resolve => setTimeout(resolve, ms));

// a port of the system, not waiting (O_NONBLOCK): what is not there yet is tried again in 2 ms
class SystemPort {
    constructor(name) {
        this.name = name;
        this.fd = -1;
        this.stopped = false;
        this.buffer = Buffer.alloc(4096);
    }

    async open() {
        try {
            const c = fs.constants;
            this.fd = fs.openSync(this.name, c.O_RDWR | c.O_NOCTTY | c.O_NONBLOCK);
            return true;
        } catch (e) {
            return false;
        }
    }

    async close() {
        if (this.fd >= 0) fs.closeSync(this.fd);
        this.fd = -1;
    }

    readNow(n) {
        try {
            const k = fs.readSync(this.fd, this.buffer, 0, Math.min(n, this.buffer.length), null);
            return new Uint8Array(this.buffer.subarray(0, k));
        } catch (e) {
            if (e.code === 'EAGAIN') return new Uint8Array(0);
            throw e;
        }
    }

    async read(n, ms) {
        const end = Date.now() + ms;
        while (true) {
            const got = this.readNow(n);
            if (got.length > 0 || Date.now() >= end) return got;
            await sleep(2);
        }
    }

    async write(bytes) {
        let at = 0;
        while (at < bytes.length) {
            try {
                at += fs.writeSync(this.fd, bytes, at, bytes.length - at);
            } catch (e) {
                if (e.code !== 'EAGAIN') throw e;
                await sleep(1);
            }
        }
    }

    async lines() {
    }

    async purge() {
        while (this.readNow(4096).length > 0);
    }
}

// the files of the disk as the Map of MemWasi: a name relative to here, else absolute (normalPath has taken its /)
class DiskFiles {
    where(name) {
        if (fs.existsSync(name)) return name;
        if (fs.existsSync('/' + name)) return '/' + name;
        return null;
    }

    has(name) {
        const p = this.where(name);
        return p !== null && fs.statSync(p).isFile();
    }

    get(name) {
        return new Uint8Array(fs.readFileSync(this.where(name)));
    }

    set(name, data) {
        const here = fs.existsSync(path.dirname(name)) || !fs.existsSync('/' + path.dirname(name));
        fs.writeFileSync(here ? name : '/' + name, data);
    }
}

const [wasmFile, ...args] = process.argv.slice(2);
let portName = args[0];
if (args[0] === 'prepare' || args[0] === 'debug') portName = args[1];
else if (args[0] === '--board') portName = args[2];
const stdout = text => process.stdout.write(text);
const wasi = new MemWasi({ args: ['cbrun', ...args], files: new DiskFiles(), stdout });
const module = new WebAssembly.Module(fs.readFileSync(wasmFile));
process.exitCode = await wasi.runAsync(module, serialImports(wasi, new SystemPort(portName)));
