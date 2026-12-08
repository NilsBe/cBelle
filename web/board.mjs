// The board on the page: Web Serial (Chrome, Edge) and cbrun.wasm, the uploader of cBelle, which does what cbrun
// does in a terminal: a program into the RAM or into the flash of the board and started, its output here, and
// Prepare Board (the console of Asmonite onto the board: the ESP32 family over its boot ROM, the Picos over the drive
// of their USB boot, which the user chooses here). cbrun runs in this thread: JSPI lets it wait for the port.
import { MemWasi } from './wasi.mjs';
import { serialImports, WebSerialPort, Stopped } from './serial.mjs';

// the server sends no Cache-Control: fetch asks it each time (304 when unchanged), so that after an upload the
// consoles, cbrun.wasm and the library fit the page and one another
export const FRESH = { cache: 'no-cache' };

const BOARDS = ['esp32', 'esp32s3', 'esp32c3', 'esp32s31', 'pico', 'pico2'];
export const isBoard = target => BOARDS.includes(target);
export const hasSerial = () => 'serial' in navigator && typeof WebAssembly.Suspending === 'function';
// the page may write onto a drive the user chooses (Chrome, Edge); elsewhere (Firefox) the console of a Pico comes as a
// file to download, which the user puts onto its drive
export const hasDrivePicker = () => typeof window.showDirectoryPicker === 'function';

let cbrun = null;               // the module of cbrun.wasm
let port = null;                // a WebSerialPort
let running = false;
let driveFiles = null;          // the files of a run of Prepare for a Pico (its drive goes in there)

async function cbrunModule() {
    if (!cbrun) {
        const r = await fetch('cbrun.wasm', FRESH);
        if (!r.ok) throw new Error('cbrun.wasm is missing');
        cbrun = await WebAssembly.compile(await r.arrayBuffer());
    }
    return cbrun;
}

export function connected() {
    return port !== null;
}

export function busy() {
    return running;
}

// the USB ids of the chips of the boards (for the filter of the window of the ports): Espressif (USB-JTAG of the
// S3, C3, S31), Silicon Labs (CP210x), WCH (CH340, CH9102, CH343), FTDI, Raspberry Pi (the Picos), the console of
// Asmonite on a Pico (1209:0001)
export const BOARD_CHIPS = [0x303A, 0x10C4, 0x1A86, 0x0403, 0x2E8A, 0x1209].map(id => ({ usbVendorId: id }));

// the port the user chooses in the window of the browser (filters: only these chips in the window)
export async function connect(filters) {
    const p = await navigator.serial.requestPort(filters ? { filters } : {});
    port = new WebSerialPort(p);
    const info = p.getInfo();
    if (info.usbVendorId === undefined) return 'a serial port';
    const hex = v => v.toString(16).toUpperCase().padStart(4, '0');
    return `USB ${hex(info.usbVendorId)}:${hex(info.usbProductId)}`;
}

// The files of a run of cbrun, a Map for MemWasi: a file that cbrun writes onto drive/ (the UF2 of a Pico) goes onto
// the drive the user chose; then the drive is gone for cbrun (the Pico starts the console, as a real drive goes)
class Files extends Map {
    constructor(entries) {
        super(entries);
        this.drive = null;
        this.writing = null;
    }

    set(name, data) {
        super.set(name, data);
        if (this.drive && name.startsWith('drive/') && name !== 'drive/INFO_UF2.TXT' && data.length > 0) {
            const base = name.slice(6);
            this.writing = (async () => {
                const handle = await this.drive.getFileHandle(base, { create: true });
                const w = await handle.createWritable();
                await w.write(data);
                await w.close().catch(() => {});      // the Pico may restart before the close
                this.delete('drive/INFO_UF2.TXT');
            })();
        }
        return this;
    }
}

