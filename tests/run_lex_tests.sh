#!/usr/bin/env bash
# Spusteni: tests/run_lex_tests.sh [--lenient]
#   err/    -> ocekava navratovy kod 1
#   ok/     -> ocekava 0 (s --lenient staci "cokoliv krome 1",
#              dokud nemate hotovy parser/semantiku/generator)
#   sporne/ -> jen vypise kod, nehodnoti (rozhodnete v tymu)
cd "$(dirname "$0")/.."

BIN=${BIN:-./ifj26}          # prepiste: BIN=./build/compiler tests/run_lex_tests.sh
DIR=./tests/lex
LENIENT=0
[[ "${1:-}" == "--lenient" ]] && LENIENT=1

if [[ ! -x "$BIN" ]]; then
  echo "Binarka $BIN neexistuje. Nejdriv make (nebo nastav BIN=...)." >&2
  exit 99
fi

pass=0; fail=0

run() { timeout 5 "$BIN" < "$1" > /dev/null 2>&1; echo $?; }

for f in "$DIR"/err/*.ifj26; do
  code=$(run "$f")
  if [[ $code -eq 1 ]]; then echo "PASS err/$(basename "$f")"; pass=$((pass+1))
  else echo "FAIL err/$(basename "$f") -> $code (ocekavano 1)"; fail=$((fail+1)); fi
done

for f in "$DIR"/ok/*.ifj26; do
  code=$(run "$f")
  if [[ $LENIENT -eq 1 ]]; then ok=$([[ $code -ne 1 ]] && echo y); want="!=1"
  else ok=$([[ $code -eq 0 ]] && echo y); want="0"; fi
  if [[ -n "$ok" ]]; then echo "PASS ok/$(basename "$f") -> $code"; pass=$((pass+1))
  else echo "FAIL ok/$(basename "$f") -> $code (ocekavano $want)"; fail=$((fail+1)); fi
done

echo "--- sporne (jen informativne) ---"
for f in "$DIR"/sporne/*.ifj26; do
  echo "INFO sporne/$(basename "$f") -> $(run "$f")   $(head -n1 "$f")"
done

echo "Souhrn: PASS=$pass FAIL=$fail"
[[ $fail -eq 0 ]]
