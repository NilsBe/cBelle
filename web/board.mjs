// The board on the page: Web Serial (Chrome, Edge) and cbrun.wasm, the uploader of cBelle, which does what cbrun
// does in a terminal: a program into the RAM or into the flash of the board and started, its output here, and
// Prepare Board (the console of Asmonite onto the board: the ESP32 family over its boot ROM, the Picos over the drive
// of their USB boot, which the user chooses here). cbrun runs in this thread: JSPI lets it wait for the port.
import { MemWasi } from './wasi.mjs';
import { serialImports, WebSerialPort, Stopped } from './serial.mjs';

const BOARDS = ['esp32', 'esp32s3', 'esp32c3', 'esp32s31', 'pico', 'pico2'];
export const isBoard = target => BOARDS.includes(target);
export const hasSerial = () => 'serial' in navigator && typeof WebAssembly.Suspending === 'function';

let cbrun = null;               // the module of cbrun.wasm
let port = null;                // a WebSerialPort
let running = false;
let driveFiles = null;          // the files of a run of Prepare for a Pico (its drive goes in there)

async function cbrunModule() {
    if (!cbrun) {
        const r = await fetch('cbrun.wasm');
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

// the port the user chooses in the window of the browser
export async function connect() {
    const p = await navigator.serial.requestPort();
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

async function runCbrun(args, files, show) {
    const module = await cbrunModule();
    const wasi = new MemWasi({ args: ['cbrun', ...args], files, stdout: show });
    running = true;
    port.stopped = false;
    try {
        return await wasi.runAsync(module, serialImports(wasi, port));
    } catch (e) {
        if (e instanceof Stopped) return 'stopped';
        throw e;
    } finally {
        running = false;
        await port.close();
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
    const list = await (await fetch('consoles/consoles.json')).json();
    if (!driveFiles) driveFiles = new Files();
    const files = driveFiles;
    driveFiles = null;
    await Promise.all(list.map(async name => {
        const r = await fetch('consoles/' + name);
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

// a line from the keyboard to the board while a program runs (its get_char)
export async function send(text) {
    if (running && port) await port.write(new TextEncoder().encode(text));
}

export function stop() {
    if (port) port.stop();
}
