#!/bin/bash
# The whole proof, from nothing: builds the one file, starts a database and a Nakama of our own, plays, cheats, pulls the plug, and stops both again.
#   NAKAMA=/path/to/nakama bash Backend/test/all.sh
set -e
cd "$(dirname "$0")/.."; export DUSTWAKE_TEST=1
node --check book.js; node --check server.js; bash build.sh; bash up.sh start; trap 'bash up.sh stop' EXIT
node test/real.js; node test/crash.js 4
