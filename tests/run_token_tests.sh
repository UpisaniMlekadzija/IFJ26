#!/usr/bin/env bash
# Testy tokenu: pro kazdy tests/lex/tokens/X.ifj26 porovna vypis tokenu
# (stderr, funkce print_token) s ocekavanym X.out. Navratovy kod musi byt 0.
#
# Spusteni:  bash tests/run_token_tests.sh        (vsechny)
#            bash tests/run_token_tests.sh 28     (jen testy zacinajici "28")
# Skript si sam prelozi lexer s testovacim main (tests/tools/lex_dump.c).
cd "$(dirname "$0")/.." || exit 99
source tests/lib.sh
check_line_endings tests/lex/tokens

FILTER=${1:-}
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
if [[ -z "${BIN:-}" ]]; then
  BIN=$TMP/lex_dump
  build_lex_dump "$BIN" || { echo "Preklad lexeru selhal." >&2; exit 99; }
fi

pass=0; fail=0
for f in tests/lex/tokens/${FILTER}*.ifj26; do
  [[ -f "$f" ]] || continue
  name=$(basename "$f" .ifj26)
  timeout 5 "$BIN" < "$f" > /dev/null 2> "$TMP/out"
  code=$?
  if [[ $code -eq 0 ]] && cmp -s "$TMP/out" "tests/lex/tokens/$name.out"; then
    echo "PASS $name"; pass=$((pass+1))
  else
    echo "FAIL $name (navratovy kod $code; < ocekavano, > skutecne)"
    diff "tests/lex/tokens/$name.out" "$TMP/out" | head -12 | sed 's/^/      /'
    fail=$((fail+1))
  fi
done
echo "Souhrn: PASS=$pass FAIL=$fail"
[[ $fail -eq 0 ]]
