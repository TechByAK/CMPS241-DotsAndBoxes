#!/bin/sh
# Usage: sh scripts/verify-alpine.sh [TCP-port]
set -eu
cd "$(dirname "$0")/.."
port=${1:-4242}
work=$(mktemp -d)
host_pid=
trap 'if [ -n "$host_pid" ]; then kill "$host_pid" 2>/dev/null || true; fi' EXIT

for tool in gdb valgrind timeout; do
    if ! command -v "$tool" >/dev/null; then
        echo "$tool is required. On Alpine install build-base, gdb and valgrind." >&2
        exit 1
    fi
done

make clean
make CFLAGS='-std=c17 -Wall -Wextra -Wpedantic -Werror -g -O0'
awk 'BEGIN {
    for (r = 1; r <= 5; r++) for (c = 1; c <= 5; c++) print "h", r, c
    for (r = 1; r <= 4; r++) for (c = 1; c <= 6; c++) print "v", r, c
}' > "$work/moves.txt"

timeout 60 gdb --batch -ex "run --bot < $work/moves.txt" \
    --args ./dots-and-boxes > "$work/gdb.log" 2>&1
grep 'Final score' "$work/gdb.log"
grep 'exited normally' "$work/gdb.log"

timeout 90 valgrind --leak-check=full --errors-for-leak-kinds=all \
    --error-exitcode=41 --log-file="$work/valgrind.log" \
    ./dots-and-boxes --bot < "$work/moves.txt" > "$work/bot.log"
grep 'Final score' "$work/bot.log"
grep 'ERROR SUMMARY: 0 errors' "$work/valgrind.log"

printf 'h 1 1\nq\n' > "$work/host.txt"
printf 'v 1 1\n' > "$work/join.txt"
timeout 12 ./dots-and-boxes --host "$port" < "$work/host.txt" > "$work/host.log" 2>&1 &
host_pid=$!
for delay in 1 2 3 4 5; do
    if grep -q 'Hosting on TCP port' "$work/host.log"; then break; fi
    sleep 1
done
timeout 8 ./dots-and-boxes --join 127.0.0.1 "$port" < "$work/join.txt" > "$work/join.log" 2>&1
wait "$host_pid"
host_pid=
grep 'Player B played v 1 1' "$work/host.log"
grep 'Player A played h 1 1' "$work/join.log"
echo "Debugging and TCP checks passed. Logs: $work"
