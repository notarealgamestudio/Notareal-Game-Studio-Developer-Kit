#!/bin/sh
# Build a SNES game here: assets first (tools/make_all.py), then make with PVSnesLib.
#
#   snes/tools/build_rom.sh                            # Super Moonlight Holler v3.1
#   snes/tools/build_rom.sh ../goodwill_snes/working_source
#
# Needs PVSnesLib (see snes/README.md). Override PVSNESLIB_HOME or PYTHON if they live elsewhere.
set -e

here=$(cd "$(dirname "$0")" && pwd)
game=${1:-$here/../../games_source/super_moonlight_holler_snes/working_source_v1_to_v2}
case $game in /*) ;; *) game=$(cd "$game" && pwd) ;; esac

PVSNESLIB_HOME=${PVSNESLIB_HOME:-/tmp/snes/pvsneslib}
export PVSNESLIB_HOME
PYTHON=${PYTHON:-python3}

if [ ! -f "$PVSNESLIB_HOME/devkitsnes/snes_rules" ]; then
    echo "build_rom: no PVSnesLib at $PVSNESLIB_HOME — see snes/README.md" >&2
    exit 1
fi

cd "$game"

if [ -f tools/make_all.py ]; then
    echo "build_rom: assets and data in $game"
    "$PYTHON" tools/make_all.py
fi

echo "build_rom: make in $game"
make

rom=$(ls -t ./*.sfc 2>/dev/null | head -1)
if [ -z "$rom" ]; then
    echo "build_rom: make finished but no .sfc was written" >&2
    exit 1
fi
echo "build_rom: $game/$rom ($(wc -c < "$rom") bytes)"
