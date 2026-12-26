#!/bin/bash
# A database and a Nakama of our own, for tests, reachable only from this machine.
#   bash Backend/up.sh start | stop | nakama (start the server again after a crash) | wipe (stop and forget everything)
# NAKAMA=the program (github.com/heroiclabs/nakama/releases)   PG=folder with initdb and pg_ctl   DATA=where both keep their files
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"; PG="${PG:-$(ls -d /usr/lib/postgresql/*/bin 2>/dev/null | tail -1)}"; NAKAMA="${NAKAMA:-nakama}"
if [ "$(id -u)" = 0 ]; then DATA="${DATA:-/var/lib/postgresql/dustwake}"; as() { su postgres -s /bin/bash -c "$1"; }; else DATA="${DATA:-$HOME/.dustwake-locker}"; as() { bash -c "$1"; }; fi
PORT="${PGPORT_:-5499}"; URL="postgres@127.0.0.1:$PORT/nakama"; LOG="${LOG:-$DATA}"
# These are the keys everybody knows. Before strangers may use it: three of your own, and no DUSTWAKE_TEST.
export NAKAMA_TELEMETRY=0      # Nakama reports its use to its makers unless one says no
SERVER_KEY="${SERVER_KEY:-defaultkey}"; HTTP_KEY="${HTTP_KEY:-defaulthttpkey}"; SESSION_KEY="${SESSION_KEY:-defaultencryptionkey}"
db_up() {
    mkdir -p "$DATA"; [ "$(id -u)" = 0 ] && chown postgres:postgres "$DATA"
    [ -d "$DATA/data/base" ] || as "cd '$DATA' && '$PG/initdb' -D '$DATA/data' -A trust -U postgres -E UTF8 --locale=C > '$DATA/initdb.log' 2>&1"
    as "cd '$DATA' && '$PG/pg_ctl' -D '$DATA/data' -o '-p $PORT -c listen_addresses=127.0.0.1 -c unix_socket_directories=$DATA' -l '$DATA/pg.log' -w start > /dev/null"
    as "cd '$DATA' && '$PG/psql' -h 127.0.0.1 -p $PORT -U postgres -tAc \"select 1 from pg_database where datname='nakama'\" | grep -q 1 || '$PG/createdb' -h 127.0.0.1 -p $PORT -U postgres nakama"
}
server_up() {
    "$NAKAMA" migrate up --database.address "$URL" > "$LOG/migrate.log" 2>&1
    (setsid nohup "$NAKAMA" --name dustwake --database.address "$URL" --runtime.path "$HERE/modules" --runtime.js_entrypoint bank.js --runtime.env "DUSTWAKE_TEST=${DUSTWAKE_TEST:-0}" \
        --socket.address 127.0.0.1 --console.address 127.0.0.1 --socket.server_key "$SERVER_KEY" --runtime.http_key "$HTTP_KEY" --session.encryption_key "$SESSION_KEY" --session.refresh_encryption_key "$SESSION_KEY.r" --console.signing_key "$SESSION_KEY.c" \
        --session.token_expiry_sec 7200 --logger.level warn >> "$LOG/nakama.log" 2>&1 & echo $! > "$LOG/nakama.pid")
    for _ in $(seq 100); do curl -s --noproxy '*' -o /dev/null http://127.0.0.1:7350/healthcheck && { echo "nakama is up, $(cat "$LOG/nakama.pid")"; return; }; sleep .1; done
    echo "nakama did not come up"; tail -5 "$LOG/nakama.log" | cut -c1-400; exit 1
}
server_down() { [ -f "$LOG/nakama.pid" ] && kill "$(cat "$LOG/nakama.pid")" 2>/dev/null; rm -f "$LOG/nakama.pid"; true; }
db_down() { as "'$PG/pg_ctl' -D '$DATA/data' -m fast -w stop > /dev/null 2>&1"; true; }
case "${1:-start}" in
    start) db_up; server_up;;
    nakama) server_up;;
    db) db_up;;
    stop) server_down; sleep .5; db_down || true;;
    wipe) server_down; sleep .5; db_down || true; [ -f "$DATA/data/PG_VERSION" ] && rm -rf "$DATA/data"; true;;
esac
