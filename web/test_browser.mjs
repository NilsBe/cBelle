// The page in a real browser, headless: Chrome or Edge over the DevTools protocol, Firefox over WebDriver BiDi. It
// opens ?selftest, which translates and runs every example in the worker, and waits for the result (data-selftest
// of the body).
//
//     python web/build.py
//     python -m http.server 8765 --bind 127.0.0.1 --directory web/out
//     node web/test_browser.mjs <chrome.exe, msedge.exe or firefox.exe> [http://127.0.0.1:8765/]
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';

const browser = process.argv[2];
const url = (process.argv[3] ?? 'http://127.0.0.1:8765/') + '?selftest';
const port = 9300 + Math.floor(Math.random() * 500);
const profile = fs.mkdtempSync(path.join(os.tmpdir(), 'cbelle-browser-'));
const firefox = /firefox/i.test(browser);
const child = firefox
    ? spawn(browser, ['--headless', `--remote-debugging-port=${port}`, '--profile', profile, '--no-remote'],
            { stdio: 'ignore' })
    : spawn(browser, ['--headless=new', '--disable-gpu', `--remote-debugging-port=${port}`,
                      `--user-data-dir=${profile}`, 'about:blank'], { stdio: 'ignore' });
const sleep = ms => new Promise(r => setTimeout(r, ms));
const EXPRESSION = "(document.body && document.body.getAttribute('data-selftest')) || ''";

// a connection: send(method, params) answers with the result of the command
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

// Firefox: WebDriver BiDi (a session, the first browsing context, script.evaluate)
async function mainFirefox() {
    let c = null;
    for (let i = 0; i < 75 && !c; i++) {
        await sleep(200);
        try {
            c = await connect(`ws://127.0.0.1:${port}/session`);
        } catch { /* not up yet */ }
    }
    const { ws, send } = c;
    const session = await send('session.new', { capabilities: {} });
    const tree = await send('browsingContext.getTree', {});
    const context = tree.contexts[0].context;
    const t = Date.now();
    await send('browsingContext.navigate', { context, url, wait: 'complete' });
    let result = '';
    while (Date.now() - t < 120000) {
        await sleep(250);
        const r = await send('script.evaluate', { expression: EXPRESSION, target: { context }, awaitPromise: false });
        result = r?.result?.value ?? '';
        if (result) break;
    }
    console.log(`Firefox/${session.capabilities.browserVersion}`);
    console.log(result || 'no result in 120 s');
    console.log(`${((Date.now() - t) / 1000).toFixed(1)} s`);
    await send('browser.close', {});
    ws.close();
    return result && !result.includes('WRONG');
}

async function main() {
    if (firefox) return mainFirefox();
    let pages = null;
    for (let i = 0; i < 50 && !pages; i++) {
        await sleep(200);
        try {
            pages = await (await fetch(`http://127.0.0.1:${port}/json/list`)).json();
        } catch { /* not up yet */ }
    }
    const page = pages.find(p => p.type === 'page');
    const { ws, send } = await connect(page.webSocketDebuggerUrl);
    const t = Date.now();
    await send('Page.navigate', { url });
    let result = '';
    while (Date.now() - t < 120000) {
        await sleep(250);
        const r = await send('Runtime.evaluate', { expression: EXPRESSION, returnByValue: true });
        result = r?.result?.value ?? '';
        if (result) break;
    }
    const version = await send('Runtime.evaluate', { expression: 'navigator.userAgent', returnByValue: true });
    console.log(version.result.value.match(/(Edg|Chrome)\/[\d.]+/g).join(' '));
    console.log(result || 'no result in 120 s');
    console.log(`${((Date.now() - t) / 1000).toFixed(1)} s`);
    ws.close();
    return result && !result.includes('WRONG');
}

main().then(ok => {
    child.kill();
    process.exitCode = ok ? 0 : 1;
}, e => {
    console.log(String(e));
    child.kill();
    process.exitCode = 1;
});
