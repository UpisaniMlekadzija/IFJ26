#!/usr/bin/env bash
# End-to-end testy: program v IFJ26 -> nas prekladac -> IFJcode26 -> ic26int -> vystup
#
# Kazdy test v tests/e2e/ tvori soubory se stejnym jmenem:
#   X.ifj26   testovany program (povinny)
#   X.out     ocekavany standardni vystup programu (porovnava se presne, pres diff)
#   X.in      standardni vstup pro program (nepovinny; jinak prazdny vstup)
#   X.code    ocekavany navratovy kod PREKLADACE (nepovinny; jinak 0).
#             Je-li nenulovy, nic se neinterpretuje - kontroluje se jen kod.
#   X.rc      ocekavany navratovy kod INTERPRETU (nepovinny; jinak 0),
#             napr. 40 pro behovou chybu, 57 pro deleni nulou
#
# Spusteni (z libovolneho adresare):  bash tests/run_e2e_tests.sh [filtr]
#   filtr  = zacatek jmena testu, napr. "05" nebo "e3"
# Promenne prostredi:
#   BIN=./ifj26     prekladac (vychozi ./ifj26 z make)
#   IC=...          interpret IFJcode26; jinak se hleda sam:
#                   ./ic26int-linux-x86_64, ./ic26int, ic26int v PATH
#   KEEP=1          u neuspesnych testu ponecha vygenerovany kod
#                   v tests/e2e/_vystup/ (pro ladeni)
cd "$(dirname "$0")/.." || exit 99
source tests/lib.sh
check_line_endings tests/e2e

BIN=${BIN:-./ifj26}
DIR=tests/e2e
FILTER=${1:-}
KEEPDIR=$DIR/_vystup

if [[ -z "${IC:-}" ]]; then
  for c in ./ic26int-linux-x86_64 ./ic26int "$(command -v ic26int 2>/dev/null)" \
           "$(command -v ic26int-linux-x86_64 2>/dev/null)"; do
    [[ -n "$c" && -f "$c" ]] && { IC=$c; break; }
  done
fi
if [[ ! -x "$BIN" ]]; then
  echo "Prekladac $BIN neexistuje. Nejdriv make (nebo nastav BIN=...)." >&2; exit 99
fi
if [[ -z "${IC:-}" || ! -f "$IC" ]]; then
  echo "Interpret ic26int nenalezen. Dejte ho do korene repa nebo nastavte IC=cesta." >&2; exit 99
fi
if [[ ! -x "$IC" ]]; then
  echo "Interpret $IC neni spustitelny. Spustte: chmod +x $IC" >&2; exit 99
fi

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
[[ -n "${KEEP:-}" ]] && mkdir -p "$KEEPDIR"
pass=0; fail=0

fail_test() {
  echo "FAIL $1"; shift
  for l in "$@"; do echo "      $l"; done
  fail=$((fail+1))
  if [[ -n "${KEEP:-}" && -f "$TMP/prog.code" ]]; then
    cp "$TMP/prog.code" "$KEEPDIR/$name.code.ifjcode"
    [[ -f "$TMP/prog.out" ]] && cp "$TMP/prog.out" "$KEEPDIR/$name.skutecny.out"
  fi
}

for f in "$DIR"/${FILTER}*.ifj26; do
  [[ -f "$f" ]] || continue
  base=${f%.ifj26}; name=$(basename "$base")
  want_code=0; [[ -f "$base.code" ]] && want_code=$(tr -d '[:space:]' < "$base.code")
  want_rc=0;   [[ -f "$base.rc"   ]] && want_rc=$(tr -d '[:space:]' < "$base.rc")
  input=/dev/null; [[ -f "$base.in" ]] && input="$base.in"
  rm -f "$TMP/prog.code" "$TMP/prog.out"

  # 1) preklad
  timeout 10 "$BIN" < "$f" > "$TMP/prog.code" 2> "$TMP/comp.err"
  code=$?
  if [[ $code -eq 124 ]]; then fail_test "$name" "prekladac se zasekl (> 10 s)"; continue; fi
  if [[ $code -ne $want_code ]]; then
    fail_test "$name" "prekladac vratil $code, ocekavano $want_code" \
      "$(head -c 300 "$TMP/comp.err" | head -3)"
    continue
  fi
  if [[ $want_code -ne 0 ]]; then
    echo "PASS $name (prekladac -> $code)"; pass=$((pass+1)); continue
  fi

  # 2) interpretace vygenerovaneho kodu
  timeout 10 "$IC" "$TMP/prog.code" < "$input" > "$TMP/prog.out" 2> "$TMP/int.err"
  rc=$?
  if [[ $rc -eq 124 ]]; then fail_test "$name" "interpretace se zasekla (> 10 s), nekonecny cyklus?"; continue; fi
  if [[ $rc -ne $want_rc ]]; then
    msg="interpret vratil $rc, ocekavano $want_rc"
    case $rc in
      51) msg="$msg (51 = vygenerovany kod je lexikalne/syntakticky spatne)";;
      52) msg="$msg (52 = semanticka chyba ve vygenerovanem kodu)";;
      53) msg="$msg (53 = spatne typy operandu)";;
      54) msg="$msg (54 = pristup k neexistujici promenne)";;
      55) msg="$msg (55 = ramec neexistuje)";;
      56) msg="$msg (56 = chybejici hodnota)";;
      57) msg="$msg (57 = spatna hodnota operandu, napr. deleni nulou)";;
      58) msg="$msg (58 = chybna prace s retezcem)";;
    esac
    fail_test "$name" "$msg" "$(head -3 "$TMP/int.err")"
    continue
  fi

  # 3) porovnani vystupu (presne, vcetne koncu radku)
  if ! cmp -s "$base.out" "$TMP/prog.out"; then
    fail_test "$name" "vystup se lisi (< ocekavany, > skutecny):" \
      "$(diff "$base.out" "$TMP/prog.out" | head -10)"
    continue
  fi
  echo "PASS $name"; pass=$((pass+1))
done

echo "Souhrn: PASS=$pass FAIL=$fail"
[[ $fail -eq 0 ]]