// the drive of the USB boot of a Pico (RPI-RP2, RP2350), chosen by the user: its INFO_UF2.TXT for cbrun
export async function chooseDrive() {
    const dir = await window.showDirectoryPicker({ id: 'pico-drive', mode: 'readwrite' });
    const info = await (await (await dir.getFileHandle('INFO_UF2.TXT')).getFile()).arrayBuffer();
    if (!driveFiles) driveFiles = new Files();
    driveFiles.drive = dir;
    driveFiles.set('drive/INFO_UF2.TXT', new Uint8Array(info));
    return dir.name;
}

// no port (cbrun prepare - pico: a Pico in its USB boot): it does not open; Stop ends the wait for its drive
class NoPort {
    constructor() {
        this.stopped = false;
    }

    async open() {
        return false;
    }

    async close() {
    }

    async read() {
        if (this.stopped) throw new Stopped();
        return new Uint8Array(0);
    }

    async write() {
    }

    async lines() {
    }

    async purge() {
    }

    stop() {
        this.stopped = true;
    }
}

let current = null;             // the port of the run of cbrun now (port or a NoPort)

async function runCbrun(args, files, show, p = port) {
    const module = await cbrunModule();
    const wasi = new MemWasi({ args: ['cbrun', ...args], files, stdout: show });
    running = true;
    current = p;
    p.stopped = false;
    try {
        return await wasi.runAsync(module, serialImports(wasi, p));
    } catch (e) {
        if (e instanceof Stopped) return 'stopped';
        throw e;
    } finally {
        running = false;
        current = null;
        await p.close();
    }
}

// the program (files: [{ name, data }], the program and its map) into the RAM (flash false) or into the flash of
// the board, started; its output to show until stop
export async function runProgram(board, built, flash, show) {
    const files = new Files();
    for (const f of built) files.set(f.name, f.data);
    const program = built.find(f => !f.name.endsWith('.map')).name;
    const args = ['--board', board, 'web', program];
    if (flash) args.push('--boot');
    return runCbrun(args, files, show);
}

// Prepare Board: the console of the board from consoles/ of the page (the list in consoles.json)
export async function prepare(board, force, show) {
    const list = await (await fetch('consoles/consoles.json', FRESH)).json();
    if (!driveFiles) driveFiles = new Files();
    const files = driveFiles;
    driveFiles = null;
    await Promise.all(list.map(async name => {
        const r = await fetch('consoles/' + name, FRESH);
        if (!r.ok) throw new Error(`consoles/${name} is missing`);
        files.set('consoles/' + name, new Uint8Array(await r.arrayBuffer()));
    }));
    if (board.startsWith('pico')) driveFiles = files;      // the drive can still be chosen while cbrun waits
    try {
        const args = ['prepare', 'web', board, 'consoles'];
        if (force) args.push('--force');
        return await runCbrun(args, files, show);
    } finally {
        driveFiles = null;
    }
}

// a Pico in its USB boot (BOOTSEL held while it was plugged in), without a port: the console onto the drive the user
// chose before (chooseDrive). The console then has a new port, which the user chooses (connect); prepare there does
// the rest (its files)
export async function prepareDrive(board, show) {
    const list = await (await fetch('consoles/consoles.json', FRESH)).json();
    if (!driveFiles) throw new Error('no drive chosen');
    const files = driveFiles;
    await Promise.all(list.map(async name => {
        const r = await fetch('consoles/' + name, FRESH);
        if (!r.ok) throw new Error(`consoles/${name} is missing`);
        files.set('consoles/' + name, new Uint8Array(await r.arrayBuffer()));
    }));
    try {
        return await runCbrun(['prepare', '-', board, 'consoles'], files, show, new NoPort());
    } finally {
        driveFiles = null;
    }
}

// a line from the keyboard to the board while a program runs (its get_char)
export async function send(text) {
    if (running && port) await port.write(new TextEncoder().encode(text));
}

export function stop() {
    if (current) current.stop();
    else if (port) port.stop();
}
