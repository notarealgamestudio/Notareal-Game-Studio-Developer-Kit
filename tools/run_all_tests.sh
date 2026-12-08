#!/usr/bin/env bash
# Runs every node test in ds/tests (test_*.js) and prints a pass/fail summary.
# Usage: tools/run_all_tests.sh [outdir]   (default /tmp/nr_tests). Never edits or hides a failure.
ROOT="$(cd "$(dirname "$0")/.." && pwd)"; OUT="${1:-/tmp/nr_tests}"; mkdir -p "$OUT"; cd "${NR_TEST_DIR:-$ROOT/ds/tests}" || exit 2
pass=0; fail=0; failed=()
for f in test_*.js; do
  if timeout "${NR_TEST_TIMEOUT:-180}" node "$f" > "$OUT/$f.log" 2>&1; then pass=$((pass+1)); else fail=$((fail+1)); failed+=("$f"); fi
done
# tools/known_failures.txt lists tests that already failed before the current work (one file name per line, with a reason after #).
# They are still printed on every run as KNOWN; only a failure NOT on the list makes the run fail. Remove a line when its test is fixed.
KNOWN="${NR_KNOWN_FILE:-$ROOT/tools/known_failures.txt}"; new=0
echo "node tests: $pass pass, $fail fail (logs in $OUT)"
for f in "${failed[@]}"; do
  if [ -f "$KNOWN" ] && grep -qE "^$f([[:space:]]|#|$)" "$KNOWN"; then tag="KNOWN"; else tag="FAIL"; new=$((new+1)); fi
  echo "$tag $f: $(grep -m1 -iE 'fail|error' "$OUT/$f.log" | cut -c1-160)"
done
[ "$new" -eq 0 ]
