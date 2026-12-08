// The board part of the page in Chrome or Edge, headless, without a board: a console of Asmonite made in JavaScript
// takes the place of navigator.serial (its packets P, H, R, E as cbrun/fake_console.py answers them). The page
// translates hello.c for the ESP32-C3, "Run on the board" gives it to cbrun.wasm, which loads it over the fake port
// (Web Serial, JSPI); the line the fake board writes must come into the output, Stop must end cbrun.
//
//     python web/build.py
//     python -m http.server 8765 --bind 127.0.0.1 --directory web/out
//     node web/test_board.mjs <chrome.exe or msedge.exe> [http://127.0.0.1:8765/]
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';

const browser = process.argv[2];
const url = process.argv[3] ?? 'http://127.0.0.1:8765/';
const port = 9300 + Math.floor(Math.random() * 500);
const profile = fs.mkdtempSync(path.join(os.tmpdir(), 'cbelle-board-'));
const child = spawn(browser, ['--headless=new', '--disable-gpu', `--remote-debugging-port=${port}`,
                              `--user-data-dir=${profile}`, 'about:blank'], { stdio: 'ignore' });
const sleep = ms => new Promise(r => setTimeout(r, ms));

// the fake console, as the page sees it: navigator.serial with one port
const FAKE = `(() => {
    const table = [];
    for (let n = 0; n < 256; n++) {
        let c = n;
        for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1;
        table.push(c >>> 0);
    }
    const crc32 = bytes => {
        let c = 0xFFFFFFFF;
        for (const b of bytes) c = table[(c ^ b) & 255] ^ (c >>> 8);
        return (c ^ 0xFFFFFFFF) >>> 0;
    };
    const text = s => new TextEncoder().encode(s);
    const packet = (cmd, data = new Uint8Array(0)) => {
        const body = new Uint8Array(3 + data.length);
        body[0] = cmd.charCodeAt(0);
        body[1] = data.length & 255;
        body[2] = data.length >> 8;
        body.set(data, 3);
        const out = new Uint8Array(body.length + 5);
        out[0] = 2;
        out.set(body, 1);
        new DataView(out.buffer).setUint32(1 + body.length, crc32(body), true);
        return out;
    };
    class FakePort {
        constructor() {
            this.log = [];
            this.ram = 0;
            this.buf = [];
            this.readable = null;
            this.writable = null;
        }
        getInfo() {
            return { usbVendorId: 0x303A, usbProductId: 0x1001 };
        }
        async open(options) {
            if (this.readable) throw new DOMException('open already', 'InvalidStateError');
            this.readable = new ReadableStream({ start: c => { this.ctrl = c; } });
            this.writable = new WritableStream({ write: chunk => this.got(chunk) });
            this.log.push('open ' + options.baudRate);
        }
        async close() {
            try { this.ctrl.close(); } catch (e) { }
            this.readable = null;
            this.writable = null;
            this.log.push('close');
        }
        async setSignals(s) {
        }
        send(bytes) {
            if (this.readable) this.ctrl.enqueue(bytes);
        }
        got(chunk) {
            this.buf.push(...chunk);
            while (this.buf.length > 0) {
                if (this.buf[0] !== 2) {
                    this.buf.shift();
                    continue;
                }
                if (this.buf.length < 4) return;
                const n = this.buf[2] | (this.buf[3] << 8);
                if (this.buf.length < 8 + n) return;
                const all = Uint8Array.from(this.buf.splice(0, 8 + n));
                const c = String.fromCharCode(all[1]);
                if (new DataView(all.buffer).getUint32(4 + n, true) !== crc32(all.subarray(1, 4 + n))) {
                    this.log.push('bad crc');
                    continue;
                }
                this.log.push(c);
                if (c === 'P') this.send(packet('k'));
                else if (c === 'H') this.send(packet('k', text('ESP32-C3 (fake)')));
                else if (c === 'R') {
                    this.ram += n - 4;
                    this.send(packet('k'));
                } else if (c === 'E') {
                    const k = packet('k'), line = text('hello from the fake board\\r\\n');
                    const both = new Uint8Array(k.length + line.length);
                    both.set(k);
                    both.set(line, k.length);
                    this.send(both);
                } else this.send(packet('e', text('not in the fake')));
            }
        }
    }
    const port = new FakePort();
    window.fakePort = port;
    const serial = { requestPort: async () => port, getPorts: async () => [port] };
    Object.defineProperty(navigator, 'serial', { value: serial });
})();`;

