#!/bin/bash
# One file for Nakama out of three.
set -e
cd "$(dirname "$0")"; mkdir -p modules
{ echo "// Put together by Backend/build.sh. Change rules.js, book.js or server.js, not this."; cat rules.js book.js server.js; } > modules/bank.js
echo "bank.js: $(wc -c < modules/bank.js) bytes"
