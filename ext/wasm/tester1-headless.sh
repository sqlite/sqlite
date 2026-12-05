#!/bin/sh
#
# Runs tester1 headless in Chromium, one fresh profile per variant,
# all in parallel.
#
# Usage, from ext/wasm after "make sqlite3.c" from the top dir:
#
#   tester1-headless.sh [page...]
#
# Env vars: CHROME (default chromium), ALTHTTPD (default althttpd),
# TIMEOUT (seconds, default 120).  Exit status is 0 only if every
# variant reports "Final test status: true".
#
# Contributed by Raphael: https://sqlite.org/bugs/forumpost/970ffc07485c
#
set -u
[ $# -gt 0 ] || set -- tester1.html tester1-64bit.html tester1-esm.html \
   tester1-esm-64bit.html tester1-worker.html tester1-worker-64bit.html \
   'tester1-worker.html?esm' 'tester1-worker-64bit.html?esm'
work=$(mktemp -d) httpd= pids=
trap 'trap "" INT TERM; kill $httpd $pids 2>/dev/null; wait; rm -rf "$work"' EXIT
trap 'exit 130' INT TERM

: >"$work/httpd.log" # the poll below may run before althttpd opens it
"${ALTHTTPD:-althttpd}" --port 8321..8399 --enable-sab --max-age 1 >"$work/httpd.log" 2>&1 &
httpd=$!
until port=$(sed -n 's/^Listening for HTTP requests on TCP port //p' "$work/httpd.log") \
     && [ -n "$port" ]; do
   kill -0 $httpd 2>/dev/null || { cat "$work/httpd.log"; exit 2; }
   sleep 1
done

variant() { echo "$1" | sed 's/\.html//; s/?esm/-esm/'; }

# Chromium logs every console message of the page and its Workers to stderr,
# and tester1 ends with console.debug("Final test status:", pass).
run() {
   # pkill -o signals only the browser: killing its helpers too makes it write crash dumps.
   # The .profile suffix keeps "tester1" from matching the other profile paths.
   log=$work/$1.log profile=$work/$1.profile
   : >"$log"
   # A fresh profile otherwise waits ~25 s for the desktop keyring.
   "${CHROME:-chromium}" --headless --user-data-dir="$profile" --password-store=basic \
     --enable-logging=stderr "http://localhost:$port/$2" 2>&1 | cat >"$log" &
   # cat ends only once every Chromium process has exited and closed the pipe.
   reader=$! status=TIMEOUT s=0
   trap 'pkill -o -f -- "--user-data-dir=$profile"; wait $reader; exit 1' TERM
   while [ $s -lt "${TIMEOUT:-120}" ]; do
     grep -q 'Final test status: true"' "$log" && { status=PASS; break; }
     grep -q 'Final test status: false"' "$log" && { status=FAIL; break; }
     kill -0 $reader 2>/dev/null || { status=EXITED; break; }
     sleep 1; s=$((s + 1))
   done
   pkill -o -f -- "--user-data-dir=$profile"; wait $reader
   echo $status >"$work/$1.status"
}

start=$(date +%s)
for page in "$@"; do
   run "$(variant "$page")" "$page" & pids="$pids $!"
done
wait $pids
fail=0
for page in "$@"; do
   name=$(variant "$page") status=$(cat "$work/$name.status")
   echo "$status $name"
   [ "$status" = PASS ] && continue
   fail=1
   { grep CONSOLE "$work/$name.log" || cat "$work/$name.log"; } | tail -n 20 | sed 's/^/    /'
done
echo "$# variant(s) in $(($(date +%s) - start)) s"
exit $fail
