import os, sys
BASE = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.abspath(__file__))
H = "import ifj26.*\n\n"
M = H + "@main def run(): Unit =\n"
def w(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, "w", newline="\n").write(text)

# ---------------- platne programy: kod 0, poradi tokenu = vystup lexeru ----------------
ok = {
"01_minimal": M + "  print(1)\n",
"02_spec_factorial": H + "def factorial(n: Int): Int =\n  var result = 1\n  var i: Int = n // uvedeni typu je nepovinne\n"
  "  while i > 1 do\n    result = result * i\n    i = i - 1\n  result // posledni vyraz\n\n"
  "@main def runFoo(): Unit =\n  val n = readInt()\n  val result = factorial(n)\n  print(result)\n  print(\"\\n\")\n",
"03_one_line_functions": H + "def sq(x: Int): Int = x * x\ndef hello(): Unit = print(\"ahoj\")\n\n@main def run(): Unit =\n  hello()\n  val r = sq(3)\n  print(r)\n",
"04_main_on_own_line": H + "@main\ndef run(): Unit =\n  print(1)\n",
"05_nested_blocks_multi_dedent": M +
  "  var i = 0\n  while i < 3 do\n    if i == 1 then\n      print(\"jedna\")\n    else\n      if i == 2 then\n"
  "        print(\"dva\")\n      else\n        print(\"jine\")\n    i = i + 1\n  print(\"konec\")\n",
"06_semicolons": M + "  val a = 1; val b = 2; print(a); print(b)\n  print(a)\n",
"07_call_args_multiline": M + "  val a = 1\n  foo(\n    a,\n    2,\n    )\n\ndef foo(x: Int, y: Int): Unit =\n  print(x)\n",
"08_params_multiline": H + "def add(\n    a: Int,\n    b: Int\n  ): Int =\n  a + b\n\n@main def run(): Unit =\n  val r = add(1, 2)\n  print(r)\n",
"09_expressions": M + "  val x = -(1 + 2) * 3 - -4\n  val y = (1)\n  val u = ()\n  val d = 1 + 2.5\n  val s = \"a\" + \"b\"\n"
  "  val c = (x + y) / (2 - 1)\n  print(x)\n",
"10_return": H + "def f(x: Int): Int =\n  if x > 0 then\n    return x\n  else\n    return 0 - x\n\ndef g(): Unit =\n  return\n\n"
  "@main def run(): Unit =\n  g()\n  val r = f(1)\n  print(r)\n",
"11_comments_blank_lines": H + "// komentar\n\n/* blokovy\n   komentar */\ndef f(): Unit =\n  // uvnitr\n\n  print(1)  // za prikazem\n\n\n"
  "@main def run(): Unit =\n  f() /* inline */\n",
"12_peek_statements": H + "def f(a: Int): Int = a\n\ndef h(): Int =\n  var x = 1\n  x = f(1)\n  f(x)\n  x + 1\n  val y = f(2)\n  return f(y)\n\n"
  "@main def run(): Unit =\n  val r = h()\n  print(r)\n",
"13_strings_everywhere": H + "def p(s: String): Unit = print(s)\n\n@main def run(): Unit =\n  val s = \"x\"\n  var t: String = \"y\"\n"
  "  t = \"z\" + s\n  p(\"lit\")\n  p(s)\n  print(\"\"\"vice\nradku\"\"\")\n  val e = \"\"\n",
"14_no_trailing_newline": M + "  print(1)",
"15_call_before_definition": M + "  later(1)\n\ndef later(x: Int): Unit =\n  print(x)\n",
"16_paren_expr_multiline": M + "  val x = (1 +\n    2) * 3\n  print(x)\n",
"17_while_in_while": M + "  var i = 0\n  while i < 2 do\n    var j = 0\n    while j < 2 do\n      j = j + 1\n    i = i + 1\n  print(i)\n",
}
for k, v in ok.items():
    w(f"{BASE}/ok/{k}.ifj26", v)

