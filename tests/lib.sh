# Spolecne funkce testovacich skriptu. Nacita se pres "source", nespousti se.
# Funguje na Linuxu (vc. serveru Merlin) i ve WSL. Potrebuje jen bash,
# gcc (nebo clang pres CC=clang), coreutils, diff a grep.

SRC_DIR=${SRC_DIR:-src}
CC=${CC:-gcc}

# Zdrojove soubory projektu BEZ souboru s funkci main (main.c, ruzne
# pomocne testovaci programy v src/ apod.). Testy si pridaji vlastni main.
project_sources() {
  grep -L -E '^[[:space:]]*int[[:space:]]+main[[:space:]]*\(' "$SRC_DIR"/*.c
}

# Vypise soubory, ktere maji Windows konce radku (CRLF) na VSECH radcich.
# (Nektere testy obsahuji znak \r schvalne uprostred nebo na jednom radku,
# ty se nepocitaji; sporne/12_crlf ma CRLF zamerne.)
crlf_files() {
  local f
  grep -rlI $'\r$' "$@" 2>/dev/null | grep -v 'sporne/12_crlf_line_endings' |
  while IFS= read -r f; do
    awk '{n++} /\r$/{c++} END{exit !(n>0 && c==n)}' "$f" && echo "$f"
  done
}

# Soubory s CRLF zpusobi, ze lexer hlasi chybu 1 a porovnani vystupu selze.
check_line_endings() {
  local bad
  bad=$(crlf_files "$@")
  if [[ -n "$bad" ]]; then
    echo "CHYBA: $(echo "$bad" | wc -l) testovacich souboru ma Windows konce radku (CRLF), napr.:" >&2
    echo "$bad" | head -5 | sed 's/^/  /' >&2
    echo "Oprava: bash tests/fix_line_endings.sh   (podrobnosti v hlavicce skriptu)" >&2
    exit 99
  fi
}

# Nastavi SAN_FLAGS na prepinace sanitizeru, pokud je prekladac na tomto
# stroji umi (na Merlinu nemusi byt knihovny libasan/libubsan). Jinak
# SAN_FLAGS zustane prazdne a testy pobezi bez nich.
detect_sanitizers() {
  SAN_FLAGS=""
  local t; t=$(mktemp -d)
  printf '#include <stdlib.h>\nint main(void){void *p = malloc(4); free(p); return 0;}\n' > "$t/a.c"
  if "$CC" -fsanitize=address,undefined "$t/a.c" -o "$t/a" >/dev/null 2>&1; then
    if ASAN_OPTIONS=detect_leaks=1 "$t/a" >/dev/null 2>&1; then
      SAN_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
      export ASAN_OPTIONS=detect_leaks=1
    elif ASAN_OPTIONS=detect_leaks=0 "$t/a" >/dev/null 2>&1; then
      # LeakSanitizer nejde v nekterych prostredich spustit
      SAN_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
      export ASAN_OPTIONS=detect_leaks=0
      echo "POZOR: unik pameti (LeakSanitizer) zde nejde kontrolovat, ostatni kontroly pameti bezi." >&2
    fi
  fi
  rm -rf "$t"
  export UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1
  if [[ -z "$SAN_FLAGS" ]]; then
    echo "POZOR: $CC tu nepodporuje -fsanitize, testy pobezi bez kontroly pameti." >&2
  fi
}

# Prelozi lexer s vlastnim main, ktery vypisuje tokeny (tests/tools/lex_dump.c).
# $1 = vystupni soubor, dalsi argumenty = prepinace prekladace.
build_lex_dump() {
  local out=$1; shift
  # jen soubory lexeru, aby testy lexeru nezavisely na rozpracovanem parseru
  "$CC" -std=c11 -g "$@" -I"$SRC_DIR" -o "$out" \
    "$SRC_DIR/scanner.c" "$SRC_DIR/dynamic_string.c" tests/tools/lex_dump.c
}
