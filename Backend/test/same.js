// Plays what the bench has written down (Bench/tests/bank.cpp) through the server's rules and compares the whole book after every deed.
const fs = require('fs'), vm = require('vm'), path = require('path'), here = path.join(__dirname, '..');
const box = {}; vm.createContext(box);
for (const f of ['rules.js', 'book.js']) vm.runInContext(fs.readFileSync(path.join(here, f), 'utf8'), box, { filename: f });
const { Book } = box, say = o => JSON.stringify(o);
let book = null, deeds = 0, wrong = 0, line = 0; const kinds = {};
for (const text of fs.readFileSync(process.argv[2], 'utf8').split('\n')) {
    line++; if (!text) continue; const want = JSON.parse(text); let word = 'done', out = {};
    if (want.new !== undefined) { book = Book.fresh(want.new); book.scrip = want.scrip; book.coils = want.coils; book.chapter = want.chapter; book.freed = want.freed; }
    else { word = Book.deeds[want.deed](book, want, out); deeds++; const k = kinds[want.deed] = kinds[want.deed] || [0, 0]; k[0]++; if (word === 'done') k[1]++; }
    const faults = [];
    for (const k in want.book) if (say(want.book[k]) !== say(book[k])) faults.push(`${k}: game ${say(want.book[k])}, server ${say(book[k])}`);
    if (want.word !== undefined && (want.word === '*' ? word === 'done' : word !== want.word)) faults.push(`answer: game ${want.word}, server ${word}`);
    if (want.paid) for (const k in want.paid) if (say(want.paid[k]) !== say(out[k])) faults.push(`paid.${k}: game ${say(want.paid[k])}, server ${say(out[k])}`);
    if (faults.length) { wrong++; if (wrong < 4) console.log(`line ${line} ${want.deed || 'new'}: ${faults.slice(0, 5).join('; ').slice(0, 500)}`); book = JSON.parse(say(want.book)); }
}
console.log(`${deeds} deeds, ${wrong} different. ` + Object.keys(kinds).sort().map(k => `${k} ${kinds[k][1]}/${kinds[k][0]}`).join(', '));
process.exit(wrong || !deeds ? 1 : 0);
