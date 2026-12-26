// The part that talks to Nakama. Two doors: "locker" for players with their session, "raid" only for the servers of the raids with their key.
// Every deed is read, done and written back in one step. Two at the same time: the second one starts again with what the first one left.
// Every wish carries an id. Whoever asks twice with the same id gets the same answer and nothing happens a second time.
var LOCKER = 'locker', BOOK = 'book', TICKETS = 'tickets', NOBODY = '00000000-0000-0000-0000-000000000000';
var REMEMBERS = 24, TRIES = 12, LOST_AFTER = 45 * 60;      // answers kept in the book, attempts, and seconds until a raid nobody has reported counts as broken off
var FOR_PLAYERS = { leaves: 1, buys: 1, fetches: 1, hands: 1, sells: 1, plate: 1, pack: 1, raises: 1, makes: 1, trades: 1, fits: 1, carries: 1, opens: 1 };

function refuse(code, message) { throw { code: code, message: message }; }                       // 3 nonsense, 7 not allowed, 9 not now, 10 too many at once
// Only a test may bring its own dice, and only a test can pretend that time has gone by.
function testing(ctx) { return !!ctx.env && ctx.env.DUSTWAKE_TEST === '1'; }
function now(ctx, a) { return Math.floor(Date.now() / 1000) + (testing(ctx) && a.later ? a.later | 0 : 0); }
function dice(ctx, a) { return testing(ctx) && a.seed ? a.seed | 0 : 1 + Math.floor(Math.random() * 2147483645); }
function number(v, low, high) { if (typeof v !== 'number' || Math.floor(v) !== v || v < low || v > high) refuse(3, 'a number is wrong'); return v; }
function word(v, longest) { if (typeof v !== 'string' || !v.length || v.length > longest) refuse(3, 'a word is wrong'); return v; }
function parse(payload) { var a; try { a = JSON.parse(payload || '{}'); } catch (e) { refuse(3, 'that is not JSON'); } if (!a || typeof a !== 'object' || Array.isArray(a)) refuse(3, 'that is not a wish'); return a; }

// What Nakama hands out are windows onto its own memory: a list in there forgets whatever is pushed into it. So everything is copied into plain JavaScript first.
function read(nk, collection, key, user) { var o = nk.storageRead([{ collection: collection, key: key, userId: user }]); return o.length ? { value: JSON.parse(JSON.stringify(o[0].value)), version: o[0].version } : { value: null, version: '*' }; }
function keep(collection, key, user, value, version, owner) { return { collection: collection, key: key, userId: user, value: value, version: version, permissionRead: owner ? 1 : 0, permissionWrite: 0 }; }
// Again and again until nobody was faster. The writes of one step are one transaction: all of them or none.
function atomic(nk, step) {
    for (var n = 0; n < TRIES; n++) {
        var s = step(); if (!s.writes) return s.answer;
        try { nk.storageWrite(s.writes); return s.answer; } catch (e) { if (String(e && e.message || e).indexOf('version check') < 0) throw e; }
    }
    refuse(10, 'too many at once, ask again');
}
function book(ctx, nk, user, a) {
    var o = read(nk, LOCKER, BOOK, user), b = o.value, changed = false;
    if (!b) { b = Book.fresh(dice(ctx, a)); b.last = []; b.ticket = ''; b.since = 0; changed = true; }
    if (b.raid && now(ctx, a) - b.since > LOST_AFTER) { Book.deeds.vanished(b, { seed: dice(ctx, a) }); b.ticket = ''; changed = true; }      // the server of that raid never came back
    return { book: b, version: o.version, changed: changed };
}
// What the player's own game may see. The list of old answers is nobody's business.
function shown(b) { var c = {}, k; for (k in b) if (k !== 'last' && k !== 'since') c[k] = b[k]; return c; }

