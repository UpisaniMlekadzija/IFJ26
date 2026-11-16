#!/usr/bin/env bash
# Testy lexikalni analyzy podle navratoveho kodu.
#   lex/err/    -> lexer musi vratit 1
#   lex/ok/     -> lexer musi vratit 0
#   lex/sporne/ -> jen vypise kod, nehodnoti (rozhodnete v tymu)
#
# Spusteni (z libovolneho adresare):  bash tests/run_lex_tests.sh
# Skript si sam prelozi lexer s testovacim main (tests/tools/lex_dump.c),
# takze nezavisi na tom, co dela src/main.c. Jiny program: BIN=./neco
cd "$(dirname "$0")/.." || exit 99
source tests/lib.sh
check_line_endings tests/lex

TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
if [[ -z "${BIN:-}" ]]; then
  BIN=$TMP/lex_dump
  build_lex_dump "$BIN" || { echo "Preklad lexeru selhal." >&2; exit 99; }
fi

pass=0; fail=0
run() { timeout 5 "$BIN" < "$1" > /dev/null 2>&1; echo $?; }

for f in tests/lex/err/*.ifj26; do
  code=$(run "$f")
  if [[ $code -eq 1 ]]; then echo "PASS err/$(basename "$f")"; pass=$((pass+1))
  else echo "FAIL err/$(basename "$f") -> $code (ocekavano 1)"; fail=$((fail+1)); fi
done
for f in tests/lex/ok/*.ifj26; do
  code=$(run "$f")
  if [[ $code -eq 0 ]]; then echo "PASS ok/$(basename "$f")"; pass=$((pass+1))
  else echo "FAIL ok/$(basename "$f") -> $code (ocekavano 0)"; fail=$((fail+1)); fi
done

echo "--- sporne (jen informativne) ---"
for f in tests/lex/sporne/*.ifj26; do
  echo "INFO sporne/$(basename "$f") -> $(run "$f")   $(head -n1 "$f")"
done
echo "Souhrn: PASS=$pass FAIL=$fail"
[[ $fail -eq 0 ]]
