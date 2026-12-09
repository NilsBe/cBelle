// The editor of C with colours, the same on every page (the playground, the page of the language, asmonite.com/flash/;
// its styles: editor.css), without a library: a textarea whose text is transparent (it keeps the cursor, the
// selection, undo and the keyboard of the browser) over a pre with the same text in colours. Both have the same font,
// padding and wrapping; the textarea grows with its text, so neither of them scrolls on its own. With data-height on
// the textarea (as 420px) the editor has that height and scrolls as a whole.

const KEYWORDS = new Set(['if', 'else', 'while', 'do', 'for', 'switch', 'case', 'default', 'break', 'continue',
    'return', 'sizeof', 'typedef', 'struct', 'enum', 'const', 'static', 'goto']);
const TYPES = new Set(['int', 'unsigned', 'char', 'void', 'long', 'short', 'signed']);

const escape = s => s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');

// one token of C at the start of the text: a comment, a line of the preprocessor (up to a comment behind it), a
// string, a character, a number, a name; the class of its colour (none: plain)
const TOKEN = new RegExp([
    String.raw`\/\/[^\n]*`, String.raw`\/\*[\s\S]*?(?:\*\/|(?![\s\S]))`, String.raw`^[ \t]*#(?:[^\n/]|\/(?![/*]))*`,
    String.raw`"(?:\\.|[^"\\\n])*"?`, String.raw`'(?:\\.|[^'\\\n])*'?`,
    String.raw`\b(?:0[xX][0-9a-fA-F]+|\d+)[uUlL]*\b`, String.raw`[A-Za-z_]\w*`].join('|'), 'gm');

export function highlight(text) {
    let html = '', last = 0;
    for (const m of text.matchAll(TOKEN)) {
        const t = m[0];
        html += escape(text.slice(last, m.index));
        last = m.index + t.length;
        let cls = '';
        if (t.startsWith('//') || t.startsWith('/*')) cls = 'c-comment';
        else if (t.trimStart().startsWith('#')) cls = 'c-pre';
        else if (t[0] === '"' || t[0] === "'") cls = 'c-string';
        else if (/^\d/.test(t)) cls = 'c-number';
        else if (KEYWORDS.has(t)) cls = 'c-keyword';
        else if (TYPES.has(t)) cls = 'c-type';
        else if (text[last] === '(' || /^\s+\(/.test(text.slice(last, last + 4))) cls = 'c-call';
        html += cls ? `<span class="${cls}">${escape(t)}</span>` : escape(t);
    }
    return html + escape(text.slice(last));
}

// the textarea ta in an editor: the colours behind it, Tab gives four spaces, Enter keeps the indentation. The page
// goes on using the textarea as before: a value set on it (ta.value = ...) shows in colours too.
export function makeEditor(ta) {
    const box = document.createElement('div'), inner = document.createElement('div');
    box.className = 'editor';
    if (ta.dataset.height) {
        box.classList.add('fixed');
        box.style.height = ta.dataset.height;
    }
    const pre = document.createElement('pre');
    pre.setAttribute('aria-hidden', 'true');
    ta.parentNode.insertBefore(box, ta);
    box.append(inner);
    inner.append(pre, ta);
    ta.spellcheck = false;
    const update = () => {
        // a newline at the end: the pre has the height of the last line too
        pre.innerHTML = highlight(ta.value) + '\n';
        ta.style.height = 'auto';
        ta.style.height = ta.scrollHeight + 'px';
    };
    // typing: the colours once per frame (a long text as cbelle.c takes some milliseconds)
    let pending = false;
    ta.addEventListener('input', () => {
        if (pending) return;
        pending = true;
        requestAnimationFrame(() => { pending = false; update(); });
    });
    const plain = Object.getOwnPropertyDescriptor(HTMLTextAreaElement.prototype, 'value');
    Object.defineProperty(ta, 'value', {
        get() { return plain.get.call(this); },
        set(v) { plain.set.call(this, v); update(); },
        configurable: true,
    });
    ta.addEventListener('keydown', e => {
        if (e.key === 'Tab' && !e.shiftKey && !e.ctrlKey && !e.altKey) {
            e.preventDefault();
            document.execCommand('insertText', false, '    ');
        } else if (e.key === 'Enter' && !e.shiftKey && !e.ctrlKey && !e.altKey && !e.metaKey) {
            const start = ta.value.lastIndexOf('\n', ta.selectionStart - 1) + 1;
            const indent = ta.value.slice(start).match(/^[ \t]*/)[0];
            const before = ta.value.slice(start, ta.selectionStart).trimEnd();
            e.preventDefault();
            document.execCommand('insertText', false, '\n' + indent + (before.endsWith('{') ? '    ' : ''));
        }
    });
    let width = 0;
    new ResizeObserver(() => {
        // only a new width wraps the lines anew (a new height is the editor growing, or its corner pulled)
        if (inner.clientWidth !== width) {
            width = inner.clientWidth;
            update();
        }
    }).observe(inner);
    update();
    return {
        get value() { return ta.value; },
        set value(v) { ta.value = v; },
    };
}
