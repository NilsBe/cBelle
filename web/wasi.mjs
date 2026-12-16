// WASI (wasi_snapshot_preview1) for the browser and for Node, without a library: the functions that cbelle.wasm and
// the programs of cBelle (lib/wasi) call, over a file system in memory. The folder of the program is fd 3 (as the
// first preopened folder of a WASI runtime); its files are a Map of names ("prog.c", "lib/wasi/console.c") to bytes.
//
//     const wasi = new MemWasi({ args: ['prog'], files, stdout: text => ..., stdin: bytes });
//     const code = wasi.run(module);     // the exit code of the program

const ERRNO_SUCCESS = 0, ERRNO_BADF = 8, ERRNO_INVAL = 28, ERRNO_NOENT = 44, ERRNO_NOSYS = 52;
const OFLAGS_CREAT = 1, OFLAGS_TRUNC = 8;
const PREOPEN_FD = 3;

// the end of the program: proc_exit throws it, run catches it
class ProcExit {
    constructor(code) {
        this.code = code;
    }
}

// "./a/../b/c.c" -> "b/c.c"; null if it leaves the folder
export function normalPath(path) {
    const parts = [];
    for (const part of path.replace(/\\/g, '/').split('/')) {
        if (part === '' || part === '.') continue;
        if (part === '..') {
            if (parts.length === 0) return null;
            parts.pop();
        } else parts.push(part);
    }
    return parts.join('/');
}

export class MemWasi {
    // args: the arguments (the first one the name of the program); files: a Map of name -> Uint8Array (written files
    // go into it); stdout(text): the output of fd 1 and 2; stdin: the bytes of fd 0 (Uint8Array, else none)
    constructor({ args = ['program'], files = new Map(), stdout = () => {}, stdin = new Uint8Array(0) } = {}) {
        this.args = args.map(a => new TextEncoder().encode(a + '\0'));
        this.files = files;
        this.stdout = stdout;
        this.stdin = stdin;
        this.stdinAt = 0;
        this.open = new Map();          // fd -> { name, at }
        this.nextFd = PREOPEN_FD + 1;
        this.decoder = new TextDecoder();
        this.memory = null;
    }

    view() {
        return new DataView(this.memory.buffer);
    }

    bytes(at, n) {
        return new Uint8Array(this.memory.buffer, at, n);
    }

    // the iovecs at iovs: [address, length] each
    iovecs(iovs, count) {
        const v = this.view(), list = [];
        for (let i = 0; i < count; i++) list.push([v.getUint32(iovs + 8 * i, true), v.getUint32(iovs + 8 * i + 4, true)]);
        return list;
    }

