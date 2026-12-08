#!/usr/bin/env bash
# Runs every node test in ds/tests (test_*.js) and prints a pass/fail summary.
# Usage: tools/run_all_tests.sh [outdir]   (default /tmp/nr_tests). Never edits or hides a failure.
ROOT="$(cd "$(dirname "$0")/.." && pwd)"; OUT="${1:-/tmp/nr_tests}"; mkdir -p "$OUT"; cd "$ROOT/ds/tests" || exit 2
pass=0; fail=0; failed=()
for f in test_*.js; do
  if timeout "${NR_TEST_TIMEOUT:-180}" node "$f" > "$OUT/$f.log" 2>&1; then pass=$((pass+1)); else fail=$((fail+1)); failed+=("$f"); fi
done
echo "node tests: $pass pass, $fail fail (logs in $OUT)"
for f in "${failed[@]}"; do echo "FAIL $f: $(grep -m1 -iE 'fail|error' "$OUT/$f.log" | cut -c1-160)"; done
[ "$fail" -eq 0 ]
