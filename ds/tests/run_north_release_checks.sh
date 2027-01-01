#!/usr/bin/env bash
# Run the North Memphis release checks from the repository root.
# Usage: bash ds/tests/run_north_release_checks.sh [rom]
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT" || exit 1
ROM="${1:-ds/artifacts/memphis_sigil/north_memphis.nds}"
PY="/tmp/venv/bin/python"
[ -x "$PY" ] || PY="python3"
export LD_LIBRARY_PATH="/tmp/venv/lib/python3.12/site-packages/desmume:/tmp/deblibs/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
status=0
run_check() {
    echo "== $* =="
    "$@"
    rc=$?
    [ "$rc" -eq 0 ] || status=1
    return 0
}
[ -f "$ROM" ] || { echo "FAIL ROM not found: $ROM"; exit 1; }
[ -f ds/engine/northmemphis/build/nr_northmemphis.elf ] || { echo "FAIL ELF not found: build ds/engine/northmemphis first"; exit 1; }
run_check node ds/tests/test_tasks.js
run_check node ds/tests/test_docs.js
run_check node ds/tests/test_knowledge.js
if [ -f ds/tests/test_kit.js ]; then run_check node ds/tests/test_kit.js; fi
if [ -f ds/tests/test_northmemphis_editor.js ]; then run_check node ds/tests/test_northmemphis_editor.js; fi
if [ -f tools/gen_taskboard.js ]; then run_check node tools/gen_taskboard.js --check; fi
run_check "$PY" ds/tests/north_release_probe.py --strict "$ROM"
echo "== release checks exit $status =="
exit "$status"
