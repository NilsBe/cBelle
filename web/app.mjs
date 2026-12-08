// The page: loads cbelle.wasm and files.json (the library and the examples), gives them to the worker, sends the
// source on "Compile and run" with the target chosen and shows what comes back: the output of a WebAssembly program
// that ran here, or the files of a program for another target to download. Stop ends the worker and starts a new one.
import * as board from './board.mjs';

const $ = id => document.getElementById(id);
const source = $('source'), output = $('output'), status = $('status'), downloads = $('downloads');
const runButton = $('run'), stopButton = $('stop'), example = $('example'), target = $('target');

let cbelleBytes = null, files = null, worker = null, busy = false, built = null, current = 'program';
const urls = [];                // the object URLs of the downloads, freed before the next ones

function startWorker() {
    worker = new Worker(new URL('./worker.mjs', import.meta.url), { type: 'module' });
    worker.onmessage = event => receive(event.data);
    worker.onerror = event => {
        show(`The worker stopped: ${event.message}\n`, 'error');
        finish();
    };
    worker.postMessage({ cbelle: cbelleBytes.slice(0), lib: files.lib });
}

function show(text, cls) {
    if (cls) {
        const span = document.createElement('span');
        span.className = cls;
        span.textContent = text;
        output.appendChild(span);
    } else output.appendChild(document.createTextNode(text));
    output.scrollTop = output.scrollHeight;
}

function finish() {
    busy = false;
    runButton.disabled = false;
    stopButton.disabled = true;
    stopButton.classList.remove('running');
    boardButtons(true);
}

const ms = t => (t < 10 ? t.toFixed(1) : Math.round(t)) + ' ms';
const runsHere = () => target.value === 'wasm32-wasi';

// what to do with a program of the target after the download (shown under the links)
function hint(t) {
    if (t === 'macos-arm64') return 'chmod +x and codesign -s - before the start (macOS runs it only signed)';
    if (t.startsWith('linux') || t.startsWith('macos')) return 'chmod +x before the start';
    if (t.startsWith('windows')) return '';
    return 'for the Asmonite console of the board (Asmonite or cbrun loads it)';
}

function offer(list) {
    for (const u of urls.splice(0)) URL.revokeObjectURL(u);
    downloads.textContent = '';
    for (const f of list) {
        const url = URL.createObjectURL(new Blob([f.data], { type: 'application/octet-stream' }));
        urls.push(url);
        const a = document.createElement('a');
        a.href = url;
        a.download = f.name;
        a.textContent = `⬇ ${f.name} (${f.data.length} bytes)`;
        downloads.appendChild(a);
    }
    const h = hint(target.value);
    if (h) {
        const span = document.createElement('span');
        span.textContent = h;
        downloads.appendChild(span);
    }
    downloads.hidden = false;
}

function receive(m) {
    switch (m.kind) {
    case 'compile':
        show(m.text, 'error');
        break;
    case 'compiled':
        if (m.code !== 0) {
            boardAction = null;
            status.textContent = `Not translated (exit code ${m.code}), ${ms(m.ms)}`;
            finish();
        } else if (runsHere()) status.textContent = `Translated in ${ms(m.ms)} (${m.size} bytes); running …`;
        else status.textContent = `Translated for ${target.value} in ${ms(m.ms)} (${m.size} bytes)`;
        break;
    case 'files':
        built = m.files;
        offer(m.files);
        if (boardAction) {
            const flash = boardAction === 'flash';
            boardAction = null;
            onBoard(() => board.runProgram(target.value, m.files, flash, text => show(text)));
        } else finish();
        break;
    case 'output':
        show(m.text);
        break;
    case 'exit':
        status.textContent = status.textContent.replace(/; running …$/, '') +
            `; ran in ${ms(m.ms)}, exit code ${m.code}`;
        finish();
        break;
    case 'error':
        show(m.text + '\n', 'error');
        status.textContent = 'Stopped with an error';
        finish();
        break;
    }
}

function run() {
    if (busy || !worker) return;
    busy = true;
    built = null;
    runButton.disabled = true;
    stopButton.disabled = false;
    stopButton.classList.add('running');      // red while something runs
    boardButtons(false);
    output.textContent = '';
    downloads.hidden = true;
    status.textContent = 'Translating …';
    worker.postMessage({ source: source.value, args: $('args').value, stdin: $('stdin').value,
                         target: target.value, name: current, map: $('map').checked || boardAction !== null });
}

// ---------- the board (board.mjs) ----------

let boardAction = null;         // 'ram' or 'flash': the program goes onto the board when it is translated

function boardButtons(on) {
    const ready = on && board.connected();
    for (const id of ['ram', 'flash', 'prepare']) $(id).disabled = !ready;
    $('connect').disabled = !on;
}

// work on the board (cbrun): Stop ends it; its end in the status; next: the button to go on with after it (green)
async function onBoard(work, next) {
    busy = true;
    runButton.disabled = true;
    stopButton.disabled = false;
    stopButton.classList.add('running');      // red while something runs
    boardButtons(false);
    $('board-input').hidden = false;
    status.textContent = `On the board (${target.value}) …`;
    try {
        const code = await work();
        if (code === 'stopped') status.textContent = 'Stopped (the program on the board goes on)';
        else status.textContent = code === 0 ? 'Done' : `cbrun ended with exit code ${code}`;
        if (code === 0 && next) {
            $(next).classList.add('next');
            status.textContent += `; next: ${$(next).textContent}`;
        }
    } catch (e) {
        show(`${e.message}\n`, 'error');
        status.textContent = 'Stopped with an error';
    }
    $('board-input').hidden = true;
    $('drive').hidden = true;
    finish();
    boardButtons(true);
}

