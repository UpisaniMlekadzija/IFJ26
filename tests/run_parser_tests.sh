#!/usr/bin/env bash
# Testy komunikace parseru s lexerem.
#
# Testovaci program tests/tools/parse_trace.c vypisuje na stderr kazdy token,
# ktery parser od lexeru PREVZAL. Kod parseru se kvuli tomu NEMENI. Konec
# radku uvnitr zavorek, ktery parser preskoci, je oznacen '~TOKEN_EOL'.
# Vypis se porovna s tim, co vyrobi samotny lexer (tests/tools/lex_dump.c).
#
#   platne programy (tests/parser/ok, tests/lex/ok):
#     - navratovy kod 0
#     - parser prevzal PRESNE ty tokeny, ktere lexer vyrobil, ve stejnem poradi
#       (nic neztratil, nic nezdvojil, nic nepreskocil)
#     - pokud existuje X.out, vypis se s nim shoduje vcetne '~' (kde se preskakuje)
#   chybne programy (tests/parser/err):
#     - navratovy kod podle X.code
#     - parser skoncil PRESNE na tokenu z X.stop (necetl dal, nez musel)
#     - vse, co do te doby prevzal, odpovida zacatku vystupu lexeru
#   vsude: parser nesmi volat lexer znovu po TOKEN_EOF
#   vse bezi pod AddressSanitizerem, pokud ho prekladac umi (na Merlinu
#   nemusi; pak testy pobezi bez kontroly pameti a vypise se upozorneni)
#
# Spusteni (z libovolneho adresare):  bash tests/run_parser_tests.sh [filtr]
cd "$(dirname "$0")/.." || exit 99
source tests/lib.sh
check_line_endings tests/parser tests/lex/ok

FILTER=${1:-}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
detect_sanitizers
SRCS=$(project_sources)
SRCS_NO_PARSER=$(echo "$SRCS" | grep -v '/parser\.c$')   # parser.c si vklada parse_trace.c
FLAGS="-std=c11 -g -O1 $SAN_FLAGS -I$SRC_DIR"

# shellcheck disable=SC2086
"$CC" $FLAGS -o "$TMP/parse" $SRCS_NO_PARSER tests/tools/parse_trace.c || { echo "preklad parseru selhal"; exit 99; }
build_lex_dump "$TMP/lex" -O1 || { echo "preklad lexeru selhal"; exit 99; }

pass=0; fail=0
strip() { sed 's/~TOKEN_EOL$/TOKEN_EOL/' "$1"; }

run() {  # $1 = soubor; vystup: $TMP/trace, $TMP/lexout, $TMP/san, navratovy kod v $rc
  timeout 10 "$TMP/parse" < "$1" > /dev/null 2> "$TMP/raw"; rc=$?
  # bez hlaseni sanitizeru obsahuje stderr jen ladici vypis tokenu
  grep "ERROR: \|runtime error" "$TMP/raw" > "$TMP/san" || true
  cp "$TMP/raw" "$TMP/trace"
  timeout 10 "$TMP/lex" < "$1" > /dev/null 2> "$TMP/lexout"
}
bad() { echo "FAIL $1"; shift; for l in "$@"; do echo "      $l"; done; fail=$((fail+1)); }

echo "== platne programy"
for f in tests/parser/ok/${FILTER}*.ifj26 tests/lex/ok/${FILTER}*.ifj26; do
  [[ -f "$f" ]] || continue
  name=${f#tests/}; run "$f"
  if [[ -s "$TMP/san" ]]; then bad "$name (sanitizer)" "$(head -3 "$TMP/san")"; grep -m6 "    #" "$TMP/raw" | sed 's/^/      /'; continue; fi
  if grep -q "^#!" "$TMP/trace"; then bad "$name" "$(grep -m1 "^#!" "$TMP/trace")"; continue; fi
  if [[ $rc -ne 0 ]]; then bad "$name (kod $rc, ocekavano 0)" "posledni prevzaty token: $(tail -n1 "$TMP/trace")"; continue; fi
  if ! cmp -s <(strip "$TMP/trace") "$TMP/lexout"; then
    bad "$name (poradi tokenu se lisi; < lexer vyrobil, > parser prevzal)"
    diff "$TMP/lexout" <(strip "$TMP/trace") | head -8 | sed 's/^/      /'; continue
  fi
  exp="${f%.ifj26}.out"
  if [[ -f "$exp" ]] && ! cmp -s "$TMP/trace" "$exp"; then
    bad "$name (preskakovani EOL v zavorkach; < ocekavano, > skutecne)"
    diff "$exp" "$TMP/trace" | head -8 | sed 's/^/      /'; continue
  fi
  echo "PASS $name"; pass=$((pass+1))
done

echo "== chybne programy"
for f in tests/parser/err/${FILTER}*.ifj26; do
  [[ -f "$f" ]] || continue
  base=${f%.ifj26}; name=${f#tests/}; run "$f"
  want_code=$(cat "$base.code"); want_stop=$(sed 's/ *$//' "$base.stop")
  got_stop=$(tail -n1 "$TMP/trace" | sed 's/ *$//')
  if [[ -s "$TMP/san" ]]; then bad "$name (sanitizer)" "$(head -3 "$TMP/san")"; grep -m6 "    #" "$TMP/raw" | sed 's/^/      /'; continue; fi
  msg=()
  grep -q "^#!" "$TMP/trace" && msg+=("$(grep -m1 "^#!" "$TMP/trace")")
  [[ $rc -ne $want_code ]] && msg+=("kod $rc, ocekavano $want_code")
  [[ "$got_stop" != "$want_stop" ]] && msg+=("skoncil na: $got_stop" "mel skoncit na: $want_stop")
  n=$(strip "$TMP/trace" | wc -c)
  if ! cmp -s <(strip "$TMP/trace") <(head -c "$n" "$TMP/lexout"); then
    msg+=("prevzate tokeny neodpovidaji poradi z lexeru")
  fi
  if [[ ${#msg[@]} -gt 0 ]]; then bad "$name" "${msg[@]}"; else echo "PASS $name"; pass=$((pass+1)); fi
done

echo "Souhrn: PASS=$pass FAIL=$fail"
[[ $fail -eq 0 ]]
