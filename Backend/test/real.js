// The online locker against a real Nakama with a real database. Every part prints what it counted; one wrong number and the whole thing fails.
//   node Backend/test/real.js [part ...]      parts: sums race pays cheats lost speed
const fs = require('fs'), vm = require('vm'), path = require('path'), crypto = require('crypto'), here = path.join(__dirname, '..');
const box = {}; vm.createContext(box); for (const f of ['rules.js', 'book.js']) vm.runInContext(fs.readFileSync(path.join(here, f), 'utf8'), box, { filename: f });
const { Book, RULES } = box, BASE = process.env.BANK || 'http://127.0.0.1:7350', HTTP_KEY = process.env.HTTP_KEY || 'defaulthttpkey', SERVER_KEY = process.env.SERVER_KEY || 'defaultkey';
const tidy = o => Array.isArray(o) ? o.map(tidy) : o && typeof o === 'object' ? Object.fromEntries(Object.keys(o).sort().map(k => [k, tidy(o[k])])) : o;      // the server's fields come in any order
const say = o => JSON.stringify(tidy(o)), id = () => crypto.randomUUID(), wait = ms => new Promise(r => setTimeout(r, ms));
let faults = 0; const fault = t => { if (faults++ < 12) console.log('  WRONG ' + t.slice(0, 400)); };
async function http(where, body, auth) {
    const r = await fetch(BASE + where, { method: 'POST', headers: { 'content-type': 'application/json', ...(auth ? { authorization: auth } : {}) }, body });
    const t = await r.text(); let j; try { j = JSON.parse(t); } catch { j = { text: t }; } return { status: r.status, body: j };
}
async function login(device) { const r = await http('/v2/account/authenticate/device?create=true', say({ id: device }), 'Basic ' + Buffer.from(SERVER_KEY + ':').toString('base64')); if (!r.body.token) throw new Error('no login: ' + say(r)); return 'Bearer ' + r.body.token; }
const open_ = r => r.status === 200 && r.body.payload ? JSON.parse(r.body.payload) : { refused: r.status, code: r.body.code, message: r.body.message };
const locker = async (who, what) => open_(await http('/v2/rpc/locker', say(say(what)), who)), house = async what => open_(await http('/v2/rpc/raid?http_key=' + HTTP_KEY, say(say(what))));
// Asks until there is an answer, always with the same id. That is what a game does on a bad line, or when the server falls over.
async function stubborn(ask, what) { for (let n = 0; ; n++) { try { const a = await ask(what); if (!a.refused || a.refused < 500 && a.code !== 14) return a; } catch (e) { } if (n > 400) throw new Error('no answer at all'); await wait(60); } }
function same(tag, model, book) { for (const k in model) if (say(model[k]) !== say(book[k])) { fault(`${tag}: ${k} should be ${say(model[k])}, is ${say(book[k])}`); return false; } return true; }

