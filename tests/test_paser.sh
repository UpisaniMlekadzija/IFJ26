#!/bin/bash
# Spusti testy parseru ze souboru s testy (vychozi tests/parser_tests.txt).
# Kazdy test se posle prekladaci na stdin a porovna se navratovy kod.
# Test neprojde ani tehdy, kdyz AddressSanitizer neco vypise na stderr.
#
# Pouziti (z korene repa):  bash tests/run_tests.sh [soubor_s_testy]
set -u
VERBOSE=0
if [ "${1:-}" = "-v" ]; then
    VERBOSE=1
    shift
fi
TESTS=${1:-tests/parser_tests.txt}
BIN=build/parser_test

# Preklad: vse ze src krome main.c (testovaci main Savy) + vlastni driver
mkdir -p build
SOURCES=$(ls src/*.c | grep -v '/main\.c$')
gcc -std=c11 -Wall -Wextra -g -fsanitize=address,undefined \
    -Isrc -o "$BIN" tests/parse_driver.c $SOURCES || exit 1

pass=0
fail=0
name=""
expected=""
source=""

# Spusti jeden nacteny test (pokud nejaky je)
run_test() {
    [ -z "$name" ] && return
    errors=$(printf '%s' "$source" | "$BIN" 2>&1 >/dev/null)
    code=$?
    if [ "$code" = "$expected" ] && [ -z "$errors" ]; then
        pass=$((pass + 1))
        [ "$VERBOSE" -eq 1 ] && echo "ok   $name (kod $code)"
    else
        fail=$((fail + 1))
        echo "FAIL $name: ocekavano $expected, dostal $code"
        [ -n "$errors" ] && echo "$errors" | head -5
    fi
}

while IFS= read -r line || [ -n "$line" ]; do
    if [[ "$line" =~ ^###\ ([0-9]+)\ (.+)$ ]]; then
        run_test
        expected=${BASH_REMATCH[1]}
        name=${BASH_REMATCH[2]}
        source=""
    elif [[ "$line" == \#* ]]; then
        continue # komentar (radek zacinajici '#', ktery neni hlavicka)
    elif [ -n "$name" ]; then
        source+="$line"$'\n'
    fi
done < "$TESTS"
run_test

echo "pass=$pass fail=$fail"
[ "$fail" -eq 0 ]
