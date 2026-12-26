// The rules of the locker, for the server that keeps it. The same sums as URelayProfile in Source/Dustwake (Counter.cpp, Locker.cpp, Vault.h);
// "bank_same_rules" on the bench plays a few thousand random deeds through both and compares the whole book after every single one.
// Prices, slips, pieces and letters come from RULES (rules.js), which the bench writes out of the game's own tables.
// Plain old JavaScript on purpose: Nakama runs it in its own small engine. Nothing in here talks to anybody.
var Book = (function () {
    var R = RULES, THINGS = R.things.length, GUNS = R.guns.length, PIECES = R.pieces.length, KEY = R.key, FIRST = R.first, PLACES = R.open.length;
    var GUN0 = R.gun0, SLIPS = R.slips.length, OPEN = 3, WAITS = 3, QUIET = 8, FREE = 16, MAX = 2147483647;
    var THING = 0, WAY = 1, MACHINES = 2, SILENT = 3, JAR = 4, NINE = 6;

    // The dice of the engine (FRandomStream), number for number.
    function mul(a, b) { var h = (a >>> 16) & 65535, l = a & 65535, j = b & 65535; return ((l * j) + ((((h * j) + (l * ((b >>> 16) & 65535))) << 16) >>> 0)) | 0; }
    function float(x) { return Math.fround ? Math.fround(x) : x; }
    function Dice(seed) { this.s = seed | 0; }
    Dice.prototype.next = function () { this.s = (mul(this.s, 196314165) + 907633515) | 0; return (this.s >>> 9) / 8388608; };
    Dice.prototype.range = function (a, b) { var n = b - a + 1; return n > 0 ? a + Math.floor(float(this.next() * float(n))) : a; };

    function zeros(n) { var a = []; while (a.length < n) a.push(0); return a; }
    function clamp(v, a, b) { return v < a ? a : v > b ? b : v; }
    function worth(id) { return id >= 0 && id < THINGS ? R.things[id].worth : id >= GUN0 && id < GUN0 + GUNS ? R.guns[id - GUN0].worth : 0; }
    function lent(g) { return !!R.guns[g].lent; }
    function takes(g, k) { return k >= 0 && k < PIECES && !!(R.pieces[k].fits >> g & 1); }
    function open(level, place) { return place >= 0 && place < PLACES && level >= R.open[place]; }

    // A gun with everything on it, as one number: four bits which, two bits how much the bench knows, four bits for each of the five places.
    function code(b) { var c = (b.gun & 15) | (b.level & 3) << 4; for (var p = 0; p < PLACES; p++) c |= (b.part[p] & 15) << (6 + 4 * p); return c; }
    function build(c) {
        var b = { gun: c & 15, level: 0, part: zeros(PLACES) };
        if (c < 0 || b.gun >= GUNS) { b.gun = R.animal; return b; }
        b.level = b.gun === R.lamp ? 0 : c >> 4 & 3;
        for (var p = 0; p < PLACES; p++) { var k = c >> (6 + 4 * p) & 15; if (k && k <= PIECES && R.pieces[k - 1].place === p && takes(b.gun, k - 1) && open(b.level, p)) b.part[p] = k; }
        return b;
    }
    function fee(c) { var b = build(c), sum = lent(b.gun) ? 0 : R.guns[b.gun].price; for (var p = 0; p < PLACES; p++) if (b.part[p]) sum += worth(FIRST + b.part[p] - 1); return Math.max(5, Math.floor(float(float(sum * float(0.1)) + 0.5)) * 5); }

    // ---- what lies behind the window
    function good(luck, i) {
        var d = new Dice(luck), a = d.range(0, 2), b = d.range(0, 2), locks = d.next() < float(0.6), piece = [], k, j, again, whole;
        for (k = 0; k < 3; k++) { again = true; while (again) { piece[k] = d.range(0, PIECES - 1); again = false; for (j = 0; j < k; j++) if (piece[j] === piece[k]) again = true; } }
        do whole = d.range(0, GUNS - 1); while (lent(whole));
        function bit(n) { return { ware: 'part', id: FIRST + n, price: worth(FIRST + n) * 2 }; }
        switch (i) {
            case 0: return { ware: 'medicine', id: R.counterFirst[a], price: R.medicine[R.counterFirst[a]] };
            case 1: return { ware: 'medicine', id: R.counterSecond[b], price: R.medicine[R.counterSecond[b]] };
            case 2: return locks ? { ware: 'key', id: KEY, price: 240 } : bit(piece[2]);
            case 3: case 4: return bit(piece[i - 3]);
            default: return { ware: 'gun', id: whole, price: Math.floor(float(float(R.guns[whole].price * float(0.15)) + 0.5)) * 5 };
        }
    }
    function did(s, deeds, broken, people) {
        var out = deeds & 7; if (!out) return false;
        switch (s.ask) {
            case WAY: return s.id === 5 ? out >= 5 : out === s.id;
            case MACHINES: return broken >= s.many;
            case SILENT: return (deeds & QUIET) !== 0;
            case JAR: return people !== 0;
            default: return false;
        }
    }

    // ---- the book
    // shelf and heard are lists of numbers here and bits in the game: JavaScript counts exactly only up to 53 bits.
    function fresh(seed) {
        var b = {
            scrip: 0, bank: 0, coils: 0, freed: 0, runs: 0, exits: 0, story: 0, armor: 0, pockets: 0, timmy: 0, rush: 0, oxide: 0, chapter: 0, nines: 0, served: 0,
            store: zeros(THINGS), shelf: [], rack: [], smithed: [], one: 11, two: 12,
            numbers: 0, raid: 0, along: [], alongToo: 0, luck: 0, sold: 0, extra: 0, asked: [], lastSlip: -1, kept: [], keptFor: []
        };
        for (var i = 0; i < GUNS; i++) { b.rack.push(lent(i) ? 0 : 1); b.smithed.push(i); }
        nextDay(b, seed); settle(b); return b;
    }
    function has(b, g) { return g >= 0 && g < GUNS && (lent(g) || b.rack[g] > 0); }
    function level(b, g) { return clamp(g === 3 ? b.timmy : g === 5 ? b.rush : g === 6 ? b.oxide : b.smithed[g] >> 4 & 3, 0, 3); }
    function built(b, g) { return code(build((b.smithed[g] & ~63) | g | level(b, g) << 4)); }
    function loses(b, g) { if (!lent(g)) b.rack[g] = Math.max(0, b.rack[g] - 1); b.smithed[g] &= 63; }
    function settle(b) { if (!has(b, b.one)) b.one = b.two !== 3 ? 3 : 4; if (!has(b, b.two) || b.two === b.one) b.two = b.one !== 3 ? 3 : 4; }
    function nextDay(b, seed) {
        var d = new Dice(seed), i, k, n, s, same, a, j; b.luck = d.range(1, MAX - 1); b.sold = 0;
        if (b.asked.length !== OPEN) b.asked = [-1, -1, -1];
        for (i = 0; i < OPEN; i++) if (b.asked[i] < 0 || b.asked[i] >= SLIPS) for (k = 0; k < 200; k++) {
            n = d.range(0, SLIPS - 1); s = R.slips[n]; if ((s.ask === THING) === (i === 0) || n === b.lastSlip || b.asked.indexOf(n) >= 0) continue;
            same = false; for (j = 0; j < OPEN; j++) { a = b.asked[j]; if (a >= 0 && s.ask === THING && R.slips[a].ask === THING && R.slips[a].id === s.id) same = true; }
            if (!same) { b.asked[i] = n; break; }
        }
        while (b.keptFor.length < b.kept.length) b.keptFor.push(0); b.keptFor.length = b.kept.length;
        for (i = b.kept.length - 1; i >= 0; i--) {
            if (b.keptFor[i] ? b.keptFor[i] < WAITS : d.next() < float(0.6)) b.keptFor[i]++; else { b.kept.splice(i, 1); b.keptFor.splice(i, 1); }
        }
    }
    function away(b, c, since) {
        var g = build(c).gun; if (lent(g) && !(c >> 6)) return;
        b.kept.push(c); b.keptFor.push(since); while (b.kept.length > 3) { b.kept.shift(); b.keptFor.shift(); }
    }
    function back(b, c) {
        var w = build(c), mine, p; if (!lent(w.gun)) b.rack[w.gun]++; mine = build(built(b, w.gun));
        for (p = 0; p < PLACES; p++) if (w.part[p]) { if (!mine.part[p]) mine.part[p] = w.part[p]; else { b.store[FIRST + w.part[p] - 1]++; b.bank += worth(FIRST + w.part[p] - 1); } }
        b.smithed[w.gun] = code(mine);
    }
    function fills(b, i) {
        var s = R.slips[b.asked[i]]; b.scrip += s.pays; if (s.gift > 0) { b.store[s.gift - 1]++; b.bank += worth(s.gift - 1); }
        b.lastSlip = b.asked[i]; b.asked[i] = -1; b.served++;
    }
    function returns(b, number, alive, seed) {
        if (!number || number !== b.raid) return false;
        b.raid = 0; b.alongToo = 0; nextDay(b, seed);
        for (var i = 0; i < b.along.length; i++) if (alive) back(b, b.along[i]); else away(b, b.along[i], 0);
        b.along = []; settle(b); return true;
    }

    // ---- what somebody can do. Every deed answers with one word: done, or why not.
    var deeds = {
        // Out of the house: both guns, the key, the medicine. From here on they are in the raid and nowhere else.
        leaves: function (b, a) {
            var i, g, key; if (b.raid) returns(b, b.raid, false, a.seed); if (a.one !== undefined && has(b, a.one)) b.one = a.one; if (a.two !== undefined && has(b, a.two)) b.two = a.two; settle(b);
            b.along = []; for (i = 0; i < 2; i++) { g = i ? b.two : b.one; b.along.push(built(b, g)); loses(b, g); }
            key = !!a.key && b.store[KEY] > 0; if (key) { b.store[KEY]--; b.bank = Math.max(0, b.bank - worth(KEY)); }
            b.alongToo = (key ? 1 : 0) | (b.extra & 63) << 1; b.extra = 0; b.numbers = Math.max(b.numbers, 0) + 1; b.raid = b.numbers; return 'done';
        },
        // The doors were shut: everything is back where it was.
        turnsback: function (b, a) {
            var i; if (!a.number || a.number !== b.raid) return 'gone';
            for (i = 0; i < b.along.length; i++) back(b, b.along[i]);
            if (b.alongToo & 1) { b.store[KEY]++; b.bank += worth(KEY); }
            b.extra = b.alongToo >> 1 & 63; b.raid = 0; b.alongToo = 0; b.along = []; settle(b); return 'done';
        },
        // Nobody ever said how the raid ended. The guns were found on the tracks and lie at the counter.
        vanished: function (b, a) {
            var i; if (!b.raid) return 'gone';
            b.runs++; b.raid = 0; b.alongToo = 0; nextDay(b, a.seed); for (i = 0; i < b.along.length; i++) away(b, b.along[i], 1);
            b.along = []; settle(b); return 'done';
        },
        // The end of a raid. Only the server of the raid may say this.
        pays: function (b, a, out) {
            var took = b.along.slice(), spared = (a.deeds & FREE) !== 0, saved = a.people & 511, i, id, n, j, racked, g, l;
            out.filled = []; out.gone = []; out.fresh = []; out.sewn = -1; out.letter = 0; out.job = !!a.job;
            if (a.number !== b.raid || (!a.number && a.contract !== 6)) return 'gone';
            if (a.number) {
                if (a.alive) for (i = 0; i < b.asked.length; i++) if (b.asked[i] >= 0 && did(R.slips[b.asked[i]], a.deeds, a.broken, a.people)) { out.filled.push(b.asked[i]); fills(b, i); }
                returns(b, a.number, a.alive || spared, a.seed);
            }
            b.runs++;
            function shelve(t) { if (b.shelf.indexOf(t) >= 0) return false; b.shelf.push(t); b.shelf.sort(function (x, y) { return x - y; }); return true; }
            if (!a.alive && a.sewn >= 0 && a.sewn < THINGS) { out.sewn = a.sewn; b.store[a.sewn]++; b.bank += worth(a.sewn); shelve(a.sewn); }
            if (a.alive) {
                n = 0; for (j = 0; j < 9; j++) n += (saved & ~b.freed) >> j & 1;
                racked = 0; for (i = 0; i < a.brought.length; i++) { id = a.brought[i]; if (id >= GUN0 && id < GUN0 + GUNS) { racked += worth(id); b.rack[id - GUN0]++; } }
                b.coils += a.signals + n; b.scrip += n * 60; b.freed |= saved; if (n && b.freed === 511) b.scrip += 350; b.bank += Math.max(0, a.worth - racked); b.exits++;
                for (i = 0; i < a.brought.length; i++) { id = a.brought[i]; if (id < THINGS) { b.store[id]++; if (shelve(id)) { out.fresh.push(id); b.scrip += 10 + 15 * R.things[id].rank; } } }
            } else if (a.number && !spared) for (i = 0; i < took.length; i++) { g = build(took[i]).gun; if (!lent(g) || took[i] >> 6) out.gone.push(g); }
            out.fresh.sort(function (x, y) { return x - y; }); settle(b);
            if (a.contract >= R.letter0 && a.contract < R.letter0 + R.letters.length) {
                l = R.letters[a.contract - R.letter0]; if (l.goal === NINE) out.job = b.freed === 511;
                if (out.job && a.contract === R.letter0 + b.chapter) { b.scrip += l.pays; b.chapter++; out.letter = a.contract; }
            } else if (out.job && a.contract === 6) b.scrip += 175;
            else if (out.job) { b.scrip += 120 + b.story * 55; b.story = Math.min(5, b.story + 1); }
            return 'done';
        },
        // The counter.
        buys: function (b, a) {
            var i = a.i, g, slot; if (!(i >= 0 && i < 6) || b.sold >> i & 1) return 'gone';
            g = good(b.luck, i); if (b.scrip < g.price) return 'poor';
            if (g.ware === 'medicine') { slot = !(b.extra & 7) ? 0 : !(b.extra >> 3 & 7) ? 3 : -1; if (slot < 0) return 'full'; b.extra |= (g.id + 1) << slot; }
            else if (g.ware === 'gun') { if (b.rack[g.id] >= 9) return 'full'; b.rack[g.id]++; }
            else { b.store[g.id]++; b.bank += worth(g.id); }
            b.scrip -= g.price; b.sold |= 1 << i; return 'done';
        },
        fetches: function (b, a) {
            var i = a.i, c, cost, g; if (!(i >= 0 && i < b.kept.length) || !b.keptFor[i]) return 'gone';
            c = b.kept[i]; cost = fee(c); g = c & 15; if (b.scrip < cost) return 'poor'; if (!lent(g) && b.rack[g] >= 9) return 'full';
            b.scrip -= cost; b.kept.splice(i, 1); b.keptFor.splice(i, 1); back(b, c); return 'done';
        },
        hands: function (b, a) {
            var i = a.i, s; if (!(i >= 0 && i < b.asked.length) || b.asked[i] < 0) return 'gone';
            s = R.slips[b.asked[i]]; if (s.ask !== THING || b.store[s.id] < s.many) return 'missing';
            b.store[s.id] -= s.many; b.bank = Math.max(0, b.bank - s.many * worth(s.id)); fills(b, i); return 'done';
        },
        // The locker: sell what nobody needs, a better plate, a bigger pack.
        sells: function (b) {
            var kept = 0, i, j, w, s; for (i = 0; i < THINGS; i++) {
                if (!((i >= FIRST && i < FIRST + PIECES) || i === KEY)) { w = 0; for (j = 0; j < b.asked.length; j++) if (b.asked[j] >= 0) { s = R.slips[b.asked[j]]; if (s.ask === THING && s.id === i) w += s.many; } b.store[i] = Math.min(b.store[i], w); }
                kept += worth(i) * b.store[i];
            }
            kept = Math.min(kept, b.bank); b.scrip += b.bank - kept; b.bank = kept; return 'done';
        },
        plate: function (b) { if (b.armor >= 3) return 'full'; if (b.scrip < 155) return 'poor'; b.scrip -= 155; b.armor++; return 'done'; },
        pack: function (b) { if (b.pockets >= 3) return 'full'; if (b.scrip < 100) return 'poor'; b.scrip -= 100; b.pockets++; return 'done'; },
        // The bench.
        raises: function (b, a) {
            var g = a.gun, l, cost, coil; if (!(g >= 0 && g < GUNS)) return 'gone'; l = level(b, g); if (l >= 3) return 'full';
            coil = g === 5 || g === 6; cost = coil ? l + 1 : g === 3 ? 75 * (l + 1) : R.guns[g].lessons[l]; if (!cost) return 'full';
            if ((coil ? b.coils : b.scrip) < cost) return 'poor'; if (coil) b.coils -= cost; else b.scrip -= cost;
            var w = build(built(b, g)); w.level = Math.min(3, w.level + 1); b.smithed[g] = code(w); if (g === 3) b.timmy = w.level; if (g === 5) b.rush = w.level; if (g === 6) b.oxide = w.level; return 'done';
        },
        makes: function (b, a) { var g = a.gun; if (!(g >= 0 && g < GUNS) || lent(g)) return 'gone'; if (b.rack[g] >= 9) return 'full'; if (b.scrip < R.guns[g].price) return 'poor'; b.scrip -= R.guns[g].price; b.rack[g]++; return 'done'; },
        trades: function (b, a) {
            var g = a.gun, w, p; if (!(g >= 0 && g < GUNS) || lent(g) || b.rack[g] <= 0) return 'gone';
            if (b.rack[g] === 1) { w = build(built(b, g)); for (p = 0; p < PLACES; p++) if (w.part[p]) deeds.fits(b, { gun: g, piece: w.part[p] - 1 }); }
            b.rack[g]--; b.scrip += Math.floor(R.guns[g].price / 2); settle(b); return 'done';
        },
        fits: function (b, a) {
            var g = a.gun, k = a.piece, w, was, place, id; if (!(g >= 0 && g < GUNS) || !has(b, g) || !takes(g, k)) return 'gone';
            place = R.pieces[k].place; if (!open(level(b, g), place)) return 'gone'; w = build(built(b, g)); was = w.part[place] - 1; id = FIRST + k; if (was !== k && b.store[id] <= 0) return 'missing';
            if (was >= 0) { b.store[FIRST + was]++; b.bank += worth(FIRST + was); } w.part[place] = 0;
            if (was !== k) { w.part[place] = k + 1; b.store[id]--; b.bank = Math.max(0, b.bank - worth(id)); }
            b.smithed[g] = code(w); return 'done';
        },
        carries: function (b, a) {
            var g = a.gun, t; if (!has(b, g)) return 'gone';
            if (a.which) { if (b.one === g) b.one = b.two; b.two = g; } else { if (b.two === g) b.two = b.one; b.one = g; } settle(b); return 'done';
        },
        // The answer to the last letter: the nine go free, for good.
        opens: function (b) { if (b.chapter < R.letters.length || b.freed !== 511) return 'gone'; b.freed = 0; b.nines++; b.scrip += 1500; b.coils += 3; return 'done'; }
    };
    return { fresh: fresh, deeds: deeds, good: good, fee: fee, worth: worth, build: build, code: code, has: has, built: built, Dice: Dice };
})();