function rpcLocker(ctx, logger, nk, payload) {
    if (!ctx.userId) refuse(7, 'this door is for players');
    var a = parse(payload), deed = a.deed === undefined ? 'look' : word(a.deed, 16), id = deed === 'look' ? '' : word(a.id, 64);
    if (deed !== 'look' && !Object.prototype.hasOwnProperty.call(FOR_PLAYERS, deed)) refuse(7, 'nobody may ask for that');      // "constructor" is a word too
    if (a.i !== undefined) number(a.i, 0, 63); if (a.gun !== undefined) number(a.gun, 0, 63); if (a.piece !== undefined) number(a.piece, 0, 63); if (a.one !== undefined) number(a.one, 0, 63); if (a.two !== undefined) number(a.two, 0, 63);
    return JSON.stringify(atomic(nk, function () {
        var o = book(ctx, nk, ctx.userId, a), b = o.book, i, answer, writes, ticket;
        if (deed === 'look') return { answer: { word: 'done', book: shown(b) }, writes: o.changed ? [keep(LOCKER, BOOK, ctx.userId, b, o.version, true)] : null };
        for (i = 0; i < b.last.length; i++) if (b.last[i].id === id) return { answer: { word: b.last[i].word, again: true, book: shown(b) }, writes: o.changed ? [keep(LOCKER, BOOK, ctx.userId, b, o.version, true)] : null };
        // Whoever is still out there cannot go in a second time, and nothing at home moves the things that are in there.
        if (deed === 'leaves' && b.raid) answer = 'out';
        else answer = Book.deeds[deed](b, { i: a.i, gun: a.gun, piece: a.piece, which: a.which ? 1 : 0, one: a.one, two: a.two, key: !!a.key, seed: dice(ctx, a) });
        b.last.push({ id: id, word: answer }); while (b.last.length > REMEMBERS) b.last.shift();
        writes = [];
        if (deed === 'leaves' && answer === 'done') {
            ticket = nk.uuidv4(); b.ticket = ticket; b.since = now(ctx, a);
            writes.push(keep(TICKETS, ticket, NOBODY, { user: ctx.userId, number: b.raid, state: 'open', house: '', paid: null }, '*', false));
        }
        writes.unshift(keep(LOCKER, BOOK, ctx.userId, b, o.version, true));
        return { answer: { word: answer, book: shown(b) }, writes: writes };
    }));
}
// For the server of a raid: seat (who is this, and what do they really carry), shut (they never got in), pays (how it ended).
function rpcRaid(ctx, logger, nk, payload) {
    if (ctx.userId) refuse(7, 'this door is for the servers of the raids');
    var a = parse(payload), deed = word(a.deed, 16), key = word(a.ticket, 64), house = word(a.house, 64), h = null, i;
    if (deed === 'pays') {
        if (!Array.isArray(a.brought) || a.brought.length > 64) refuse(3, 'the bag is wrong'); for (i = 0; i < a.brought.length; i++) number(a.brought[i], 0, 255);
        h = { alive: !!a.alive, job: !!a.job, worth: number(a.worth, 0, 1000000), broken: number(a.broken, 0, 1000), signals: number(a.signals, 0, 9), people: number(a.people, 0, 511), sewn: number(a.sewn, -1, 255), deeds: number(a.deeds, 0, 31), contract: number(a.contract, 0, 63), brought: a.brought };
    } else if (deed !== 'seat' && deed !== 'shut') refuse(3, 'nobody knows that word');
    return JSON.stringify(atomic(nk, function () {
        var t = read(nk, TICKETS, key, NOBODY), v = t.value, o, b, out = {}, answer; if (!v) return { answer: { word: 'gone' }, writes: null };
        if (v.state === 'closed') return { answer: { word: deed === 'seat' ? 'gone' : 'done', again: true, paid: v.paid }, writes: null };
        if (v.house && v.house !== house) return { answer: { word: 'elsewhere' }, writes: null };      // the ticket has been taken by another raid
        o = book(ctx, nk, v.user, a); b = o.book;
        if (b.raid !== v.number || b.ticket !== key) { v.state = 'closed'; return { answer: { word: 'gone' }, writes: [keep(TICKETS, key, NOBODY, v, t.version, false), keep(LOCKER, BOOK, v.user, b, o.version, true)] }; }
        if (deed === 'seat') {
            v.state = 'seated'; v.house = house;
            return { answer: { word: 'done', user: v.user, number: v.number, guns: b.along, key: b.alongToo & 1, medicine: b.alongToo >> 1, armor: b.armor, pockets: b.pockets, timmy: b.timmy, rush: b.rush, oxide: b.oxide, chapter: b.chapter, runs: b.runs, story: b.story }, writes: [keep(TICKETS, key, NOBODY, v, t.version, false)] };
        }
        if (deed === 'shut') answer = Book.deeds.turnsback(b, { number: v.number });
        else { h.number = v.number; h.seed = dice(ctx, a); answer = Book.deeds.pays(b, h, out); }
        b.ticket = ''; v.state = 'closed'; v.house = house; v.paid = out;
        return { answer: { word: answer, paid: out }, writes: [keep(LOCKER, BOOK, v.user, b, o.version, true), keep(TICKETS, key, NOBODY, v, t.version, false)] };
    }));
}
// A player who has no book yet could otherwise write one, with a million in it.
function noWriting(ctx, logger, nk, data) { refuse(7, 'the book is written by the server'); return data; }

function InitModule(ctx, logger, nk, initializer) {
    initializer.registerRpc('locker', rpcLocker);
    initializer.registerRpc('raid', rpcRaid);
    initializer.registerBeforeWriteStorageObjects(noWriting);
    initializer.registerBeforeDeleteStorageObjects(noWriting);
    logger.info('Dustwake: the locker is open, ' + RULES.things.length + ' things, ' + RULES.guns.length + ' guns, ' + RULES.slips.length + ' slips' + (testing(ctx) ? ', TEST DICE' : ''));
}
!InitModule && InitModule.bind(null);
