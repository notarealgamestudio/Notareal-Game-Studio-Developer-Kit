#!/bin/sh
# usage: host/build.sh out_binary   (from the project root) - builds the whole game for the PC harness
set -e
OUT=$1
OBJ=$(mktemp -d)
GAME_SRC="src/main.c src/chrome.c src/probe.c src/rt_params.c src/assets.c $(ls src/rt/*.c | grep -v rt_actor.c) host/rt_actor_host.c $(ls src/shared/*.c src/scenes/*.c src/lw/*.c src/ldv/*.c 2>/dev/null || true)"
for f in $GAME_SRC; do
  gcc -c -g -O1 -std=gnu99 -Wall -Wno-unknown-pragmas -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable -Ihost -Isrc -DHOST -Dmain=game_main "$f" -o "$OBJ/$(echo $f | tr / _).o"
done
gcc -c -g -O1 -Ihost -Isrc host/hw.c -o "$OBJ/hw.o"
gcc -c -g -O1 -Ihost -Isrc -DHOST host/dbg.c -o "$OBJ/dbg.o"
gcc "$OBJ"/*.o -o "$OUT"
rm -rf "$OBJ"
