// The port of cbrun.wasm (cbrun/cbrun.c with __wasm__): the imports of its module "serial" over a port object, for
// the page (WebSerialPort: Web Serial in Chrome and Edge) and for the tests in Node (a pseudo terminal, see
// cbrun/wasm_host.mjs). Each import may wait: MemWasi.runAsync lets the C of cbrun wait for it (JSPI).
//
// A port object: async open(baud) -> true/false, async close(), async read(n, ms) -> Uint8Array (what came, up to n,
// waiting up to ms for the first byte), async write(bytes), async lines(dtr, rts) (null: as it is), async purge().
// stop(): the next read throws (Stop on the page); cbrun ends there.

export class Stopped extends Error {
    constructor() {
        super('stopped');
    }
}

const sleep = ms => new Promise(resolve => setTimeout(resolve, ms));

// the imports of the module "serial" for the program of wasi (a MemWasi: its memory) over port
export function serialImports(wasi, port) {
    const line = v => (v < 0 ? null : v !== 0);
    return {
        serial: {
            serial_open: async baud => ((await port.open(baud)) ? 1 : 0),
            serial_close: async () => {
                await port.close();
            },
            serial_read: async (buf, n, ms) => {
                const got = await port.read(n, ms);
                wasi.bytes(buf, got.length).set(got);
                return got.length;
            },
            serial_write: async (buf, n) => {
                await port.write(wasi.bytes(buf, n).slice());
            },
            serial_lines: async (dtr, rts) => {
                await port.lines(line(dtr), line(rts));
            },
            serial_purge: async () => {
                await port.purge();
            },
            serial_sleep: async ms => {
                if (port.stopped) throw new Stopped();
                await sleep(ms);
            },
        },
    };
}

// Web Serial: the SerialPort the user chose (navigator.serial.requestPort). Its bytes come in a loop of the reader
// into a queue; read takes from it.
export class WebSerialPort {
    constructor(serialPort) {
        this.port = serialPort;
        this.queue = [];            // Uint8Arrays that came and were not read yet
        this.waiting = null;        // the resolve of a read that waits for bytes
        this.reader = null;
        this.loop = null;
        this.stopped = false;
        this.signals = { dataTerminalReady: false, requestToSend: false };
    }

    // A board that restarts over USB (a Pico, the USB JTAG of the ESP32-S3, -C3, -S31) comes back as another
    // SerialPort: then one the user has allowed before with the same USB ids
    async open(baud) {
        const info = this.port.getInfo();
        const same = p => p !== this.port && p.getInfo().usbVendorId === info.usbVendorId &&
            p.getInfo().usbProductId === info.usbProductId;
        const others = navigator.serial ? (await navigator.serial.getPorts()).filter(same) : [];
        for (const p of [this.port, ...others]) {
            try {
                await p.open({ baudRate: baud, bufferSize: 65536 });
            } catch (e) {
                continue;
            }
            this.port = p;
            this.queue = [];
            this.loop = this.readLoop();
            return true;
        }
        return false;
    }

    async readLoop() {
        while (this.port.readable) {
            this.reader = this.port.readable.getReader();
            try {
                while (true) {
                    const { value, done } = await this.reader.read();
                    if (done) return;
                    if (value && value.length > 0) {
                        this.queue.push(value);
                        if (this.waiting) this.waiting();
                    }
                }
            } catch (e) {
                // a break or a framing error: read on; the port is gone: readable is null
            } finally {
                this.reader.releaseLock();
                this.reader = null;
            }
        }
    }

    async close() {
        if (this.reader) await this.reader.cancel().catch(() => {});
        if (this.loop) await this.loop;
        this.loop = null;
        await this.port.close().catch(() => {});
    }

    take(n) {
        const out = new Uint8Array(n);
        let k = 0;
        while (k < n && this.queue.length > 0) {
            const first = this.queue[0];
            const m = Math.min(n - k, first.length);
            out.set(first.subarray(0, m), k);
            k += m;
            if (m === first.length) this.queue.shift();
            else this.queue[0] = first.subarray(m);
        }
        return out.subarray(0, k);
    }

    async read(n, ms) {
        if (this.stopped) throw new Stopped();
        if (this.queue.length === 0) {
            await new Promise(resolve => {
                const timer = setTimeout(resolve, ms);
                this.waiting = () => {
                    clearTimeout(timer);
                    resolve();
                };
            });
            this.waiting = null;
            if (this.stopped) throw new Stopped();
        }
        return this.take(n);
    }

    async write(bytes) {
        const writer = this.port.writable.getWriter();
        try {
            await writer.write(bytes);
        } finally {
            writer.releaseLock();
        }
    }

    async lines(dtr, rts) {
        if (dtr !== null) this.signals.dataTerminalReady = dtr;
        if (rts !== null) this.signals.requestToSend = rts;
        await this.port.setSignals({ ...this.signals });
    }

    async purge() {
        await sleep(5);
        this.queue = [];
    }

    stop() {
        this.stopped = true;
        if (this.waiting) this.waiting();
    }
}
