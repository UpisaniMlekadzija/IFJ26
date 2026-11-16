#!/usr/bin/env bash
# Prevede Windows konce radku (CRLF) na Linuxove (LF) ve vsech testech,
# skriptech a zdrojacich. Pouzijte, kdyz testy hlasi CRLF nebo kdyz
# skripty padaji s chybou "/usr/bin/env: 'bash\r': No such file".
#
#   bash tests/fix_line_endings.sh
#
# Kdyby nesel spustit ani tento skript (ma sam CRLF), pouzijte nejdriv:
#   sed -i 's/\r$//' tests/*.sh
#
# Trvale reseni: soubor .gitattributes v koreni repa (je v zipu s testy),
# pak "git add --renormalize ." a commit.
cd "$(dirname "$0")/.." || exit 99
source tests/lib.sh
n=0
while IFS= read -r f; do
  sed -i 's/\r$//' "$f"
  echo "opraveno: $f"
  n=$((n+1))
done < <(crlf_files tests src Makefile)
chmod +x tests/*.sh tests/e2e/*.sh 2>/dev/null
echo "Hotovo, opraveno souboru: $n (skriptum nastaveno pravo spusteni)"