# ---------------- chybne programy: kod + radek, na kterem MUSI parser skoncit ----------------
# stop = posledni radek ladiciho vypisu (bez koncovych mezer)
err = {
"01_missing_then": (2, M + "  val x = 1\n  if x > 0\n    print(1)\n  else\n    print(2)\n",
    "[2] TOKEN_IF TOKEN_IDENTIFIER(x) TOKEN_GT TOKEN_INT_LITERAL(0) TOKEN_EOL"),
"02_double_assign": (2, M + "  val x = = 5\n",
    "[2] TOKEN_VAL TOKEN_IDENTIFIER(x) TOKEN_ASSIGN TOKEN_ASSIGN"),
"03_two_operands": (2, M + "  val x = 1 2\n",
    "[2] TOKEN_VAL TOKEN_IDENTIFIER(x) TOKEN_ASSIGN TOKEN_INT_LITERAL(1) TOKEN_INT_LITERAL(2)"),
"04_missing_rparen": (2, M + "  print(1\n  print(2)\n",
    "[2] TOKEN_IDENTIFIER(print)"),
"05_else_misaligned": (2, M + "  val x = 1\n  if x > 0 then\n    print(1)\nelse\n    print(2)\n",
    "[0] TOKEN_ELSE"),
"06_trailing_comma_same_line": (2, M + "  foo(1,)\n\ndef foo(a: Int): Unit = print(a)\n",
    "[2] TOKEN_IDENTIFIER(foo) TOKEN_LPAREN TOKEN_INT_LITERAL(1) TOKEN_COMMA TOKEN_RPAREN"),
"07_missing_prolog": (2, "@main def run(): Unit =\n  print(1)\n",
    "[0] TOKEN_AT_MAIN"),
"08_syntax_before_lex_error": (2, M + "  val x = = 5\n  val y = $\n",
    "[2] TOKEN_VAL TOKEN_IDENTIFIER(x) TOKEN_ASSIGN TOKEN_ASSIGN"),
"09_lex_error_before_syntax": (1, M + "  val x = $\n  val = =\n",
    "[2] TOKEN_VAL TOKEN_IDENTIFIER(x) TOKEN_ASSIGN"),
"10_lex_error_in_peeked_token": (1, M + "  val x = 1\n  x$\n",
    "[2] TOKEN_IDENTIFIER(x)"),
"11_continuation_not_indented": (2, M + "  foo(1,\n  2)\n\ndef foo(a: Int, b: Int): Unit = print(a)\n",
    "[2] TOKEN_INT_LITERAL(2)"),
"12_empty_block": (2, H + "def f(): Unit =\n\n@main def g(): Unit =\n  print(1)\n",
    "[0] TOKEN_AT_MAIN"),
"13_unexpected_indent": (2, M + "  val a = 1\n    val b = 2\n",
    "[4] TOKEN_VAL"),
"14_missing_main": (3, H + "def f(): Unit =\n  print(1)\n",
    "TOKEN_EOF"),
"15_eof_inside_parens": (2, M + "  print(1\n",
    "TOKEN_EOF"),
"16_statement_starts_with_operator": (2, M + "  * 5\n",
    "[2] TOKEN_MULTIPLY"),
"17_code_after_main_at_top_level": (2, M + "  print(1)\nprint(2)\n",
    "[0] TOKEN_IDENTIFIER(print)"),
"19_binary_op_without_left_operand": (2, M + "  val y = 1\n  val x = * y\n",
    "[2] TOKEN_VAL TOKEN_IDENTIFIER(x) TOKEN_ASSIGN TOKEN_MULTIPLY"),
"20_two_binary_ops": (2, M + "  val y = 1\n  val x = 1 + * y\n",
    "[2] TOKEN_VAL TOKEN_IDENTIFIER(x) TOKEN_ASSIGN TOKEN_INT_LITERAL(1) TOKEN_PLUS TOKEN_MULTIPLY"),
"18_prolog_twice": (2, H + "import ifj26.*\n" + "@main def run(): Unit =\n  print(1)\n",
    "[0] TOKEN_IMPORT"),
}
for k, (code, src, stop) in err.items():
    w(f"{BASE}/err/{k}.ifj26", src)
    w(f"{BASE}/err/{k}.code", f"{code}\n")
    w(f"{BASE}/err/{k}.stop", stop + "\n")

# ---------- dalsi platne programy (komunikace parser <-> lexer) ----------
ok2 = {
# parser_peek vrati konec radku / konec souboru / strednik / dalsi radek
"18_peek_returns_eol": M + "  val x = 1\n  x\n  val z = x\n  print(z)\n",
"19_peek_returns_eof": H + "def g(a: Int): Int = a\n\n@main def run(): Unit =\n  val x = 1\n  x",
"20_peek_returns_semicolon": M + "  val x = 1\n  val y = 2\n  x; y; print(x)\n",
"21_peek_before_dedent": M + "  var i = 0\n  while i < 1 do\n    i = i + 1\n    i\n  print(i)\n",
"22_one_line_function_eof": H + "@main def run(): Unit = print(1)\n\ndef g(a: Int): Int = a",
"23_peek_identifier_then_call_next_line": M + "  val x = 1\n  x\n  print(x)\n",
# konce radku v zavorkach
"24_nested_parens_multiline": M + "  val x = ((1 +\n      2) *\n      (3 -\n      4))\n  print(x)\n",
"25_line_comment_inside_parens": M + "  foo(1, // komentar uvnitr zavorek\n      2)\n\ndef foo(a: Int, b: Int): Unit = print(a)\n",
"26_block_comment_multiline_in_parens": M + "  foo(1, /* viceradkovy\n      komentar */\n      2)\n\ndef foo(a: Int, b: Int): Unit = print(a)\n",
"27_empty_lines_inside_parens": M + "  foo(\n\n      1,\n\n      2\n    )\n\ndef foo(a: Int, b: Int): Unit = print(a)\n",
"28_string_args_multiline": M + "  foo(\"a\",\n      \"b\")\n\ndef foo(a: String, b: String): Unit = print(a)\n",
# anotace a odsazeni
"29_main_annotation_then_comment": H + "@main\n// komentar mezi anotaci a def\n\ndef run(): Unit =\n  print(1)\n",
"30_deep_nesting": M + "".join("  " * (i + 1) + f"var v{i} = 0\n" + "  " * (i + 1) + f"while v{i} < 1 do\n" for i in range(20))
    + "  " * 21 + "print(1)\n" + "".join("  " * (i + 2) + f"v{i} = v{i} + 1\n" for i in reversed(range(20))),
"31_dedent_with_comments_between": M + "  var i = 0\n  while i < 1 do\n    if i == 0 then\n      i = 1\n    else\n      i = 2\n// komentar na zacatku\n      // komentar s odsazenim\n\n  print(i)\n",
# zatez: hodne tokenu, at se projevi i chyby v bufferech
"32_many_statements": M + "  var x = 0\n" + "".join(f"  x = x + {i}\n  print(x)\n" for i in range(3000)),
"33_many_functions": H + "".join(f"def f{i}(a: Int): Int = a\n" for i in range(500)) + "\n@main def run(): Unit =\n" + "".join(f"  val r{i} = f{i}({i})\n" for i in range(500)),
"34_long_identifiers_and_strings": M + "  val " + "a" * 5000 + " = \"" + "x" * 20000 + "\"\n  print(" + "a" * 5000 + ")\n",
}
for k, v in ok2.items():
    w(f"{BASE}/ok/{k}.ifj26", v)

