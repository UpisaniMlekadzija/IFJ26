#!/usr/bin/env bash
# Testy lexeru jako programu: pamet, pady, zaseknuti.
#  1) AddressSanitizer + UndefinedBehaviorSanitizer na vsech testech v tests/lex
#     (unik pameti, cteni/zapis mimo pole, use-after-free, double free, UB)
#  2) zatezove vstupy (obrovsky identifikator, retezec, 100 000 vnorenych komentaru...)
#  3) nahodne vstupy (fuzz) vcetne binarnich bajtu - nesmi spadnout
#  4) selhani malloc/realloc - program musi vratit 99, ne spadnout
# Spusteni (z libovolneho adresare):  bash tests/run_mem_test.sh
# Na Merlinu nemusi byt sanitizery k dispozici; pak se kontroluji jen pady,
# zaseknuti a selhani malloc (vypise se upozorneni).
cd "$(dirname "$0")/.." || exit 99
source tests/lib.sh
check_line_endings tests/lex

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
pass=0; fail=0

echo "== preklad lexeru"
detect_sanitizers
# shellcheck disable=SC2086
build_lex_dump "$TMP/asan" -O1 $SAN_FLAGS || { echo "preklad selhal"; exit 99; }
build_lex_dump "$TMP/plain" -O0 || exit 99

# spusti soubor pod sanitizery; navratovy kod musi byt 0 nebo 1 a bez hlaseni
check() {
  local f=$1 label=$2
  timeout 30 "$TMP/asan" < "$f" > /dev/null 2> "$TMP/err"
  local rc=$?
  if grep -q "ERROR: \|runtime error" "$TMP/err"; then
    echo "FAIL $label (sanitizer)"; grep -m4 "ERROR: \|runtime error\|SUMMARY\| #[0-5] " "$TMP/err" | sed 's/^/      /'
    fail=$((fail+1))
  elif [[ $rc -eq 124 ]]; then
    echo "FAIL $label (zaseknuti > 30 s)"; fail=$((fail+1))
  elif [[ $rc -ne 0 && $rc -ne 1 ]]; then
    echo "FAIL $label (navratovy kod $rc)"; fail=$((fail+1))
  else
    pass=$((pass+1))
  fi
}

echo "== 1) vsechny testy v tests/lex pod sanitizery"
for f in tests/lex/*/*.ifj26; do check "$f" "$f"; done

echo "== 2) zatezove vstupy"
S=$TMP/stress; mkdir -p "$S"
rep() { head -c "$2" /dev/zero | tr '\0' "$1"; }
{ rep a 1000000; echo; }                          > "$S/long_identifier"
{ printf '"'; rep x 1000000; printf '"\n'; }      > "$S/long_string"
{ rep 1 100000; echo; }                           > "$S/long_number"
{ printf '1.'; rep 5 100000; echo; }              > "$S/long_float"
{ rep ' ' 1000000; echo a; }                      > "$S/huge_indent"
{ rep '\n' 500000; echo a; }                      > "$S/many_empty_lines"
{ for i in $(seq 100000); do printf '/*'; done
  for i in $(seq 100000); do printf '*/'; done; echo; } > "$S/deep_comment"
{ for i in $(seq 100000); do printf '/*'; done; } > "$S/deep_comment_unclosed"
{ for i in $(seq 200000); do echo 'a = b + 1'; done; } > "$S/many_tokens"
{ for i in $(seq 50000); do printf '"\\n\\t\\\\" '; done; echo; } > "$S/many_strings"
: > "$S/empty"
for f in "$S"/*; do check "$f" "stress/$(basename "$f")"; done

echo "== 3) nahodne vstupy (300 souboru)"
for i in $(seq 300); do
  # mix "zajimavych" znaku a uplne nahodnych bajtu
  { head -c 400 /dev/urandom | tr -c 'ab01_."\\/*\n =<>!@e+()d-' 'a'; head -c $((i % 20)) /dev/urandom; } > "$TMP/fuzz"
  check "$TMP/fuzz" "fuzz #$i"
done

echo "== 4) selhani malloc (N-ta alokace vrati NULL)"
cat > "$TMP/failmalloc.c" <<'C'
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdlib.h>
static long cnt, failat = -1;
static void init(void){ if (failat < 0) { char *e = getenv("FAIL_AT"); failat = e ? atol(e) : 0; } }
void *malloc(size_t n){ static void *(*r)(size_t); if (!r) r = dlsym(RTLD_NEXT, "malloc");
  init(); if (failat > 0 && ++cnt == failat) return NULL; return r(n); }
void *realloc(void *p, size_t n){ static void *(*r)(void *, size_t); if (!r) r = dlsym(RTLD_NEXT, "realloc");
  init(); if (failat > 0 && ++cnt == failat) return NULL; return r(p, n); }
C
"$CC" -shared -fPIC -o "$TMP/failmalloc.so" "$TMP/failmalloc.c" -ldl
for f in tests/lex/tokens/71_spec_factorial.ifj26 tests/lex/tokens/21_string_escapes.ifj26 "$S/long_string"; do
  bad=0
  for n in $(seq 1 150); do
    FAIL_AT=$n LD_PRELOAD="$TMP/failmalloc.so" timeout 10 "$TMP/plain" < "$f" > /dev/null 2>&1
    rc=$?
    # povoleno: 0 (alokace se uz nekonala), 1, 99 (vnitrni chyba). Pad = 134/139...
    if [[ $rc -ne 0 && $rc -ne 1 && $rc -ne 99 ]]; then
      echo "FAIL malloc c. $n selhal na $(basename "$f") -> kod $rc"; bad=1
    fi
  done
  if [[ $bad -eq 0 ]]; then pass=$((pass+1)); else fail=$((fail+1)); fi
done

echo "Souhrn: PASS=$pass FAIL=$fail"
[[ $fail -eq 0 ]]
