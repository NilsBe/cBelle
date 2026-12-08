// The page: loads cbelle.wasm and files.json (the library and the examples), gives them to the worker, sends the
// source on "Compile and run" and shows what comes back. Stop ends the worker and starts a new one.
const $ = id => document.getElementById(id);
const source = $('source'), output = $('output'), status = $('status');
const runButton = $('run'), stopButton = $('stop'), example = $('example');

let cbelleBytes = null, files = null, worker = null, busy = false;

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
}

const ms = t => (t < 10 ? t.toFixed(1) : Math.round(t)) + ' ms';

function receive(m) {
    switch (m.kind) {
    case 'compile':
        show(m.text, 'error');
        break;
    case 'compiled':
        if (m.code !== 0) {
            status.textContent = `Not translated (exit code ${m.code}), ${ms(m.ms)}`;
            finish();
        } else status.textContent = `Translated in ${ms(m.ms)} (${m.size} bytes); running …`;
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
    runButton.disabled = true;
    stopButton.disabled = false;
    output.textContent = '';
    status.textContent = 'Translating …';
    worker.postMessage({ source: source.value, args: $('args').value, stdin: $('stdin').value });
}

function stop() {
    if (!busy) return;
    worker.terminate();
    show('\n[stopped]\n', 'error');
    status.textContent = 'Stopped';
    finish();
    startWorker();
}

function choose(name) {
    const e = files.examples.find(x => x.name === name);
    if (!e) return;
    source.value = e.source;
    $('args').value = name === 'args' ? 'one two three' : '';
    output.textContent = '';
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

async function load() {
    try {
        const [wasm, json] = await Promise.all([fetch('cbelle.wasm'), fetch('files.json')]);
        if (!wasm.ok || !json.ok) throw new Error('cbelle.wasm or files.json is missing');
        cbelleBytes = await wasm.arrayBuffer();
        files = await json.json();
    } catch (e) {
        status.textContent = `The compiler could not be loaded: ${e.message}`;
        return;
    }
    for (const e of files.examples) example.add(new Option(e.name + '.c', e.name));
    choose(files.examples[0].name);
    startWorker();
    runButton.disabled = false;
    status.textContent = `Ready (cbelle.wasm, ${Math.round(cbelleBytes.byteLength / 1024)} KB)`;
    // ?selftest: every example translated and run one after the other, the result into the status (tests)
    if (new URLSearchParams(location.search).has('selftest')) selftest();
}

async function selftest() {
    const results = [];
    for (const e of files.examples) {
        choose(e.name);
        $('args').value = '';
        const expected = e.source.split('\n').filter(l => l.startsWith('// expect-output:'))
            .map(l => l.slice(18).replace(/\r$/, ''));
        const done = new Promise(resolve => {
            const check = setInterval(() => {
                if (!busy) {
                    clearInterval(check);
                    resolve();
                }
            }, 20);
        });
        run();
        await done;
        const lines = output.textContent.replace(/\n$/, '').split('\n');
        const ok = expected.every((l, i) => (lines[i] ?? '').trimEnd() === l.trimEnd());
        results.push(`${e.name}:${ok ? 'ok' : 'WRONG'}`);
    }
    document.body.setAttribute('data-selftest', results.join(' '));
    status.textContent = 'selftest ' + results.join(' ');
}

load();
