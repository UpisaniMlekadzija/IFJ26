#!/usr/bin/env bash
# Overi ocekavane vystupy (.out) e2e testu referencni Scalou.
# Kontroluje jen testy, ktere se maji uspesne prelozit i provest
# (bez .code a .rc). Spousti se z korene repa:
#   tests/e2e/check_with_scala.sh [filtr]
# Potrebuje: scala 3 a ifj26.scala v koreni repa.
cd "$(dirname "$0")/../.."
[[ -f ifj26.scala ]] || { echo "Chybi ifj26.scala v koreni repa." >&2; exit 99; }
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
ok=0; diffc=0
for f in tests/e2e/${1:-}*.ifj26; do
  b=${f%.ifj26}; n=$(basename "$b")
  [[ -f $b.code || -f $b.rc ]] && continue
  cp "$f" "$TMP/prog.scala"
  in=/dev/null; [[ -f $b.in ]] && in=$b.in
  scala run -q ifj26.scala "$TMP/prog.scala" < "$in" > "$TMP/out" 2> "$TMP/err"
  if cmp -s "$TMP/out" "$b.out"; then echo "OK   $n"; ok=$((ok+1))
  else echo "LISI $n  (< nas .out, > Scala)"; diff "$b.out" "$TMP/out" | head -6 | sed 's/^/      /'
       head -3 "$TMP/err" | sed 's/^/      stderr: /'; diffc=$((diffc+1)); fi
done
echo "Souhrn: OK=$ok LISI=$diffc"