async function connect(address) {
    const ws = new WebSocket(address);
    await new Promise((r, fail) => {
        ws.onopen = r;
        ws.onerror = fail;
    });
    let id = 0;
    const waiting = new Map();
    ws.onmessage = event => {
        const m = JSON.parse(event.data);
        if (waiting.has(m.id)) {
            waiting.get(m.id)(m.result ?? m);
            waiting.delete(m.id);
        }
    };
    const send = (method, params = {}) => new Promise(r => {
        waiting.set(++id, r);
        ws.send(JSON.stringify({ id, method, params }));
    });
    return { ws, send };
}

async function main() {
    let pages = null;
    for (let i = 0; i < 50 && !pages; i++) {
        await sleep(200);
        try {
            pages = await (await fetch(`http://127.0.0.1:${port}/json/list`)).json();
        } catch { /* not up yet */ }
    }
    const page = pages.find(p => p.type === 'page');
    const { ws, send } = await connect(page.webSocketDebuggerUrl);
    const js = async expression => (await send('Runtime.evaluate', { expression, returnByValue: true,
                                                                    awaitPromise: true })).result?.value;
    const until = async (expression, ms) => {
        const end = Date.now() + ms;
        while (Date.now() < end) {
            if (await js(expression)) return true;
            await sleep(100);
        }
        return false;
    };
    await send('Page.enable');
    await send('Page.addScriptToEvaluateOnNewDocument', { source: FAKE });
    const t = Date.now();
    await send('Page.navigate', { url });
    const steps = [];
    const step = (name, ok) => {
        steps.push(`${ok ? 'ok' : 'WRONG'}: ${name}`);
        return ok;
    };
    const status = "document.getElementById('status').textContent";
    const out = "document.getElementById('output').textContent";
    let ok = step('the page is ready', await until(`${status}.startsWith('Ready')`, 30000));
    ok = ok && step('the fake port is there',
                    await js("typeof fakePort === 'object' && navigator.serial.getPorts !== undefined"));
    ok = ok && step('the board bar for esp32c3', await js(`(() => {
        const t = document.getElementById('target');
        t.value = 'esp32c3';
        t.dispatchEvent(new Event('change'));
        return !document.getElementById('board').hidden;
    })()`));
    ok = ok && step('connected', await js(`(async () => {
        document.getElementById('connect').click();
        await new Promise(r => setTimeout(r, 200));
        return !document.getElementById('ram').disabled;
    })()`));
    if (ok) await js("document.getElementById('ram').click()");
    ok = ok && step('the line of the fake board', await until(`${out}.includes('hello from the fake board')`, 30000));
    const log = ok ? await js('fakePort.log.join(" ")') : '';
    ok = ok && step(`the packets (${log})`, /P H .*R .*E/.test(log));
    ok = ok && step('the bytes into the RAM',
                    await js(`fakePort.ram > 0 && ${out}.includes(fakePort.ram + ' bytes into the RAM')`));
    const red = "document.getElementById('stop').classList.contains('running')";
    ok = ok && step('Stop is red while cbrun runs', await js(red));
    if (ok) await js("document.getElementById('stop').click()");
    ok = ok && step('Stop ends cbrun', await until(`${status}.startsWith('Stopped')`, 5000));
    ok = ok && step('Stop no longer red', !(await js(red)));
    const version = await js('navigator.userAgent');
    console.log(version.match(/(Edg|Chrome)\/[\d.]+/g).join(' '));
    console.log(steps.join('\n'));
    if (!ok) console.log('output:\n' + await js(out) + '\nstatus: ' + await js(status));
    console.log(`${((Date.now() - t) / 1000).toFixed(1)} s`);
    ws.close();
    return ok;
}

main().then(ok => {
    child.kill();
    process.exitCode = ok ? 0 : 1;
}, e => {
    console.log(String(e));
    child.kill();
    process.exitCode = 1;
});
