#!/usr/bin/env bash
#
# mayhem/test.sh — runs upstream's doctest suite for spotify-qt-lib (lib/test, built by build.sh):
# known-answer CHECKs on JSON (de)serialisation, settings, format strings, URIs, dates, base64,
# strings/vector helpers. Counts come from doctest's own summary; a missing summary is a failure.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

T="$SRC/mayhem/build-tests/lib/test/spotify-qt-lib-test"
if [ ! -x "$T" ]; then
  echo "test runner missing: $T (mayhem/build.sh should have built it)" >&2
  emit_ctrf "doctest" 0 1
  exit 1
fi

work=$(mktemp -d)
# The settings test writes spotify-qt.json under the temp dir; keep it private to this run.
TMPDIR="$work" "$T" --no-colors=true > "$work/out.txt" 2>&1
rc=$?
cat "$work/out.txt"

# doctest summary: "[doctest] test cases: 17 | 17 passed | 0 failed | 0 skipped"
line=$(grep -E '^\[doctest\] test cases:' "$work/out.txt" | tail -n1)
rm -rf "$work"
if [ -z "$line" ]; then
  echo "no doctest summary (rc=$rc): the suite did not run" >&2
  emit_ctrf "doctest" 0 1
  exit 1
fi
passed=$(sed -E 's/.*\| *([0-9]+) passed.*/\1/' <<<"$line")
failed=$(sed -E 's/.*\| *([0-9]+) failed.*/\1/' <<<"$line")
skipped=$(sed -E 's/.*\| *([0-9]+) skipped.*/\1/' <<<"$line")
if [ "$rc" -ne 0 ] && [ "$failed" -eq 0 ]; then failed=1; fi
if [ "$passed" -eq 0 ]; then echo "doctest ran no passing test cases" >&2; failed=$(( failed + 1 )); fi
emit_ctrf "doctest" "$passed" "$failed" "$skipped"