# ---------- dalsi chybne programy (komunikace parser <-> lexer) ----------
err2 = {
# chyba lexeru na ruznych mistech, parser ji musi predat beze zmeny (kod 1)
"21_lex_error_first_token": (1, "$import ifj26.*\n", ""),
"22_lex_error_in_prolog": (1, "import ifj26.$\n", "[0] TOKEN_IMPORT TOKEN_IDENTIFIER(ifj26) TOKEN_DOT"),
"23_lex_error_after_consumed_peek": (1, M + "  var x = 1\n  x = $\n", "[2] TOKEN_IDENTIFIER(x) TOKEN_ASSIGN"),
"24_lex_error_after_eol_in_parens": (1, M + "  foo(1,\n      $)\n\ndef foo(a: Int, b: Int): Unit = print(a)\n",
    "[2] TOKEN_IDENTIFIER(foo) TOKEN_LPAREN TOKEN_INT_LITERAL(1) TOKEN_COMMA ~TOKEN_EOL"),
"25_tab_indent_continuation_line": (1, M + "  foo(1,\n\t2)\n\ndef foo(a: Int, b: Int): Unit = print(a)\n",
    "[2] TOKEN_IDENTIFIER(foo) TOKEN_LPAREN TOKEN_INT_LITERAL(1) TOKEN_COMMA ~TOKEN_EOL"),
"26_unterminated_string_in_args": (1, M + "  foo(\"a,\n      2)\n\ndef foo(a: String, b: Int): Unit = print(a)\n",
    "[2] TOKEN_IDENTIFIER(foo) TOKEN_LPAREN"),
"27_unterminated_comment_in_parens": (1, M + "  foo(1, /* neukonceny\n      2)\n\ndef foo(a: Int, b: Int): Unit = print(a)\n",
    "[2] TOKEN_IDENTIFIER(foo) TOKEN_LPAREN TOKEN_INT_LITERAL(1) TOKEN_COMMA"),
"28_lex_error_in_last_token": (1, M + "  print(1)\n  $", "[2] TOKEN_IDENTIFIER(print) TOKEN_LPAREN TOKEN_INT_LITERAL(1) TOKEN_RPAREN TOKEN_EOL"),
# syntakticka chyba tesne za nahlednutym tokenem
"29_assign_twice_after_peek": (2, M + "  var x = 1\n  x = = 1\n", "[2] TOKEN_IDENTIFIER(x) TOKEN_ASSIGN TOKEN_ASSIGN"),
"30_eof_after_function_header": (2, H + "@main def run(): Unit =", "TOKEN_EOF"),
"31_main_annotation_indented_def": (2, H + "@main\n  def run(): Unit =\n    print(1)\n", "[2] TOKEN_DEF"),
"32_call_missing_comma": (2, M + "  foo(1 2)\n\ndef foo(a: Int, b: Int): Unit = print(a)\n",
    "[2] TOKEN_IDENTIFIER(foo) TOKEN_LPAREN TOKEN_INT_LITERAL(1) TOKEN_INT_LITERAL(2)"),
}
for k, (code, src, stop) in err2.items():
    w(f"{BASE}/err/{k}.ifj26", src)
    w(f"{BASE}/err/{k}.code", f"{code}\n")
    w(f"{BASE}/err/{k}.stop", stop + "\n")
print(len(ok) + len(ok2), "ok,", len(err) + len(err2), "err")