function Dice(seed) { const d = new Book.Dice(seed); return { range: (a, b) => d.range(a, b), chance: p => d.next() < p }; }
// One courier with a double in here who does the same with the same dice.
class Courier {
    constructor(name, seed) { this.name = name; this.d = Dice(seed); this.deeds = 0; this.done = 0; this.raids = 0; this.repeats = 0; this.ticket = ''; }
    seed() { return this.d.range(1, 2147483000); }
    async start() { this.who = await login(this.name); const seed = this.seed(), a = await stubborn(w => locker(this.who, w), { seed }); this.model = Book.fresh(seed); same(this.name + ' new', this.model, a.book); return this; }
    // The same wish several times at once, as an impatient hand or a bad line does it.
    async wish(ask, what) {
        const times = this.d.chance(.3) ? this.d.range(2, 4) : 1, all = await Promise.all(Array.from({ length: times }, () => stubborn(ask, what)));
        this.repeats += times - 1; for (const a of all) if (a.word !== all[0].word) fault(`${this.name}: the same wish got two answers, ${say(all.map(x => x.word || x))}`); return all[0];
    }
    async step() {
        const d = this.d, m = this.model, seed = this.seed(), k = d.range(0, 29), g = d.range(0, RULES.guns.length - 1); let what, word, a, out = {}; this.deeds++;
        if (m.raid && k < 20) {
            const alive = d.chance(.6), brought = []; if (alive) for (let i = d.range(0, 14); i > 0; i--) brought.push(d.chance(.06) ? RULES.gun0 + d.range(0, RULES.guns.length - 1) : d.range(0, RULES.things.length - 1));
            what = { deed: k < 2 ? 'shut' : 'pays', ticket: this.ticket, house: 'h1', seed, alive, job: d.chance(.4), contract: d.chance(.6) ? RULES.letter0 + Math.min(m.chapter, 11) : d.range(0, 5), worth: brought.reduce((s, i) => s + Book.worth(i), 0) + d.range(0, 60), broken: d.range(0, 9), signals: d.range(0, 3), people: d.chance(.5) ? 1 << d.range(0, 8) : 0, sewn: d.chance(.5) ? d.range(0, 61) : -1, deeds: (alive ? d.range(1, 6) : 0) | (d.chance(.2) ? 8 : 0) | (d.chance(.05) ? 16 : 0), brought };
            word = k < 2 ? Book.deeds.turnsback(m, { number: m.raid }) : Book.deeds.pays(m, { ...what, number: m.raid }, out);
            a = await this.wish(house, what); if (k >= 2 && say(a.paid) !== say(out)) fault(`${this.name}: paid ${say(a.paid)} instead of ${say(out)}`); this.ticket = ''; this.raids++;
        } else {
            const w = { id: id(), seed };
            if (k < 9) Object.assign(w, { deed: 'leaves', key: d.chance(.7) }); else if (k < 13) Object.assign(w, { deed: 'buys', i: d.range(0, 6) }); else if (k < 15) Object.assign(w, { deed: 'fetches', i: d.range(0, 2) }); else if (k < 18) Object.assign(w, { deed: 'hands', i: d.range(0, 2) });
            else if (k < 19) w.deed = 'sells'; else if (k < 20) w.deed = d.chance(.5) ? 'plate' : 'pack'; else if (k < 22) Object.assign(w, { deed: 'raises', gun: g }); else if (k < 24) Object.assign(w, { deed: 'makes', gun: g }); else if (k < 25) Object.assign(w, { deed: 'trades', gun: g }); else if (k < 28) Object.assign(w, { deed: 'fits', gun: g, piece: d.range(0, 11) }); else if (k < 29) Object.assign(w, { deed: 'carries', gun: g, which: d.range(0, 1) }); else w.deed = 'opens';
            word = w.deed === 'leaves' && m.raid ? 'out' : Book.deeds[w.deed](m, w, {}); a = await this.wish(x => locker(this.who, x), w);
            if (w.deed === 'leaves' && a.word === 'done') { this.ticket = a.book.ticket; const s = await this.wish(house, { deed: 'seat', ticket: this.ticket, house: 'h1' }); if (s.word !== 'done' || say(s.guns) !== say(m.along)) fault(`${this.name}: the server of the raid sees ${say(s)} instead of ${say(m.along)}`); }
        }
        if (a.word !== word) fault(`${this.name}: ${say(what || k)} answered ${say(a.word || a)} instead of ${word}`); if (word === 'done') this.done++;
    }
    async check(tag) { const a = await stubborn(w => locker(this.who, w), {}); return same(`${this.name} ${tag}`, this.model, a.book); }
}
const crowd = async (n, tag) => Promise.all(Array.from({ length: n }, (_, i) => new Courier(`${tag}-${id()}`, 1000 + i * 77 + tag.length).start()));
const total = (all, k) => all.reduce((s, c) => s + c[k], 0);

