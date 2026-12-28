// Pulls the plug. While couriers go in, come home, buy and sell, the server is killed without warning, then the database, again and again.
// Nobody waits for an answer longer than they have to: whoever got none asks again with the same id. At the end every book has to be the one it would have been without a single crash.
//   node Backend/test/crash.js [how many times each]
const { spawnSync } = require('child_process'), fs = require('fs'), path = require('path'), { crowd, total, wait, faults } = require('./real.js');
const up = path.join(__dirname, '..', 'up.sh'), root = typeof process.getuid === 'function' && process.getuid() === 0, data = process.env.DATA || (root ? '/var/lib/postgresql/dustwake' : path.join(process.env.HOME, '.dustwake-locker')), log = process.env.LOG || data;
const run = what => { const r = spawnSync('bash', [up, what], { encoding: 'utf8', env: process.env }); if (r.status) throw new Error('up.sh ' + what + ': ' + r.stdout + r.stderr); };
const pid = file => { try { return parseInt(fs.readFileSync(file, 'utf8')); } catch { return 0; } }, kill = p => { try { process.kill(p, 'SIGKILL'); return true; } catch { return false; } };
const gone = async p => { for (let i = 0; i < 100; i++) { try { process.kill(p, 0); } catch { return; } await wait(20); } };
(async () => {
    const times = parseInt(process.argv[2] || '4'), all = await crowd(12, 'crash'); let going = true, server = 0, base = 0;
    const work = all.map(async c => { while (going) await c.step(); });
    for (let n = 0; n < times * 2; n++) {
        await wait(700 + (n * 379) % 900);
        if (n % 2) {      // the database falls over, and takes the server with it: Nakama does not wait for a database that has gone
            const p = pid(path.join(data, 'data', 'postmaster.pid')); if (kill(p)) base++; await gone(p); await wait(150); const s = pid(path.join(log, 'nakama.pid')); kill(s); await gone(s); run('start');
        } else { const s = pid(path.join(log, 'nakama.pid')); if (kill(s)) server++; await gone(s); run('nakama'); }
    }
    await wait(700); going = false; await Promise.all(work);
    const right = (await Promise.all(all.map(c => c.check('after the crashes')))).filter(Boolean).length;
    console.log(`crash: server killed ${server} times, database ${base} times. ${all.length} couriers, ${total(all, 'deeds')} deeds, ${total(all, 'raids')} raids over, ${total(all, 'repeats')} wishes sent twice on purpose. Books as they should be: ${right} of ${all.length}`);
    console.log(faults() || right !== all.length || !server || !base ? `${faults()} WRONG` : 'ALL RIGHT'); process.exit(faults() || right !== all.length || !server || !base ? 1 : 0);
})().catch(e => { console.log('BROKE OFF ' + e.stack); process.exit(1); });