    // the functions of WASI as the module imports them (the others answer ENOSYS)
    imports(module) {
        const own = {
            args_sizes_get: (count, size) => {
                const v = this.view();
                v.setUint32(count, this.args.length, true);
                v.setUint32(size, this.args.reduce((n, a) => n + a.length, 0), true);
                return ERRNO_SUCCESS;
            },
            args_get: (argv, buf) => {
                const v = this.view();
                this.args.forEach((a, i) => {
                    v.setUint32(argv + 4 * i, buf, true);
                    this.bytes(buf, a.length).set(a);
                    buf += a.length;
                });
                return ERRNO_SUCCESS;
            },
            environ_sizes_get: (count, size) => {
                const v = this.view();
                v.setUint32(count, 0, true);
                v.setUint32(size, 0, true);
                return ERRNO_SUCCESS;
            },
            environ_get: () => ERRNO_SUCCESS,
            fd_write: (fd, iovs, count, done) => {
                let n = 0;
                for (const [at, length] of this.iovecs(iovs, count)) {
                    const data = this.bytes(at, length);
                    if (fd === 1 || fd === 2) this.stdout(this.decoder.decode(data, { stream: true }));
                    else {
                        const f = this.open.get(fd);
                        if (!f) return ERRNO_BADF;
                        if (f.at + length > f.data.length) {
                            const grown = new Uint8Array(Math.max(f.at + length, 2 * f.data.length));
                            grown.set(f.data.subarray(0, f.size));
                            f.data = grown;
                        }
                        f.data.set(data, f.at);
                        f.at += length;
                        f.size = Math.max(f.size, f.at);
                        f.written = true;
                    }
                    n += length;
                }
                this.view().setUint32(done, n, true);
                return ERRNO_SUCCESS;
            },
            fd_read: (fd, iovs, count, done) => {
                let n = 0;
                for (const [at, length] of this.iovecs(iovs, count)) {
                    let source, from;
                    if (fd === 0) {
                        source = this.stdin;
                        from = this.stdinAt;
                    } else {
                        const f = this.open.get(fd);
                        if (!f) return ERRNO_BADF;
                        source = f.data.subarray(0, f.size);
                        from = f.at;
                    }
                    const k = Math.max(0, Math.min(length, source.length - from));
                    this.bytes(at, k).set(source.subarray(from, from + k));
                    if (fd === 0) this.stdinAt += k;
                    else this.open.get(fd).at += k;
                    n += k;
                    if (k < length) break;
                }
                this.view().setUint32(done, n, true);
                return ERRNO_SUCCESS;
            },
            fd_seek: (fd, offset, whence, position) => {
                const f = this.open.get(fd);
                if (!f) return ERRNO_BADF;
                const base = whence === 0 ? 0 : whence === 1 ? f.at : f.size;
                const at = base + Number(offset);
                if (at < 0) return ERRNO_INVAL;
                f.at = at;
                this.view().setBigUint64(position, BigInt(at), true);
                return ERRNO_SUCCESS;
            },
            fd_close: fd => (this.close(fd) ? ERRNO_SUCCESS : ERRNO_BADF),
            path_open: (dirfd, dirflags, path, pathLength, oflags, rights, inheriting, fdflags, opened) => {
                if (dirfd !== PREOPEN_FD) return ERRNO_BADF;
                const name = normalPath(this.decoder.decode(this.bytes(path, pathLength).slice()));
                if (name === null || name === '') return ERRNO_NOENT;
                if (!this.files.has(name) && !(oflags & OFLAGS_CREAT)) return ERRNO_NOENT;
                if (!this.files.has(name) || (oflags & OFLAGS_TRUNC)) this.files.set(name, new Uint8Array(0));
                const data = this.files.get(name);
                const f = { name, at: 0, data, size: data.length, written: false };
                const fd = this.nextFd++;
                this.open.set(fd, f);
                this.view().setUint32(opened, fd, true);
                return ERRNO_SUCCESS;
            },
            path_unlink_file: (dirfd, path, pathLength) => {
                const name = this.pathAt(dirfd, path, pathLength);
                if (name === null || !this.files.delete(name)) return ERRNO_NOENT;
                return ERRNO_SUCCESS;
            },
            path_rename: (dirfd, path, pathLength, newDirfd, newPath, newLength) => {
                const name = this.pathAt(dirfd, path, pathLength), to = this.pathAt(newDirfd, newPath, newLength);
                if (name === null || to === null || !this.files.has(name)) return ERRNO_NOENT;
                this.files.set(to, this.files.get(name));
                if (to !== name) this.files.delete(name);
                return ERRNO_SUCCESS;
            },
            clock_time_get: (clock, precision, time) => {
                const ns = clock === 0 ? BigInt(Date.now()) * 1000000n : BigInt(Math.round(performance.now() * 1e6));
                this.view().setBigUint64(time, ns, true);
                return ERRNO_SUCCESS;
            },
            proc_exit: code => {
                throw new ProcExit(code);
            },
        };
        const wasi = {};
        for (const imp of WebAssembly.Module.imports(module)) {
            if (imp.module !== 'wasi_snapshot_preview1' || imp.kind !== 'function') continue;
            wasi[imp.name] = own[imp.name] ?? (() => ERRNO_NOSYS);
        }
        return { wasi_snapshot_preview1: wasi };
    }

    // the name of a file in the folder of the program (path_unlink_file, path_rename); null if it is none
    pathAt(dirfd, path, pathLength) {
        if (dirfd !== PREOPEN_FD) return null;
        const name = normalPath(this.decoder.decode(this.bytes(path, pathLength).slice()));
        return name === '' ? null : name;
    }

    // the file fd closed: what was written goes into the file system; false if it is not open
    close(fd) {
        const f = this.open.get(fd);
        if (!f) return false;
        if (f.written) this.files.set(f.name, f.data.slice(0, f.size));
        this.open.delete(fd);
        return true;
    }

    // the same with imports of other modules whose functions may wait ({ serial: { name: async function } }): each
    // one in WebAssembly.Suspending, _start in WebAssembly.promising (JSPI), so the C of the program waits for them;
    // a promise of the exit code. An exception of an import (Stop) ends the program: it comes out of the promise.
    async runAsync(module, more) {
        const imports = this.imports(module);
        for (const [name, functions] of Object.entries(more)) {
            imports[name] = {};
            for (const [f, body] of Object.entries(functions)) imports[name][f] = new WebAssembly.Suspending(body);
        }
        const instance = new WebAssembly.Instance(module, imports);
        this.memory = instance.exports.memory;
        try {
            await WebAssembly.promising(instance.exports._start)();
        } catch (e) {
            if (e instanceof ProcExit) return e.code;
            throw e;
        } finally {
            for (const fd of [...this.open.keys()]) this.close(fd);
        }
        return 0;
    }

    // the program of module: _start; its exit code (0 when _start returns)
    run(module) {
        const instance = new WebAssembly.Instance(module, this.imports(module));
        this.memory = instance.exports.memory;
        try {
            instance.exports._start();
        } catch (e) {
            if (e instanceof ProcExit) return e.code;
            throw e;
        } finally {
            for (const fd of [...this.open.keys()]) this.close(fd);
        }
        return 0;
    }
}