$('connect').onclick = async () => {
    try {
        $('port-name').textContent = await board.connect();
    } catch (e) {
        if (e.name !== 'NotFoundError') show(`${e.message}\n`, 'error');     // NotFoundError: no port chosen
        return;
    }
    boardButtons(true);
};
$('ram').onclick = () => {
    $('ram').classList.remove('next');
    boardAction = 'ram';
    run();
};
$('flash').onclick = () => {
    $('ram').classList.remove('next');
    boardAction = 'flash';
    run();
};
$('prepare').onclick = () => {
    const what = `Prepare the board: the console of Asmonite for the ${target.value} goes into its flash. Go on?`;
    if (!confirm(what)) return;
    output.textContent = '';
    if (target.value.startsWith('pico')) $('drive').hidden = false;
    onBoard(() => board.prepare(target.value, false, text => show(text)), 'ram');
};
$('drive').onclick = async () => {
    try {
        const name = await board.chooseDrive();          // the root of a drive is named "\" in Chrome
        show(name.length > 1 ? `[the drive ${name}]\n` : '[the drive is chosen]\n');
    } catch (e) {
        show(`${e.message}\n`, 'error');
    }
};
$('send').addEventListener('keydown', event => {
    if (event.key !== 'Enter') return;
    board.send($('send').value + '\r');
    $('send').value = '';
});

function stop() {
    if (board.busy()) {
        board.stop();
        return;
    }
    if (!busy) return;
    worker.terminate();
    show('\n[stopped]\n', 'error');
    status.textContent = 'Stopped';
    finish();
    startWorker();
}

// an example into the editor; cbelle.c (the compiler, 380 KB) is fetched when it is chosen
async function choose(name) {
    const e = files.examples.find(x => x.name === name);
    if (!e) return;
    if (e.source === undefined) {
        status.textContent = `Loading ${e.file} …`;
        e.source = await (await fetch(e.file, board.FRESH)).text();
        status.textContent = 'Ready';
    }
    source.value = e.source;
    current = name;
    $('args').value = name === 'args' ? 'one two three' : '';
    output.textContent = '';
    downloads.hidden = true;
}

function targetChanged() {
    runButton.textContent = runsHere() ? 'Compile and run' : 'Compile';
    $('map-label').hidden = runsHere();
    downloads.hidden = true;
    const b = board.isBoard(target.value);
    $('board').hidden = !b || !board.hasSerial();
    $('no-serial').hidden = !b || board.hasSerial();
    $('drive').hidden = true;
    $('ram').classList.remove('next');
}

// Tab inserts four blanks, Ctrl+Enter runs
source.addEventListener('keydown', event => {
    if (event.key === 'Tab' && !event.shiftKey) {
        event.preventDefault();
        source.setRangeText('    ', source.selectionStart, source.selectionEnd, 'end');
    } else if (event.key === 'Enter' && (event.ctrlKey || event.metaKey)) {
        event.preventDefault();
        run();
    }
});
runButton.onclick = run;
stopButton.onclick = stop;
example.onchange = () => choose(example.value);
target.onchange = targetChanged;

async function load() {
    try {
        const [wasm, json] = await Promise.all([fetch('cbelle.wasm', board.FRESH), fetch('files.json', board.FRESH)]);
        if (!wasm.ok || !json.ok) throw new Error('cbelle.wasm or files.json is missing');
        cbelleBytes = await wasm.arrayBuffer();
        files = await json.json();
    } catch (e) {
        status.textContent = `The compiler could not be loaded: ${e.message}`;
        return;
    }
    for (const e of files.examples) example.add(new Option(e.name + '.c' + (e.note ? ` (${e.note})` : ''), e.name));
    await choose(files.examples[0].name);
    targetChanged();
    startWorker();
    runButton.disabled = false;
    status.textContent = `Ready (cbelle.wasm, ${Math.round(cbelleBytes.byteLength / 1024)} KB)`;
    // ?selftest: every example translated and run one after the other, then hello.c for every other target, the
    // result into the status and data-selftest of the body (tests)
    if (new URLSearchParams(location.search).has('selftest')) selftest();
}

function whenDone() {
    return new Promise(resolve => {
        const check = setInterval(() => {
            if (!busy) {
                clearInterval(check);
                resolve();
            }
        }, 20);
    });
}

async function selftest() {
    const results = [];
    target.value = 'wasm32-wasi';
    targetChanged();
    for (const e of files.examples) {
        if (e.source === undefined) continue;       // cbelle.c: not a program that runs here
        await choose(e.name);
        $('args').value = '';
        const expected = e.source.split('\n').filter(l => l.startsWith('// expect-output:'))
            .map(l => l.slice(18).replace(/\r$/, ''));
        const done = whenDone();
        run();
        await done;
        const lines = output.textContent.replace(/\n$/, '').split('\n');
        const ok = expected.every((l, i) => (lines[i] ?? '').trimEnd() === l.trimEnd());
        results.push(`${e.name}:${ok ? 'ok' : 'WRONG'}`);
    }
    await choose('hello');
    for (const option of target.options) {
        if (option.value === 'wasm32-wasi') continue;
        target.value = option.value;
        targetChanged();
        const done = whenDone();
        run();
        await done;
        results.push(`${option.value}:${built && built[0].data.length > 0 ? 'ok' : 'WRONG'}`);
    }
    target.value = 'wasm32-wasi';
    targetChanged();
    document.body.setAttribute('data-selftest', results.join(' '));
    status.textContent = 'selftest ' + results.join(' ');
}

load();