const parts = {
    async sums() {
        const all = await crowd(24, 'sums'); await Promise.all(all.map(async c => { for (let i = 0; i < 110; i++) { await c.step(); if (i % 11 === 10) await c.check('step ' + i); } }));
        console.log(`sums: ${all.length} couriers at once, ${total(all, 'deeds')} deeds, ${total(all, 'done')} done, ${total(all, 'raids')} raids over, ${total(all, 'repeats')} wishes sent again: every book as it should be: ${(await Promise.all(all.map(c => c.check('end')))).every(Boolean) ? 'yes' : 'NO'}`);
    },
    // Sixty hands reach for the same thing at the same moment.
    async race() {
        const c = (await crowd(1, 'race'))[0]; for (let i = 0; i < 40 && c.model.scrip < 900; i++) { const seed = c.seed(); await locker(c.who, { deed: 'leaves', id: id(), seed }); Book.deeds.leaves(c.model, { seed }); const t = (await locker(c.who, {})).book.ticket, s2 = c.seed(), h = { deed: 'pays', ticket: t, house: 'h', seed: s2, alive: true, job: true, contract: 0, worth: 0, broken: 0, signals: 1, people: 0, sewn: -1, deeds: 1, brought: [] }; await house(h); Book.deeds.pays(c.model, { ...h, number: c.model.raid }, {}); }
        const luck = c.model.luck, pick = [0, 1, 2, 3, 4, 5].filter(i => Book.good(luck, i).price <= c.model.scrip)[0], price = Book.good(luck, pick).price, before = c.model.scrip;
        const got = await Promise.all(Array.from({ length: 60 }, () => stubborn(w => locker(c.who, w), { deed: 'buys', i: pick, id: id() }))), words = {}; for (const g of got) words[g.word || 'busy ' + g.code] = (words[g.word || 'busy ' + g.code] || 0) + 1;
        Book.deeds.buys(c.model, { i: pick }); await c.check('after the race'); if (words.done !== 1) fault('the same thing was sold ' + words.done + ' times');
        console.log(`race: 60 hands at one thing for ${price}: ${say(words)}, purse ${before} to ${c.model.scrip}`);
    },
    async pays() {
        const c = (await crowd(1, 'pays'))[0], seed = c.seed(); const w = { deed: 'leaves', id: id(), seed }, five = await Promise.all(Array.from({ length: 5 }, () => locker(c.who, w))); Book.deeds.leaves(c.model, { seed });
        const t = five[0].book.ticket; if (five.some(x => x.word !== 'done' || x.book.ticket !== t)) fault('five clicks made more than one raid'); const second = await locker(c.who, { deed: 'leaves', id: id() }); if (second.word !== 'out') fault('went in twice: ' + say(second.word));
        const seats = await Promise.all(['north', 'south', 'east'].map(h => house({ deed: 'seat', ticket: t, house: h }))), sat = seats.filter(s => s.word === 'done').length; if (sat !== 1) fault('one ticket, ' + sat + ' seats'); const home = ['north', 'south', 'east'][seats.findIndex(s => s.word === 'done')];
        const s2 = c.seed(), h = { deed: 'pays', ticket: t, house: home, seed: s2, alive: true, job: true, contract: RULES.letter0, worth: 670, broken: 3, signals: 1, people: 4, sewn: -1, deeds: 2, brought: [3, 9, 27, 27, 41] };
        const all = await Promise.all(Array.from({ length: 60 }, (_, i) => stubborn(house, i % 3 ? h : { ...h, worth: 9000 + i, seed: s2 }))), first = all.filter(a => a.word === 'done' && !a.again).length, again = all.filter(a => a.again).length;
        const book = (await locker(c.who, {})).book; let right = false; for (const worth of [670, ...Array.from({ length: 20 }, (_, i) => 9000 + i * 3)]) { const m = JSON.parse(say(c.model)); Book.deeds.pays(m, { ...h, worth, number: m.raid }, {}); if (Object.keys(m).every(k => say(m[k]) === say(book[k]))) right = true; }
        if (first !== 1 || !right) fault(`paid ${first} times, book right: ${right}`); const late = await house(h); if (!late.again) fault('paid again later');
        console.log(`pays: five clicks one raid, three servers one seat, 60 reports of the same end: ${first} paid, ${again} told so, book right: ${right ? 'yes' : 'NO'}`);
    },
    async cheats() {
        const c = (await crowd(1, 'cheat'))[0], other = (await crowd(1, 'other'))[0], fresh = await login('cheat-new-' + id()); let tried = 0, through = 0; const before = say((await locker(c.who, {})).book), victim = say((await locker(other.who, {})).book);
        const no = async (tag, r) => { tried++; r = await r; const ok = r.refused ? r.refused < 500 : r.word && r.word !== 'done'; if (!ok) { through++; fault(`cheat "${tag}": ${say(r).slice(0, 200)}`); } };
        const rich = say({ objects: [{ collection: 'locker', key: 'book', value: say({ ...Book.fresh(5), scrip: 1e9, last: [], ticket: '', since: 0 }), permission_read: 2, permission_write: 1 }] });
        const put = async who => { const r = await fetch(BASE + '/v2/storage', { method: 'PUT', headers: { authorization: who, 'content-type': 'application/json' }, body: rich }); const t = await r.text(); return r.status === 200 ? { word: 'done', t } : { refused: r.status }; };
        await no('writes the book', put(c.who)); await no('writes a book before the first one', put(fresh)); const first = await locker(fresh, {}); if (first.book.scrip !== 0) { through++; fault('a new player starts with ' + first.book.scrip); }
        await no('deletes the book', (async () => { const r = await fetch(BASE + '/v2/storage/delete', { method: 'PUT', headers: { authorization: c.who, 'content-type': 'application/json' }, body: say({ object_ids: [{ collection: 'locker', key: 'book' }] }) }); return r.status === 200 ? { word: 'done' } : { refused: r.status }; })());
        await no('plays server', (async () => open_(await http('/v2/rpc/raid', say(say({ deed: 'pays', ticket: 'x', house: 'h' })), c.who)))()); await no('guesses the key', (async () => open_(await http('/v2/rpc/raid?http_key=password', say(say({ deed: 'seat', ticket: 'x', house: 'h' })))))()); await no('comes without a name', (async () => open_(await http('/v2/rpc/locker', say(say({ deed: 'sells', id: '1' })))))());
        for (const deed of ['pays', 'vanished', 'turnsback', 'returns', 'fresh', '__proto__', 'constructor', 'toString', '', 7, null, {}, []]) await no('asks for ' + say(deed), locker(c.who, { deed, id: id(), number: 1, alive: true, brought: [200], worth: 1e6 }));
        for (const i of [-1, 6, 63, 64, 1e9, 1.5, '0', null, NaN, [], {}]) await no('buys number ' + say(i), locker(c.who, { deed: 'buys', id: id(), i }));
        for (const gun of [-1, 3, 4, 14, 15, 63, '1', 2.5]) { await no('sells gun ' + say(gun), locker(c.who, { deed: 'trades', id: id(), gun })); await no('builds gun ' + say(gun), locker(c.who, { deed: 'makes', id: id(), gun })); }
        for (const piece of [-1, 0, 11, 12, 63]) await no('fits a piece it does not have', locker(c.who, { deed: 'fits', id: id(), gun: 11, piece })); await no('no id', locker(c.who, { deed: 'sells' })); await no('a very long id', locker(c.who, { deed: 'sells', id: 'x'.repeat(5000) })); await no('opens the jars', locker(c.who, { deed: 'opens', id: id() })); await no('a plate without money', locker(c.who, { deed: 'plate', id: id() }));
        await no('not JSON', (async () => open_(await http('/v2/rpc/locker', say('{{{'), c.who)))()); await no('a list', (async () => open_(await http('/v2/rpc/locker', say('[1,2]'), c.who)))()); await no('a megabyte', (async () => open_(await http('/v2/rpc/locker', say(say({ deed: 'sells', id: 'a', junk: 'x'.repeat(1 << 20) })), c.who)))());
        await no('a ticket nobody has', house({ deed: 'seat', ticket: id(), house: 'h' })); await no('a bag with nonsense', house({ deed: 'pays', ticket: id(), house: 'h', brought: ['gold'] }));
        await no('a raid with somebody else\'s gun', (async () => { const r = await locker(fresh, { deed: 'leaves', id: id(), one: 63, two: 40 }); return r.word === 'done' && say(r.book.along.map(x => x & 15)) === '[11,12]' ? { word: 'gone' } : r; })());
        const sells = (await locker(c.who, { deed: 'sells', id: id() })).book.scrip; if (sells !== 0) { through++; fault('an empty locker sold for ' + sells); }
        const a = JSON.parse(before), b = (await locker(c.who, {})).book; for (const k in a) if (k !== 'ticket' && say(a[k]) !== say(b[k])) { through++; fault(`cheating changed ${k}: ${say(a[k])} to ${say(b[k])}`); } if (say((await locker(other.who, {})).book) !== victim) { through++; fault('somebody else\'s book changed'); }
        console.log(`cheats: ${tried} tricks tried, ${through} got through, the book is the one from before`);
    },
    // Nobody ever says how the raid ended.
    async lost() {
        const c = (await crowd(1, 'lost'))[0], seed = c.seed(); await locker(c.who, { deed: 'leaves', id: id(), seed }); Book.deeds.leaves(c.model, { seed }); const t = (await locker(c.who, {})).book.ticket;
        const early = await locker(c.who, { later: 44 * 60 }); if (!early.book.raid) fault('given up after 44 minutes'); const s2 = c.seed(), late = await locker(c.who, { later: 46 * 60, seed: s2 }); Book.deeds.vanished(c.model, { seed: s2 }); same('lost', c.model, late.book);
        const after = await house({ deed: 'pays', ticket: t, house: 'h', alive: true, job: true, contract: 10, worth: 5000, broken: 0, signals: 0, people: 0, sewn: -1, deeds: 1, brought: [41] }); if (after.word !== 'gone') fault('a raid that was given up paid all the same'); await c.check('after the late report');
        console.log(`lost: open after 44 minutes, broken off after 46, ${c.model.kept.length} guns at the counter, a report that comes too late: ${after.word}`);
    },
    async speed() {
        const all = await crowd(16, 'speed'), from = Date.now(); let n = 0; const times = []; await Promise.all(all.map(async c => { while (Date.now() - from < 5000) { const t = Date.now(); await locker(c.who, { deed: 'carries', id: id(), gun: 11, which: n & 1 }); times.push(Date.now() - t); n++; } })); times.sort((a, b) => a - b);
        console.log(`speed: ${Math.round(n / 5)} deeds a second with ${all.length} players at once, middle ${times[times.length >> 1]} ms, 99 of 100 under ${times[Math.floor(times.length * .99)]} ms`);
    }
};
module.exports = { crowd, total, parts, wait, faults: () => faults };
if (require.main === module) (async () => { const list = process.argv.slice(2).length ? process.argv.slice(2) : Object.keys(parts); for (const p of list) await parts[p](); console.log(faults ? `${faults} WRONG` : 'ALL RIGHT'); process.exit(faults ? 1 : 0); })().catch(e => { console.log('BROKE OFF ' + e.stack); process.exit(1); });
