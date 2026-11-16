#!/usr/bin/env bash
# Spusti vsechny sady testu a vypise souhrn.
#   bash tests/run_all.sh          (vse krome e2e, pokud chybi ic26int)
# Kazda sada se da pustit i samostatne, viz hlavicky jednotlivych skriptu.
cd "$(dirname "$0")/.." || exit 99
results=()
run_suite() {
  local name=$1; shift
  echo; echo "################ $name ################"
  "$@" | tail -n 400
  local rc=${PIPESTATUS[0]}
  case $rc in
    0)  results+=("OK      $name") ;;
    99) results+=("NESPUST $name (chybi neco potrebneho, viz vypis)") ;;
    *)  results+=("FAIL    $name") ;;
  esac
}
run_suite "lexer - navratove kody" bash tests/run_lex_tests.sh
run_suite "lexer - tokeny"         bash tests/run_token_tests.sh
run_suite "lexer - pamet"          bash tests/run_mem_test.sh
run_suite "parser <-> lexer"       bash tests/run_parser_tests.sh
run_suite "e2e"                    bash tests/run_e2e_tests.sh
echo; echo "================ SOUHRN ================"
printf '%s\n' "${results[@]}"
