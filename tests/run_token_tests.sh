#!/usr/bin/env bash
# Testy tokenu: pro kazdy tests/lex/tokens/X.ifj26 porovna vypis tokenu
# (stderr, z print_token) s ocekavanym X.out. Navratovy kod musi byt 0.
# Spusteni: tests/run_token_tests.sh            (vsechny)
#           tests/run_token_tests.sh 28         (jen testy zacinajici "28")
cd "$(dirname "$0")/.."

BIN=${BIN:-./ifj26}   # program, ktery jen vypisuje tokeny (ted je to ifj26)
DIR=./tests/lex/tokens
FILTER=${1:-}

if [[ ! -x "$BIN" ]]; then
  echo "Binarka $BIN neexistuje. Nejdriv make (nebo nastav BIN=...)." >&2
  exit 99
fi

pass=0; fail=0
tmp=$(mktemp)
for f in "$DIR"/${FILTER}*.ifj26; do
  name=$(basename "$f" .ifj26)
  timeout 5 "$BIN" < "$f" > /dev/null 2> "$tmp"
  code=$?
  if [[ $code -eq 0 ]] && cmp -s "$tmp" "$DIR/$name.out"; then
    echo "PASS $name"; pass=$((pass+1))
  else
    echo "FAIL $name (navratovy kod $code)"
    # < ocekavano,  > skutecne vypsal lexer
    diff "$DIR/$name.out" "$tmp" | sed 's/^/      /'
    fail=$((fail+1))
  fi
done
rm -f "$tmp"
echo "Souhrn: PASS=$pass FAIL=$fail"
[[ $fail -eq 0 ]]
