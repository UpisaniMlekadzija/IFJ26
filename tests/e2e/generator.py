#!/usr/bin/env python3
# Generator e2e testu 16+ (testy 01-15 jsou psane rucne).
# Vsechny testy i ocekavane vystupy jsou odvozene ze Specifikace IFJ26,
# NE z kodu prekladace. U kazdeho testu je v komentari odkaz na kapitolu.
#
# Soubory testu:  X.ifj26  program
#                 X.out    ocekavany stdout (presne)
#                 X.in     stdin (nepovinne)
#                 X.code   ocekavany kod PREKLADACE (nepovinne, jinak 0)
#                 X.rc     ocekavany kod INTERPRETU (nepovinne, jinak 0)
# Spusteni: python3 tests/e2e/generator.py
import os

OUT = os.path.dirname(os.path.abspath(__file__))
H = "import ifj26.*\n\n"
M = H + "@main def run(): Unit =\n"
T = {}


def ok(name, src, out, inp=None):
    T[name] = dict(src=src, out=out, inp=inp)


def err(name, code, src):
    T[name] = dict(src=src, code=code)


def rt(name, rc, src, out, inp=None):
    T[name] = dict(src=src, out=out, rc=rc, inp=inp)


def body(*lines):
    """Telo @main: kazdy radek odsazeny 2 mezerami."""
    return M + "".join("  " + l + "\n" for l in lines)


NL = 'print("\\n")'

# =====================================================================
# A) FUNKCNI PROGRAMY (prekladac 0, interpret 0, porovna se vystup)
# =====================================================================

# kap. 3: deleni dvou Int je celociselne a zaokrouhluje K NULE
# (pozor: instrukce IDIV zaokrouhluje k -nekonecnu, generator to musi osetrit)
ok("16_int_div_toward_zero", body(
    "val a = -7", "val b = 2", "val c = 7", "val d = -2",
    "val r1 = a / b", "print(r1)", NL,
    "val r2 = c / d", "print(r2)", NL,
    "val r3 = a / d", "print(r3)", NL,
    "val r4 = c / b", "print(r4)", NL,
    "val r5 = -1 / 2", "print(r5)", NL),
    "-3\n-3\n3\n3\n0\n")

# kap. 3: priority a leva asociativita
ok("17_precedence_assoc", body(
    "val a = 2 + 3 * 4", "print(a)", NL,
    "val b = (2 + 3) * 4", "print(b)", NL,
    "val c = 10 - 4 - 3", "print(c)", NL,
    "val d = 100 / 10 / 5", "print(d)", NL,
    "val e = -(2 + 3)", "print(e)", NL,
    "val f = -2 * -3", "print(f)", NL,
    "val g = 2 * 3 + 4 * 5 - 6 / 2", "print(g)", NL),
    "14\n20\n3\n2\n-5\n6\n23\n")

# kap. 4 print + 7.4.4 WRITE: Double se vypisuje formatem %a
ok("18_print_double_hex", body(
    "val a = 2.5", "print(a)", NL,
    "val b = 1 + 0.5", "print(b)", NL,
    "val c = 7 / 2.0", "print(c)", NL,
    "val d: Double = 4", "print(d)", NL,
    "val e = -1.5", "print(e)", NL,
    "val f = 1e2", "print(f)", NL,
    "val g = .25", "print(g)", NL),
    "0x1.4p+1\n0x1.8p+0\n0x1.cp+1\n0x1p+2\n-0x1.8p+0\n0x1.9p+6\n0x1p-2\n")

# kap. 4 toStr: Double s nenulovou desetinnou casti jako %.2f
ok("19_tostr_double", body(
    "val a = 3.14159", "val sa = toStr(a)", "print(sa)", NL,
    "val b = -0.5", "val sb = toStr(b)", "print(sb)", NL,
    "val c = 1.999", "val sc = toStr(c)", "print(sc)", NL),
    "3.14\n-0.50\n2.00\n")

# kap. 4 toStr pro Int a Unit
ok("20_tostr_int_unit", body(
    "val n = -42", "val s = toStr(n)", 'val t = s + "!"', "print(t)", NL,
    "val z = 0", "val sz = toStr(z)", "print(sz)", NL,
    "val u = ()", "val su = toStr(u)", "print(su)", NL),
    "-42!\n0\n()\n")

# kap. 3: lexikograficke porovnani retezcu
ok("21_string_compare", body(
    'if "abc" < "abd" then', '  print("1")', "else", '  print("0")',
    'if "b" > "abc" then', '  print("1")', "else", '  print("0")',
    'if "abc" == "abc" then', '  print("1")', "else", '  print("0")',
    'if "a" != "b" then', '  print("1")', "else", '  print("0")',
    'if "" < "a" then', '  print("1")', "else", '  print("0")',
    'if "ab" <= "ab" then', '  print("1")', "else", '  print("0")',
    'if "B" < "a" then', '  print("1")', "else", '  print("0")',
    NL),
    "1111111\n")

# kap. 3: porovnani Int s Double (konverze Int -> Double)
ok("22_compare_mixed_numeric", body(
    "val i = 2", "val d = 2.0",
    "if i == d then", '  print("eq ")', "else", '  print("ne ")',
    "if 3 > 2.5 then", '  print("gt ")', "else", '  print("le ")',
    "if 1 <= 1 then", '  print("le ")', "else", '  print("gt ")',
    "if 1 >= 2 then", '  print("ge")', "else", '  print("lt")',
    NL),
    "eq gt le lt\n")

# kap. 2.5: vnorene cykly
ok("23_nested_while", body(
    "var i = 1",
    "while i <= 3 do",
    "  var j = 1",
    "  while j <= 3 do",
    "    val p = i * j",
    "    print(p)",
    '    print(" ")',
    "    j = j + 1",
    "  " + NL,
    "  i = i + 1"),
    "1 2 3 \n2 4 6 \n3 6 9 \n")

# kap. 2.2: prekryti (shadowing) v podbloku
ok("24_shadowing", body(
    "val x = 1",
    "if x < 2 then",
    "  val x = 2",
    "  print(x)",
    "else",
    "  ()",
    "print(x)",
    "var i = 0",
    "while i < 1 do",
    '  val x = "s"',
    "  print(x)",
    "  i = i + 1",
    "print(x)", NL),
    "21s1\n")

# kap. 2.4: kazda vetev ma vlastni rozsah, stejne jmeno ve dvou vetvich
ok("25_same_name_in_both_branches", body(
    "val a = 5",
    "if a > 3 then",
    "  val y = 10",
    "  print(y)",
    "else",
    "  val y = 20",
    "  print(y)",
    "if a > 7 then",
    "  val y = 30",
    "  print(y)",
    "else",
    "  val y = 40",
    "  print(y)",
    NL),
    "1040\n")

# kap. 2.3: vzajemna rekurze, volani pred definici
ok("26_mutual_recursion", M +
   "  val n = 7\n  val e = isEven(n)\n  print(e)\n  val m = 10\n  val f = isEven(m)\n  print(f)\n  print(\"\\n\")\n\n"
   "def isEven(n: Int): Int =\n  if n == 0 then\n    return 1\n  else\n    val k = n - 1\n    return isOdd(k)\n\n"
   "def isOdd(n: Int): Int =\n  if n == 0 then\n    return 0\n  else\n    val k = n - 1\n    return isEven(k)\n",
   "01\n")

# kap. 2.3: rekurze s explicitnim typem
ok("27_fibonacci_recursive", H +
   "def fib(n: Int): Int =\n  if n < 2 then\n    return n\n  else\n    val a = n - 1\n    val b = n - 2\n"
   "    val x = fib(a)\n    val y = fib(b)\n    return x + y\n\n"
   "@main def run(): Unit =\n  val n = readInt()\n  val r = fib(n)\n  print(r)\n  print(\"\\n\")\n",
   "610\n", inp="15\n")

# kap. 2.3 pravidlo 1: return ukonci funkci i z cyklu
ok("28_return_from_loop", H +
   "def firstSquareOver(limit: Int): Int =\n  var i = 0\n  while i < 100 do\n"
   "    if i * i > limit then\n      return i\n    else\n      ()\n    i = i + 1\n  return 0 - 1\n\n"
   "@main def run(): Unit =\n  val a = 50\n  val r = firstSquareOver(a)\n  print(r)\n  print(\"\\n\")\n"
   "  val b = 100000\n  val s = firstSquareOver(b)\n  print(s)\n  print(\"\\n\")\n",
   "8\n-1\n")

# kap. 2.3 pravidlo 4: funkce s explicitnim Unit vraci () a hodnotu zahodi
ok("29_unit_function_returns_unit", H +
   "def f(): Unit = 5\n\n"
   "def g(): Unit =\n  print(\"g\")\n  42\n\n"
   "@main def run(): Unit =\n  val u = f()\n  print(u)\n  val v = g()\n  print(v)\n  print(\"\\n\")\n",
   "()g()\n")

# kap. 2.3: odvozeni navratoveho typu bez rekurze a bez return
ok("30_inferred_return_type", H +
   "def inc(x: Int) = x + 1\n\ndef greet() = \"ahoj\"\n\n"
   "def half(x: Int) =\n  val y = x / 2\n  y\n\n"
   "@main def run(): Unit =\n  val a = inc(4)\n  print(a)\n  val s = greet()\n  print(s)\n"
   "  val h = half(9)\n  print(h)\n  print(\"\\n\")\n",
   "5ahoj4\n")

# kap. 1.3 + 4 print: typ Unit jako promenna i parametr, vypis "()"
ok("31_unit_values", H +
   "def p(x: Unit): Unit = print(x)\n\n"
   "@main def run(): Unit =\n  val u = ()\n  print(u)\n  val w: Unit = ()\n  print(w)\n  p(u)\n  print(\"\\n\")\n",
   "()()()\n")

# kap. 1.1: escape sekvence v retezcich
ok("32_string_escapes", body(
    'print("a\\tb\\n")',
    'print("back\\\\slash\\n")',
    'print("quote\\"q\\n")',
    'print("cr\\r\\n")'),
    "a\tb\nback\\slash\nquote\"q\ncr\r\n")

# kap. 1.1: viceradkovy retezec - obsah doslova, escape se nevyhodnocuji
ok("33_multiline_string_literal", M +
   '  val s = """a\\nb\n c"d"""\n  print(s)\n  print("\\n")\n',
   'a\\nb\n c"d\n')

# kap. 4: chr, konkatenace, strLength
ok("34_build_string_loop", body(
    'var s = ""', "var i = 0",
    "while i < 5 do",
    "  val code = 97 + i",
    "  val ch = chr(code)",
    "  s = s + ch",
    "  i = i + 1",
    "print(s)", NL,
    "val n = strLength(s)", "print(n)", NL),
    "abcde\n5\n")

# kap. 4 subStr: platne krajni pripady
ok("35_substr_edges", body(
    'val s = "abcdef"',
    "val a = subStr(s, 0, 0)", 'print("[")', "print(a)", 'print("]")',
    "val b = subStr(s, 0, 6)", "print(b)",
    "val c = subStr(s, 5, 6)", "print(c)",
    "val d = subStr(s, 2, 4)", "print(d)",
    "val e = subStr(s, 3, 3)", 'print("[")', "print(e)", 'print("]")',
    NL),
    "[]abcdeffcd[]\n")

# kap. 4 ord: mimo rozsah vraci -1 (ne chybu)
ok("36_ord_edges", body(
    'val s = "abc"', 'val empty = ""', "val neg = -1",
    "val a = ord(s, 0)", "print(a)", 'print(" ")',
    "val b = ord(s, 2)", "print(b)", 'print(" ")',
    "val c = ord(s, 3)", "print(c)", 'print(" ")',
    "val d = ord(empty, 0)", "print(d)", 'print(" ")',
    "val e = ord(s, neg)", "print(e)", NL),
    "97 99 -1 -1 -1\n")

# kap. 4 chr: tisknutelne znaky
ok("37_chr_values", body(
    "val a = chr(65)", "print(a)",
    "val b = chr(32)", "print(b)",
    "val c = chr(126)", "print(c)",
    "val d = chr(48)", "print(d)",
    "val e = chr(10)", "print(e)"),
    "A ~0\n")

# kap. 4 readInt: cely radek musi byt platne Int, jinak 0; EOF -> 0
ok("38_readint_formats", body(
    *[x for i in range(6) for x in (f"val v{i} = readInt()", f"print(v{i})", 'print(" ")')], NL),
    "42 -17 0 0 0 0 \n", inp="42\n-17\n 5\nabc\n1_000\n")

# kap. 4 readDouble
ok("39_readdouble", body(
    "val a = readDouble()", "print(a)", NL,
    "val b = readDouble()", "print(b)", NL,
    "val c = readDouble()", "val i = toInt(c)", "print(i)", NL),
    "0x1.4p+1\n0x1.9p+6\n3\n", inp="2.5\n1e2\n3.75\n")

# kap. 4 readLine: vraci radek VCETNE ukoncovaciho LF, po EOF prazdny retezec
ok("40_readline_keeps_newline", body(
    "val a = readLine()", "val b = readLine()", "val c = readLine()",
    'print("[")', "print(a)", 'print("]")',
    'print("[")', "print(b)", 'print("]")',
    'print("[")', "print(c)", 'print("]")', NL),
    "[ab\n][cd][]\n", inp="ab\ncd")

# kap. 1.3: jedina implicitni konverze Int -> Double
ok("41_int_to_double_widening", H +
   "def half(x: Double): Double = x / 2\n\n"
   "@main def run(): Unit =\n  var d = 1.5\n  d = 2\n  print(d)\n  print(\"\\n\")\n"
   "  val i = 5\n  val h = half(i)\n  print(h)\n  print(\"\\n\")\n"
   "  val e: Double = i\n  print(e)\n  print(\"\\n\")\n",
   "0x1p+1\n0x1.4p+1\n0x1.4p+2\n")

# kap. 4 toInt: oseknuti desetinne casti
ok("42_toint_truncate", body(
    "val a = -2.7", "val x = toInt(a)", "print(x)", NL,
    "val b = 2.99", "val y = toInt(b)", "print(y)", NL,
    "val c = 5.0", "val z = toInt(c)", "print(z)", NL),
    "-2\n2\n5\n")

# kap. 2.3: poradi argumentu
ok("43_argument_order", H +
   "def sub(a: Int, b: Int): Int = a - b\n\n"
   "def join(a: String, b: String, c: String): String =\n  val ab = a + b\n  ab + c\n\n"
   "@main def run(): Unit =\n  val r = sub(10, 3)\n  print(r)\n  val s = join(\"x\", \"y\", \"z\")\n  print(s)\n  print(\"\\n\")\n",
   "7xyz\n")

# kap. 1.2: strednik jako oddelovac, komentare, prazdne radky
ok("44_semicolons_comments", H +
   "// komentar pred main\n/* blokovy\n   komentar */\n@main def run(): Unit =\n"
   "  val a = 1; val b = 2 // komentar\n\n  print(a); print(b) /* inline */\n\n\n"
   "  // jen komentar\n  print(\"\\n\")\n",
   "12\n")

# kap. 1.2: koncova carka a argumenty pres vice radku
ok("45_multiline_args_trailing_comma", H +
   "def add3(\n    a: Int,\n    b: Int,\n    c: Int,\n  ): Int =\n  a + b + c\n\n"
   "@main def run(): Unit =\n  val r = add3(\n    1,\n    20,\n    300,\n    )\n  print(r)\n  print(\"\\n\")\n",
   "321\n")

# kap. 2.4: vnorene if/else
ok("46_nested_if_grade", H +
   "def grade(p: Int): String =\n"
   "  if p >= 90 then\n    return \"A\"\n  else\n"
   "    if p >= 70 then\n      return \"B\"\n    else\n"
   "      if p >= 50 then\n        return \"C\"\n      else\n        return \"F\"\n\n"
   "@main def run(): Unit =\n"
   + "".join(f"  val p{i} = readInt()\n  val g{i} = grade(p{i})\n  print(g{i})\n" for i in range(5))
   + "  print(\"\\n\")\n",
   "AABCF\n", inp="95\n90\n70\n69\n10\n")

# kap. 2.5: cyklus s nulovym poctem opakovani
ok("47_while_zero_iterations", body(
    "var i = 10", "while i < 5 do", '  print("nikdy")', "  i = i + 1",
    'print("hotovo\\n")'),
    "hotovo\n")

# kap. 2.3: hluboka rekurze
ok("48_deep_recursion_sum", H +
   "def sum(n: Int): Int =\n  if n == 0 then\n    return 0\n  else\n    val m = n - 1\n    val s = sum(m)\n    return s + n\n\n"
   "@main def run(): Unit =\n  val n = 1000\n  val r = sum(n)\n  print(r)\n  print(\"\\n\")\n",
   "500500\n")

# algoritmus: NSD odcitanim
ok("49_gcd_loop", H +
   "def gcd(x: Int, y: Int): Int =\n  var a = x\n  var b = y\n  while a != b do\n"
   "    if a > b then\n      a = a - b\n    else\n      b = b - a\n  a\n\n"
   "@main def run(): Unit =\n  val r = gcd(48, 18)\n  print(r)\n  val s = gcd(17, 5)\n  print(s)\n  print(\"\\n\")\n",
   "61\n")

# algoritmus: prvocisla (zbytek pres celociselne deleni)
ok("50_primes", body(
    "var n = 2",
    "while n < 30 do",
    "  var d = 2",
    "  var prime = 1",
    "  while d * d <= n do",
    "    val q = n / d",
    "    if q * d == n then",
    "      prime = 0",
    "    else",
    "      ()",
    "    d = d + 1",
    "  if prime == 1 then",
    "    print(n)",
    '    print(" ")',
    "  else",
    "    ()",
    "  n = n + 1",
    NL),
    "2 3 5 7 11 13 17 19 23 29 \n")

# algoritmus: obraceni retezce
ok("51_reverse_string", H +
   "def reverse(s: String): String =\n  var r = \"\"\n  var i = strLength(s)\n  while i > 0 do\n"
   "    val j = i - 1\n    val c = subStr(s, j, i)\n    r = r + c\n    i = i - 1\n  r\n\n"
   "@main def run(): Unit =\n  val s = readLine()\n  val t = reverse(s)\n  print(t)\n  print(\"\\n\")\n",
   "fedcba\n", inp="abcdef")

# kap. 2.3: holy return ve funkci s explicitnim Unit
ok("52_bare_return_in_unit", H +
   "def check(x: Int): Unit =\n  if x < 0 then\n    print(\"neg \")\n    return\n  else\n    ()\n  print(\"pos \")\n\n"
   "@main def run(): Unit =\n  val a = -1\n  check(a)\n  check(5)\n  print(\"\\n\")\n",
   "neg pos \n")

# kap. 2: anotace @main na samostatnem radku, libovolne jmeno, main neni posledni
ok("53_main_own_line_not_last", H +
   "@main\ndef zacatek(): Unit =\n  val x = helper()\n  print(x)\n  print(\"\\n\")\n\n"
   "def helper(): Int = 7\n",
   "7\n")

# kap. 2.2: promenna var, opakovane prirazeni, Double aritmetika
ok("54_double_arithmetic", body(
    "var x = 0.5", "x = x * 3", "print(x)", NL,
    "x = x - 0.5", "print(x)", NL,
    "val y = x / 4", "print(y)", NL,
    "val z = 1.5 + 1", "print(z)", NL),
    "0x1.8p+0\n0x1p+0\n0x1p-2\n0x1.4p+1\n")

# kap. 2.3: return s volanim a vysledek posledniho prikazu bloku
ok("55_return_call_and_last_expr", H +
   "def twice(x: Int): Int = x * 2\n\n"
   "def quad(x: Int): Int =\n  val y = twice(x)\n  return twice(y)\n\n"
   "def last(x: Int): Int =\n  val a = x + 1\n  twice(a)\n\n"
   "@main def run(): Unit =\n  val q = quad(3)\n  print(q)\n  val l = last(4)\n  print(l)\n  print(\"\\n\")\n",
   "1210\n")

# kap. 2.4: if jako posledni prikaz funkce s Unit, ve vetvich volani
ok("56_unit_function_ends_with_if", H +
   "def show(x: Int): Unit =\n  if x > 0 then\n    print(\"+\")\n  else\n    print(\"-\")\n\n"
   "@main def run(): Unit =\n  val a = 1\n  val b = -1\n  show(a)\n  show(b)\n  show(a)\n  print(\"\\n\")\n",
   "+-+\n")

# kap. 3: zavorky, unarni minus nad Double a vyrazy v podminkach
ok("57_conditions_with_expressions", body(
    "val a = 3", "val b = 4",
    "if (a + b) * 2 == 14 then", '  print("ok1 ")', "else", '  print("no1 ")',
    "if -a < 0 then", '  print("ok2 ")', "else", '  print("no2 ")',
    "val c = -2.5",
    "if c * 2 == -5 then", '  print("ok3")', "else", '  print("no3")',
    NL),
    "ok1 ok2 ok3\n")

# kap. 4: print primo literalu ruznych typu
ok("58_print_literals", body(
    "print(42)", 'print(" ")', "val m = -7", "print(m)", 'print(" ")', 'print("s")', 'print(" ")',
    "print(())", 'print(" ")', "print(0.5)", NL),
    "42 -7 s () 0x1p-1\n")

# kap. 2.3: parametry jsou predavany hodnotou
ok("59_pass_by_value", H +
   "def modify(x: Int): Int =\n  var y = x\n  y = y + 100\n  y\n\n"
   "@main def run(): Unit =\n  var a = 1\n  val b = modify(a)\n  print(a)\n  print(\" \")\n  print(b)\n  print(\"\\n\")\n",
   "1 101\n")

# kap. 2.5: podminka cyklu se vyhodnocuje pred kazdou iteraci
ok("60_countdown", body(
    "var i = 5", "while i > 0 do", "  print(i)", "  i = i - 1", 'print(" start\\n")'),
    "54321 start\n")

# =====================================================================
# B) CHYBY PRI PREKLADU (kap. 6) - kazdy program ma prave jednu chybu
# =====================================================================
# --- 2: syntakticka ---
err("e2_01_missing_prolog", 2, "@main def run(): Unit =\n  print(1)\n")
err("e2_02_missing_else", 2, body("val x = 1", "if x > 0 then", "  print(x)"))
err("e2_03_missing_then", 2, body("val x = 1", "if x > 0", "  print(x)", "else", "  ()"))
err("e2_04_missing_do", 2, body("var x = 1", "while x > 0", "  x = x - 1"))
err("e2_05_empty_function_body", 2, H + "def f(): Unit =\n\n@main def run(): Unit =\n  print(1)\n")
err("e2_06_expr_continues_next_line", 2, body("val x = 1 +", "  2", "print(x)"))
err("e2_07_line_starts_with_operator", 2, body("val x = 1", "+ 2", "print(x)"))
err("e2_08_statement_at_top_level", 2, H + "val x = 1\n\n@main def run(): Unit =\n  print(1)\n")
err("e2_09_trailing_comma_same_line", 2, H + "def f(a: Int): Int = a\n\n@main def run(): Unit =\n  val x = f(1,)\n  print(x)\n")
err("e2_10_prolog_twice", 2, H + M + "  print(1)\n")
err("e2_11_missing_initialization", 2, body("val x: Int", "print(1)"))
err("e2_12_else_wrong_indent", 2, body("val x = 1", "if x > 0 then", "  print(1)", "  else", "  print(2)"))
err("e2_14_missing_rparen", 2, body("print(1", "print(2)"))

# --- 3: nedefinovane ---
err("e3_01_undefined_function", 3, body("foo(1)"))
err("e3_02_use_before_definition", 3, body("print(x)", "val x = 1"))
err("e3_03_variable_out_of_scope", 3, body("val a = 1", "if a > 0 then", "  val y = 2", "  print(y)", "else", "  ()", "print(y)"))
err("e3_04_missing_main", 3, H + "def f(): Unit =\n  print(1)\n")
err("e3_05_variable_of_other_function", 3, H + "def f(): Int =\n  val secret = 1\n  secret\n\n@main def run(): Unit =\n  print(secret)\n")
err("e3_06_while_body_var_after_loop", 3, body("var i = 0", "while i < 1 do", "  val z = 5", "  i = i + 1", "print(z)"))

# --- 4: redefinice ---
err("e4_01_redefine_variable", 4, body("val x = 1", "val x = 2", "print(x)"))
err("e4_02_redefine_function", 4, H + "def f(): Int = 1\n\ndef f(): Int = 2\n\n@main def run(): Unit =\n  print(1)\n")
err("e4_03_two_mains", 4, H + "@main def a(): Unit =\n  print(1)\n\n@main def b(): Unit =\n  print(2)\n")
err("e4_04_redefine_var_with_var", 4, body("var x = 1", "var x = 2", "print(x)"))
err("e4_05_overload_different_params", 4, H + "def f(a: Int): Int = a\n\ndef f(a: String): String = a\n\n@main def run(): Unit =\n  print(1)\n")

# --- 5: argumenty ---
err("e5_01_too_few_args", 5, H + "def f(a: Int, b: Int): Int = a + b\n\n@main def run(): Unit =\n  val x = f(1)\n  print(x)\n")
err("e5_02_too_many_args", 5, H + "def f(a: Int): Int = a\n\n@main def run(): Unit =\n  val x = f(1, 2)\n  print(x)\n")
err("e5_03_wrong_arg_type_user", 5, H + "def f(a: Int): Int = a\n\n@main def run(): Unit =\n  val x = f(\"s\")\n  print(x)\n")
err("e5_04_main_with_parameter", 5, H + "@main def run(a: Int): Unit =\n  print(1)\n")
err("e5_05_builtin_wrong_count", 5, body('val s = subStr("abc", 1)', "print(s)"))
err("e5_06_print_no_args", 5, body("print()"))
err("e5_07_chr_string_arg", 5, body('val c = chr("a")', "print(c)"))
err("e5_08_toint_with_string", 5, body('val c = toInt("1")', "print(c)"))
err("e5_09_double_to_int_param", 5, H + "def f(a: Int): Int = a\n\n@main def run(): Unit =\n  val d = 1.5\n  val x = f(d)\n  print(x)\n")

# --- 6: typy ---
err("e6_01_main_returns_int", 6, H + "@main def run(): Int =\n  print(1)\n  0\n")
err("e6_02_string_plus_int", 6, body('val s = "a" + 1', "print(s)"))
err("e6_03_init_int_with_string", 6, body('val x: Int = "s"', "print(x)"))
err("e6_04_init_int_with_double", 6, body("val x: Int = 1.5", "print(x)"))
err("e6_05_assign_string_to_int_var", 6, body("var x = 1", 'x = "s"', "print(x)"))
err("e6_06_assign_double_to_int_var", 6, body("var x = 1", "x = 2.5", "print(x)"))
err("e6_07_condition_not_relational", 6, body("val x = 1", "if x then", "  print(1)", "else", "  ()"))
err("e6_08_store_boolean", 6, body("val b = 1 < 2", "print(1)"))
err("e6_09_unary_minus_string", 6, body('val s = -"a"', "print(s)"))
err("e6_10_recursion_without_return_type", 6, H + "def f(n: Int) =\n  if n > 0 then\n    val m = n - 1\n    f(m)\n  else\n    ()\n\n@main def run(): Unit =\n  f(3)\n")
err("e6_11_return_without_return_type", 6, H + "def f(n: Int) =\n  return n\n\n@main def run(): Unit =\n  val x = f(1)\n  print(x)\n")
err("e6_12_wrong_return_value_type", 6, H + "def f(): Int = \"s\"\n\n@main def run(): Unit =\n  val x = f()\n  print(x)\n")
err("e6_13_compare_string_with_int", 6, body('if "a" < 1 then', "  print(1)", "else", "  ()"))
err("e6_14_int_fn_ends_with_if_without_return", 6, H + "def f(x: Int): Int =\n  if x > 0 then\n    1\n  else\n    2\n\n@main def run(): Unit =\n  val y = f(1)\n  print(y)\n")
err("e6_15_multiply_strings", 6, body('val s = "a" * "b"', "print(s)"))
err("e6_16_return_type_double_into_int", 6, H + "def f(): Int =\n  val d = 1.5\n  return d\n\n@main def run(): Unit =\n  val x = f()\n  print(x)\n")
err("e6_17_equal_string_and_int", 6, body('if "1" == 1 then', "  print(1)", "else", "  ()"))
err("e6_18_assign_result_to_wrong_type", 6, H + "def f(): String = \"s\"\n\n@main def run(): Unit =\n  var x = 1\n  x = f()\n  print(x)\n")

# --- 7: zapis do nemodifikovatelne ---
err("e7_01_assign_to_parameter", 7, H + "def f(a: Int): Int =\n  a = 2\n  a\n\n@main def run(): Unit =\n  val x = f(1)\n  print(x)\n")
err("e7_02_assign_to_val_in_loop", 7, body("val a = 1", "var i = 0", "while i < 1 do", "  a = 5", "  i = i + 1", "print(a)"))

# --- 1: lexikalni uvnitr jinak platneho programu ---
err("e1_01_bad_escape", 1, body('print("a\\qb")'))
err("e1_02_tab_indent", 1, M + "\tprint(1)\n")

# =====================================================================
# C) BEHOVE CHYBY: preklad projde (0), interpret skonci s danym kodem.
#    Vystup pred chybou se musi vypsat.
# =====================================================================
rt("r40_01_substr_start_negative", 40, body('print("pred\\n")', 'val s = "abc"', "val st = -1", "val t = subStr(s, st, 2)", "print(t)"), "pred\n")
rt("r40_02_substr_end_too_big", 40, body('print("pred\\n")', 'val s = "abc"', "val t = subStr(s, 0, 4)", "print(t)"), "pred\n")
rt("r40_03_substr_start_gt_end", 40, body('print("pred\\n")', 'val s = "abc"', "val t = subStr(s, 2, 1)", "print(t)"), "pred\n")
rt("r40_04_substr_empty_string", 40, body('print("pred\\n")', 'val s = ""', "val t = subStr(s, 0, 0)", "print(t)"), "pred\n")
rt("r40_05_substr_start_eq_len", 40, body('print("pred\\n")', 'val s = "abc"', "val t = subStr(s, 3, 3)", "print(t)"), "pred\n")
rt("r57_01_int_div_zero_in_function", 57, H + "def div(a: Int, b: Int): Int = a / b\n\n@main def run(): Unit =\n  print(\"pred\\n\")\n  val r = div(1, 0)\n  print(r)\n", "pred\n")
rt("r57_02_double_div_zero", 57, body('print("pred\\n")', "val z = 0.0", "val r = 1.5 / z", "print(r)"), "pred\n")
rt("r58_01_chr_too_big", 58, body('print("pred\\n")', "val c = chr(200)", "print(c)"), "pred\n")
rt("r58_02_chr_negative", 58, body('print("pred\\n")', "val n = -1", "val c = chr(n)", "print(c)"), "pred\n")


# =====================================================================
# D) DALSI FUNKCNI PROGRAMY (vlna 2)
# =====================================================================

# kap. 4 readLine: cteni az do EOF (po EOF vraci ""), radek obsahuje LF
ok("61_readline_until_eof", body(
    "var line = readLine()", "var n = 0",
    'while line != "" do', "  print(line)", "  n = n + 1", "  line = readLine()",
    "print(n)", NL),
    "a\nbb\nccc\n3\n", inp="a\nbb\nccc\n")

# totez, posledni radek bez LF
ok("62_readline_last_line_without_lf", body(
    "var line = readLine()", "var n = 0",
    'while line != "" do', '  print("[")', "  print(line)", '  print("]")', "  n = n + 1", "  line = readLine()",
    "print(n)", NL),
    "[a\n][b]2\n", inp="a\nb")

# odstraneni koncoveho LF z readLine pomoci ord/subStr
ok("63_strip_newline", H +
   "def strip(s: String): String =\n  val n = strLength(s)\n  if n == 0 then\n    return s\n  else\n"
   "    val last = n - 1\n    val c = ord(s, last)\n    if c == 10 then\n      return subStr(s, 0, last)\n    else\n      return s\n\n"
   "@main def run(): Unit =\n  val a = readLine()\n  val b = strip(a)\n  print(\"[\")\n  print(b)\n  print(\"]\")\n"
   "  val c = readLine()\n  val d = strip(c)\n  print(\"[\")\n  print(d)\n  print(\"]\")\n  print(\"\\n\")\n",
   "[abc][xy]\n", inp="abc\nxy")

# pocitani znaku pres ord
ok("64_count_char", H +
   "def count(s: String, code: Int): Int =\n  var i = 0\n  var n = 0\n  val len = strLength(s)\n  while i < len do\n"
   "    val c = ord(s, i)\n    if c == code then\n      n = n + 1\n    else\n      ()\n    i = i + 1\n  n\n\n"
   "@main def run(): Unit =\n  val r = count(\"banana\", 97)\n  print(r)\n  val z = count(\"\", 97)\n  print(z)\n  print(\"\\n\")\n",
   "30\n")

# kap. 3: unarni minus nad Double, porovnani Double s Int
ok("65_double_negation_compare", body(
    "val a = -0.5",
    "if a < 0 then", '  print("neg ")', "else", '  print("pos ")',
    "val b = -a",
    "if b > 0 then", '  print("pos ")', "else", '  print("neg ")',
    "if b == 0.5 then", '  print("eq")', "else", '  print("ne")',
    NL),
    "neg pos eq\n")

# kap. 3: deleni Int/Int celociselne, s Double desetinne
ok("66_int_vs_double_division", body(
    "val i = 7 / 2", "print(i)", NL,
    "val a = 7 / 2.0", "val sa = toStr(a)", "print(sa)", NL,
    "val b = 7.0 / 2", "val sb = toStr(b)", "print(sb)", NL,
    "val c = -7 / 2.0", "val sc = toStr(c)", "print(sc)", NL),
    "3\n3.50\n3.50\n-3.50\n")

# kap. 4 toStr: dalsi hodnoty Double (%.2f)
ok("67_tostr_double_more", body(
    "val a = 2.5", "val sa = toStr(a)", "print(sa)", NL,
    "val b = 0.1", "val sb = toStr(b)", "print(sb)", NL,
    "val c = -3.999", "val sc = toStr(c)", "print(sc)", NL,
    "val d = 1000.5", "val sd = toStr(d)", "print(sd)", NL),
    "2.50\n0.10\n-4.00\n1000.50\n")

# rekurze: mocnina
ok("68_power_recursive", H +
   "def pow(b: Int, e: Int): Int =\n  if e == 0 then\n    return 1\n  else\n    val e1 = e - 1\n    val r = pow(b, e1)\n    return r * b\n\n"
   "@main def run(): Unit =\n  val r = pow(2, 10)\n  print(r)\n  print(\" \")\n  val s = pow(3, 0)\n  print(s)\n  print(\"\\n\")\n",
   "1024 1\n")

# kap. 2.2: prekryti parametru v podbloku
ok("69_shadow_parameter", H +
   "def f(x: Int): Int =\n  if x > 0 then\n    val x = 100\n    return x\n  else\n    return x\n\n"
   "@main def run(): Unit =\n  val a = f(1)\n  print(a)\n  print(\" \")\n  val b = f(0)\n  print(b)\n  print(\"\\n\")\n",
   "100 0\n")

# kap. 2.2: stejne jmeno nejdriv v podbloku, potom ve vnejsim bloku
ok("70_inner_then_outer_same_name", body(
    "if 1 < 2 then", "  val k = 1", "  print(k)", "else", "  ()",
    "val k = 2", "print(k)", NL),
    "12\n")

# cyklus s retezcovou podminkou
ok("71_while_string_condition", body(
    'var s = ""', 'while s != "aaaa" do', '  s = s + "a"', "print(s)", NL),
    "aaaa\n")

# retezec volani funkci
ok("72_call_chain", H +
   "def a(x: Int): Int =\n  val y = b(x)\n  y + 1\n\n"
   "def b(x: Int): Int =\n  val y = c(x)\n  y * 2\n\n"
   "def c(x: Int): Int = x + 10\n\n"
   "@main def run(): Unit =\n  val r = a(5)\n  print(r)\n  print(\"\\n\")\n",
   "31\n")

# rekurze nad retezci
ok("73_repeat_string_recursive", H +
   "def repeat(s: String, n: Int): String =\n  if n == 0 then\n    return \"\"\n  else\n    val m = n - 1\n    val r = repeat(s, m)\n    return r + s\n\n"
   "@main def run(): Unit =\n  val r = repeat(\"ab\", 3)\n  print(r)\n  print(\"|\")\n  val e = repeat(\"x\", 0)\n  print(e)\n  print(\"|\\n\")\n",
   "ababab||\n")

# algoritmus: Collatzova posloupnost (pocet kroku pro 27 = 111)
ok("74_collatz", body(
    "var n = readInt()", "var steps = 0",
    "while n != 1 do",
    "  val half = n / 2",
    "  if half * 2 == n then",
    "    n = half",
    "  else",
    "    n = 3 * n + 1",
    "  steps = steps + 1",
    "print(steps)", NL),
    "111\n", inp="27\n")

# algoritmus: FizzBuzz 1..15
ok("75_fizzbuzz", body(
    "var i = 1",
    "while i <= 15 do",
    "  val m3 = i - (i / 3) * 3",
    "  val m5 = i - (i / 5) * 5",
    "  if m3 == 0 then",
    "    if m5 == 0 then",
    '      print("FizzBuzz")',
    "    else",
    '      print("Fizz")',
    "  else",
    "    if m5 == 0 then",
    '      print("Buzz")',
    "    else",
    "      print(i)",
    "  " + NL,
    "  i = i + 1"),
    "1\n2\nFizz\n4\nBuzz\nFizz\n7\n8\nFizz\nBuzz\n11\nFizz\n13\n14\nFizzBuzz\n")

# algoritmus: ciferny soucet
ok("76_digit_sum", body(
    "var n = readInt()", "var sum = 0",
    "while n > 0 do", "  val q = n / 10", "  sum = sum + (n - q * 10)", "  n = q",
    "print(sum)", NL),
    "35\n", inp="98765\n")

# IEEE 754: 0.1 + 0.2 != 0.3
ok("77_double_precision_compare", body(
    "val a = 0.1 + 0.2",
    "if a == 0.3 then", '  print("eq")', "else", '  print("ne")', NL),
    "ne\n")

# celociselna aritmetika v rozsahu 32 bitu
ok("78_large_int", body(
    "val a = 46340", "val b = a * a", "print(b)", NL,
    "val c = 1_000_000 * 2_000", "print(c)", NL),
    "2147395600\n2000000000\n")

# zbytek pro zaporna cisla (deleni k nule)
ok("79_negative_remainder", body(
    "val a = -7", "val q = a / 2", "val r = a - q * 2", "print(q)", 'print(" ")', "print(r)", NL),
    "-3 -1\n")

# odvozeny typ Double u jednoradkove funkce
ok("80_inferred_double_function", H +
   "def avg(a: Int, b: Int) = (a + b) / 2.0\n\n"
   "@main def run(): Unit =\n  val r = avg(3, 4)\n  val s = toStr(r)\n  print(s)\n  print(\"\\n\")\n",
   "3.50\n")

# prevod do dvojkove soustavy
ok("81_to_binary", H +
   "def bin(x: Int): String =\n  var n = x\n  var s = \"\"\n  while n > 0 do\n    val q = n / 2\n    val d = n - q * 2\n"
   "    val ds = toStr(d)\n    s = ds + s\n    n = q\n  s\n\n"
   "@main def run(): Unit =\n  val a = bin(10)\n  print(a)\n  print(\" \")\n  val b = bin(255)\n  print(b)\n  print(\"\\n\")\n",
   "1010 11111111\n")

# prirazeni do vnejsi var z podbloku
ok("82_assign_outer_var_from_subblock", body(
    "var total = 0", "var i = 0",
    "while i < 4 do",
    "  if i > 1 then", "    total = total + 10", "  else", "    total = total + 1",
    "  i = i + 1",
    "print(total)", NL),
    "22\n")

# return z vnoreneho while uvnitr if
ok("83_return_from_nested_loops", H +
   "def find(target: Int): Int =\n  var i = 1\n  while i < 10 do\n    var j = 1\n    while j < 10 do\n"
   "      if i * j == target then\n        return i * 10 + j\n      else\n        ()\n      j = j + 1\n    i = i + 1\n  return 0\n\n"
   "@main def run(): Unit =\n  val a = find(12)\n  print(a)\n  print(\" \")\n  val b = find(97)\n  print(b)\n  print(\"\\n\")\n",
   "26 0\n")

# strednik uvnitr bloku
ok("84_semicolons_in_block", body(
    "val a = 1", "val b = 2",
    "if a < b then", "  print(a); print(b)", "else", "  print(b); print(a)", NL),
    "12\n")

# escape \n v retezci vs chr(10)
ok("85_escape_vs_chr", body(
    "val nl = chr(10)",
    'if "\\n" == nl then', '  print("same")', "else", '  print("diff")', NL),
    "same\n")

# Unit funkce jako posledni prikaz main, vystup ve funkci
ok("86_main_ends_with_unit_call", H +
   "def hello(name: String): Unit =\n  print(\"Ahoj \")\n  print(name)\n  print(\"\\n\")\n\n"
   "@main def run(): Unit =\n  val n = \"svete\"\n  hello(n)\n",
   "Ahoj svete\n")

# kap. 1.1: viceradkovy retezec s uvozovkami a escape doslova
ok("87_multiline_string_quotes", M +
   '  val s = """"x" \\t \\\\"""\n  print(s)\n  print("\\n")\n',
   '"x" \\t \\\\\n')

# funkce volana mnohokrat v cyklu (ramce, rekurze bez preteceni)
ok("88_call_in_loop", H +
   "def sq(x: Int): Int = x * x\n\n"
   "@main def run(): Unit =\n  var i = 0\n  var sum = 0\n  while i < 100 do\n    val s = sq(i)\n    sum = sum + s\n    i = i + 1\n  print(sum)\n  print(\"\\n\")\n",
   "328350\n")

# =====================================================================
# E) DALSI CHYBY PRI PREKLADU (vlna 2)
# =====================================================================
err("e1_03_unterminated_string", 1, body('print("abc)'))
err("e1_04_leading_zero", 1, body("val x = 007", "print(x)"))
err("e1_05_at_main_suffix", 1, H + "@mainx def run(): Unit =\n  print(1)\n")

err("e2_15_keyword_as_identifier", 2, body("val val = 1", "print(1)"))
err("e2_16_wrong_prolog", 2, "import ifj25.*\n\n@main def run(): Unit =\n  print(1)\n")
err("e2_17_function_before_prolog", 2, "def f(): Int = 1\n\n" + M + "  print(1)\n")
err("e2_18_if_body_same_line", 2, body("val x = 1", "if x > 0 then print(1)", "else", "  print(2)"))
err("e2_19_two_statements_no_semicolon", 2, body("print(1) print(2)"))
err("e2_20_missing_type_after_colon", 2, body("val x: = 1", "print(x)"))
err("e2_21_missing_colon_before_return_type", 2, H + "def f() Int = 1\n\n@main def run(): Unit =\n  print(1)\n")
err("e2_22_assignment_as_expression", 2, body("var x = 1", "val y = x = 2", "print(y)"))
err("e2_23_empty_while_body", 2, body("var x = 1", "while x > 0 do", "print(x)"))
err("e2_24_function_missing_assign", 2, H + "def f(): Int\n  1\n\n@main def run(): Unit =\n  print(1)\n")

err("e3_07_own_initializer", 3, body("val x = x + 1", "print(x)"))
err("e3_08_undefined_in_one_line_function", 3, H + "def f(): Int = g()\n\n@main def run(): Unit =\n  val x = f()\n  print(x)\n")
err("e3_09_undefined_in_condition", 3, body("if y > 0 then", "  print(1)", "else", "  ()"))

err("e4_06_duplicate_parameters", 4, H + "def f(a: Int, a: Int): Int = a\n\n@main def run(): Unit =\n  print(1)\n")
err("e4_07_val_then_var_same_name", 4, body("val x = 1", "var x = 2", "print(x)"))

err("e5_10_readint_with_arg", 5, body("val x = readInt(1)", "print(x)"))
err("e5_11_ord_one_arg", 5, body('val x = ord("a")', "print(x)"))
err("e5_12_strlength_double", 5, body("val x = strLength(1.5)", "print(x)"))
err("e5_13_unit_param_given_int", 5, H + "def f(u: Unit): Unit = print(u)\n\n@main def run(): Unit =\n  f(1)\n")
err("e5_14_tostr_no_args", 5, body("val s = toStr()", "print(s)"))

err("e6_19_unit_arithmetic", 6, body("val u = ()", "val y = u + 1", "print(y)"))
err("e6_20_while_string_condition", 6, body('while "a" do', '  print(1)'))
err("e6_21_compare_units_lt", 6, body("if () < () then", "  print(1)", "else", "  ()"))
err("e6_22_compare_string_double", 6, body('if "a" < 1.5 then', "  print(1)", "else", "  ()"))
err("e6_23_one_line_string_fn_returns_int", 6, H + "def f(): String = 1\n\n@main def run(): Unit =\n  val x = f()\n  print(x)\n")
err("e6_24_string_init_with_unit", 6, body("val x: String = ()", "print(x)"))
err("e6_25_unit_result_into_int", 6, H + "def f(): Unit = print(1)\n\n@main def run(): Unit =\n  val x: Int = f()\n  print(x)\n")
err("e6_26_inferred_fn_ends_with_if_non_unit", 6, H + "def f(x: Int) =\n  if x > 0 then\n    1\n  else\n    2\n\n@main def run(): Unit =\n  val y = f(1)\n  print(y)\n")
err("e6_27_assign_string_to_double_var", 6, body("var d = 1.5", 'd = "s"', "print(d)"))

err("e7_03_assign_val_in_nested_if", 7, body("val a = 1", "if a > 0 then", "  if a < 5 then", "    a = 3", "  else", "    ()", "else", "  ()", "print(a)"))
err("e7_04_assign_param_in_loop", 7, H + "def f(n: Int): Int =\n  while n > 0 do\n    n = n - 1\n  n\n\n@main def run(): Unit =\n  val x = f(3)\n  print(x)\n")

# =====================================================================
# F) DALSI BEHOVE CHYBY (vlna 2)
# =====================================================================
rt("r40_06_substr_from_input", 40, body('val s = "hello"', "val a = readInt()", "val b = readInt()",
   'print("pred\\n")', "val t = subStr(s, a, b)", "print(t)"), "pred\n", inp="2\n10\n")
rt("r57_03_div_by_zero_in_loop", 57, body("var i = 2", "while i >= 0 do", "  val r = 10 / i", "  print(r)", '  print(" ")', "  i = i - 1"),
   "5 10 ")
rt("r58_03_chr_128", 58, body('print("pred\\n")', "val c = chr(128)", "print(c)"), "pred\n")


# =====================================================================
# G) FUNKCNI PROGRAMY (vlna 3)
# =====================================================================

# razeni cifer (counting sort pres ord/chr); znak LF z readLine se ignoruje
ok("89_sort_digits", body(
    "val s = readLine()", "val n = strLength(s)", 'var r = ""', "var d = 48",
    "while d <= 57 do",
    "  var i = 0",
    "  while i < n do",
    "    val c = ord(s, i)",
    "    if c == d then",
    "      val ch = chr(c)",
    "      r = r + ch",
    "    else",
    "      ()",
    "    i = i + 1",
    "  d = d + 1",
    "print(r)", NL),
    "1123345569\n", inp="3141592653\n")

# palindrom; volani funkce nesmi byt ve vyrazu -> pomocna promenna
ok("90_palindrome", H +
   "def isPal(s: String): Int =\n  val n = strLength(s)\n  var i = 0\n  var j = n - 1\n  while i < j do\n"
   "    val a = ord(s, i)\n    val b = ord(s, j)\n    if a != b then\n      return 0\n    else\n      ()\n"
   "    i = i + 1\n    j = j - 1\n  return 1\n\n"
   "@main def run(): Unit =\n  val a = isPal(\"abba\")\n  print(a)\n  val b = isPal(\"abc\")\n  print(b)\n"
   "  val c = isPal(\"\")\n  print(c)\n  val d = isPal(\"a\")\n  print(d)\n  print(\"\\n\")\n",
   "1011\n")

# lexikograficke minimum radku vstupu
ok("91_min_line", body(
    "var best = readLine()", "var line = readLine()",
    'while line != "" do',
    "  if line < best then", "    best = line", "  else", "    ()",
    "  line = readLine()",
    "print(best)"),
    "apple\n", inp="pear\napple\nzebra\n")

# soucet cisel do nuly
ok("92_sum_until_zero", body(
    "var sum = 0", "var x = readInt()",
    "while x != 0 do", "  sum = sum + x", "  x = readInt()",
    "print(sum)", NL),
    "12\n", inp="5\n10\n-3\n0\n99\n")

# readInt po EOF vraci 0
ok("93_readint_after_eof", body(
    "val a = readInt()", "val b = readInt()", "print(a)", 'print(" ")', "print(b)", NL),
    "7 0\n", inp="7\n")

# Ackermannova funkce A(2, 3) = 9
ok("94_ackermann", H +
   "def ack(m: Int, n: Int): Int =\n  if m == 0 then\n    return n + 1\n  else\n"
   "    if n == 0 then\n      val m1 = m - 1\n      return ack(m1, 1)\n    else\n"
   "      val m1 = m - 1\n      val n1 = n - 1\n      val inner = ack(m, n1)\n      return ack(m1, inner)\n\n"
   "@main def run(): Unit =\n  val r = ack(2, 3)\n  print(r)\n  print(\"\\n\")\n",
   "9\n")

# Hanojske veze, rekurzivni Unit funkce s holym return
ok("95_hanoi", H +
   "def hanoi(n: Int, src: Int, dst: Int, tmp: Int): Unit =\n  if n == 0 then\n    return\n  else\n"
   "    val n1 = n - 1\n    hanoi(n1, src, tmp, dst)\n    print(src)\n    print(\"->\")\n    print(dst)\n    print(\" \")\n"
   "    hanoi(n1, tmp, dst, src)\n\n"
   "@main def run(): Unit =\n  hanoi(3, 1, 3, 2)\n  print(\"\\n\")\n",
   "1->3 1->2 3->2 1->3 2->1 2->3 1->3 \n")

# Eukliduv algoritmus se zbytkem pres celociselne deleni
ok("96_gcd_euclid", H +
   "def gcd(a: Int, b: Int): Int =\n  if b == 0 then\n    return a\n  else\n"
   "    val q = a / b\n    val r = a - q * b\n    return gcd(b, r)\n\n"
   "@main def run(): Unit =\n  val x = gcd(1071, 462)\n  print(x)\n  print(\" \")\n  val y = gcd(17, 0)\n  print(y)\n  print(\"\\n\")\n",
   "21 17\n")

# pocet prvocisel mensich nez 100
ok("97_count_primes", H +
   "def isPrime(n: Int): Int =\n  if n < 2 then\n    return 0\n  else\n    ()\n  var d = 2\n  while d * d <= n do\n"
   "    val q = n / d\n    if q * d == n then\n      return 0\n    else\n      ()\n    d = d + 1\n  return 1\n\n"
   "@main def run(): Unit =\n  var n = 0\n  var count = 0\n  while n < 100 do\n    val p = isPrime(n)\n"
   "    count = count + p\n    n = n + 1\n  print(count)\n  print(\"\\n\")\n",
   "25\n")

# trojuhelnik z hvezdicek
ok("98_triangle", body(
    "var i = 1",
    "while i <= 4 do",
    "  var j = 0",
    "  while j < i do", '    print("*")', "    j = j + 1",
    "  " + NL,
    "  i = i + 1"),
    "*\n**\n***\n****\n")

# Caesarova sifra s preteceni z..a
ok("99_caesar", body(
    'val s = "xyz abc"', "val n = strLength(s)", "var i = 0", 'var r = ""',
    "while i < n do",
    "  var c = ord(s, i)",
    "  if c >= 97 then",
    "    c = c + 3",
    "    if c > 122 then", "      c = c - 26", "    else", "      ()",
    "  else",
    "    ()",
    "  val ch = chr(c)",
    "  r = r + ch",
    "  i = i + 1",
    "print(r)", NL),
    "abc def\n")

# prevod na velka pismena
ok("100_to_upper", H +
   "def upper(s: String): String =\n  val n = strLength(s)\n  var i = 0\n  var r = \"\"\n  while i < n do\n"
   "    var c = ord(s, i)\n    if c >= 97 then\n      if c <= 122 then\n        c = c - 32\n      else\n        ()\n    else\n      ()\n"
   "    val ch = chr(c)\n    r = r + ch\n    i = i + 1\n  r\n\n"
   "@main def run(): Unit =\n  val u = upper(\"Hello, World!\")\n  print(u)\n  print(\"\\n\")\n",
   "HELLO, WORLD!\n")

# pocet slov oddelenych mezerami
ok("101_count_words", body(
    'val s = "  the quick  brown fox "', "val n = strLength(s)",
    "var i = 0", "var words = 0", "var inWord = 0",
    "while i < n do",
    "  val c = ord(s, i)",
    "  if c == 32 then", "    inWord = 0",
    "  else",
    "    if inWord == 0 then", "      words = words + 1", "      inWord = 1", "    else", "      ()",
    "  i = i + 1",
    "print(words)", NL),
    "4\n")

# celociselna odmocnina
ok("102_isqrt", H +
   "def isqrt(n: Int): Int =\n  var k = 0\n  while (k + 1) * (k + 1) <= n do\n    k = k + 1\n  k\n\n"
   "@main def run(): Unit =\n  val a = isqrt(1000000)\n  print(a)\n  print(\" \")\n  val b = isqrt(99)\n  print(b)\n  print(\" \")\n"
   "  val c = isqrt(0)\n  print(c)\n  print(\"\\n\")\n",
   "1000 9 0\n")

# iterativni Fibonacci F(40)
ok("103_fibonacci_iterative", body(
    "var a = 0", "var b = 1", "var i = 0",
    "while i < 40 do", "  val t = a + b", "  a = b", "  b = t", "  i = i + 1",
    "print(a)", NL),
    "102334155\n")

# scitani Double v cyklu
ok("104_double_sum_loop", body(
    "var x = 0.0", "var y = 0.0", "var i = 0",
    "while i < 10 do", "  x = x + 0.1", "  y = y + 0.5", "  i = i + 1",
    "if x == 1 then", '  print("eq ")', "else", '  print("ne ")',
    "if y == 5 then", '  print("eq ")', "else", '  print("ne ")',
    "print(y)", NL),
    "ne eq 0x1.4p+2\n")

# strLength s escape sekvencemi a viceradkovym retezcem
ok("105_strlength_escapes", body(
    'val a = strLength("a\\tb\\n")', "print(a)",
    'val b = strLength("\\\\\\"")', "print(b)",
    'val c = strLength("""a\\nb""")', "print(c)", NL),
    "424\n")

# ord escape sekvenci
ok("106_ord_escapes", body(
    'val a = ord("\\t", 0)', "print(a)", 'print(" ")',
    'val b = ord("\\\\", 0)', "print(b)", 'print(" ")',
    'val c = ord("\\"", 0)', "print(c)", 'print(" ")',
    'val d = ord("\\n", 0)', "print(d)", NL),
    "9 92 34 10\n")

# prazdny viceradkovy retezec
ok("107_empty_multiline_string", body(
    'val s = """"""', "val n = strLength(s)", "print(n)", NL),
    "0\n")

# podminka cyklu s vyrazem na obou stranach
ok("108_while_expression_condition", body(
    "var i = 0", "while i * i < 50 do", "  print(i)", "  i = i + 1",
    'print(" ")', "print(i)", NL),
    "01234567 8\n")

# funkce s peti parametry, poradi argumentu
ok("109_five_params", H +
   "def f(a: Int, b: Int, c: Int, d: Int, e: Int): Int =\n  a * 10000 + b * 1000 + c * 100 + d * 10 + e\n\n"
   "@main def run(): Unit =\n  val r = f(1, 2, 3, 4, 5)\n  print(r)\n  print(\"\\n\")\n",
   "12345\n")

# jednoradkove funkce volajici vestavene funkce
ok("110_one_line_builtin_wrappers", H +
   "def len(s: String): Int = strLength(s)\n\ndef letter(c: Int): String = chr(c)\n\n"
   "@main def run(): Unit =\n  val a = len(\"abcd\")\n  print(a)\n  val b = letter(66)\n  print(b)\n  print(\"\\n\")\n",
   "4B\n")

# kap. 2.3 pravidlo 4: return volani v Unit funkci - volani se provede, hodnota zahodi
ok("111_unit_return_call_discarded", H +
   "def g(): Int =\n  print(\"g\")\n  return 5\n\n"
   "def f(): Unit =\n  return g()\n\n"
   "@main def run(): Unit =\n  val u = f()\n  print(u)\n  print(\"\\n\")\n",
   "g()\n")

# holy return v main ukonci program
ok("112_early_return_in_main", body(
    'print("a\\n")', "if 1 < 2 then", "  return", "else", "  ()", 'print("b\\n")'),
    "a\n")

# odvozeny typ Unit
ok("113_inferred_unit_function", H +
   "def p() = print(\"x\")\n\n"
   "@main def run(): Unit =\n  val u = p()\n  print(u)\n  print(\"\\n\")\n",
   "x()\n")

# rozsireni Int -> Double v navratove hodnote a argumentu
ok("114_return_widening_double", H +
   "def f(): Double = 3\n\ndef g(x: Double): Double = x\n\n"
   "@main def run(): Unit =\n  val a = f()\n  print(a)\n  print(\" \")\n  val b = g(2)\n  print(b)\n  print(\"\\n\")\n",
   "0x1.8p+1 0x1p+1\n")

# porovnani promennych Int a Double
ok("115_compare_int_double_vars", body(
    "val i = 3", "val d = 2.5",
    "if i > d then", '  print("t")', "else", '  print("f")',
    "if d < i then", '  print("t")', "else", '  print("f")',
    "if i != d then", '  print("t")', "else", '  print("f")',
    NL),
    "ttt\n")

# porovnani dvou hodnot Unit
ok("116_unit_equality", body(
    "val u = ()",
    "if u == () then", '  print("eq")', "else", '  print("ne")', NL),
    "eq\n")

# hluboko vnorene zavorky
ok("117_deep_parens", body(
    "val a = ((((1 + 2) * 3) - 4) / 5)", "print(a)", 'print(" ")',
    "val b = ((-(3)))", "print(b)", NL),
    "1 -3\n")

# unarni minus nad Double v zavorkach
ok("118_unary_minus_double_paren", body(
    "val x = -(1.5 * 2)", "print(x)", NL),
    "-0x1.8p+1\n")

# priorita aritmetiky pred relacnimi operatory
ok("119_relational_vs_arith", body(
    "if 1 + 2 * 3 == 7 then", '  print("ok")', "else", '  print("no")',
    "if 10 - 2 > 3 * 2 then", '  print("ok")', "else", '  print("no")',
    NL),
    "okok\n")

# znaky, ktere IFJcode26 musi escapovat (# \\ mezera)
ok("120_special_chars_output", body(
    'print("a#b\\\\c d\\n")'),
    "a#b\\c d\n")

# chr znaku #, \\ a mezery
ok("121_chr_special", body(
    "val h = chr(35)", "val b = chr(92)", "val sp = chr(32)",
    'val s1 = "[" + h', "val s2 = s1 + b", "val s3 = s2 + sp", 'val s4 = s3 + "]"',
    "print(s4)", NL),
    "[#\\ ]\n")

# dlouhy retezec
ok("122_long_string", body(
    'var s = ""', "var i = 0",
    "while i < 1000 do", '  s = s + "x"', "  i = i + 1",
    "val n = strLength(s)", "print(n)", NL),
    "1000\n")

# znaky retezce oddelene pomlckou
ok("123_chars_separated", body(
    'val s = "abc"', "val n = strLength(s)", "var i = 0",
    "while i < n do", "  val j = i + 1", "  val c = subStr(s, i, j)", "  print(c)", '  print("-")', "  i = j",
    NL),
    "a-b-c-\n")

# chr/ord tam a zpet pro tisknutelne znaky
ok("124_chr_ord_roundtrip", body(
    "var i = 32", "var sum = 0",
    "while i <= 126 do", "  val c = chr(i)", "  val o = ord(c, 0)", "  sum = sum + o", "  i = i + 1",
    "print(sum)", NL),
    "7505\n")

# vzajemna rekurze tri funkci
ok("125_three_way_recursion", H +
   "def a(n: Int): Int =\n  if n == 0 then\n    return 1\n  else\n    val m = n - 1\n    return b(m)\n\n"
   "def b(n: Int): Int =\n  if n == 0 then\n    return 2\n  else\n    val m = n - 1\n    return c(m)\n\n"
   "def c(n: Int): Int =\n  if n == 0 then\n    return 3\n  else\n    val m = n - 1\n    return a(m)\n\n"
   "@main def run(): Unit =\n  val x = a(7)\n  print(x)\n  val y = a(9)\n  print(y)\n  print(\"\\n\")\n",
   "21\n")

# funkce pred i za main
ok("126_functions_around_main", H +
   "def first(): Int = 1\n\n@main def run(): Unit =\n  val a = first()\n  print(a)\n  val b = last()\n  print(b)\n  print(\"\\n\")\n\n"
   "def last(): Int = 2\n",
   "12\n")

# hodne lokalnich promennych
ok("127_many_locals", M + "".join(f"  val v{i} = {i}\n" for i in range(30))
   + "  val s = " + " + ".join(f"v{i}" for i in range(30)) + "\n  print(s)\n  print(\"\\n\")\n",
   "435\n")

# nova val v kazde iteraci cyklu
ok("128_val_in_loop_body", body(
    "var i = 0",
    "while i < 3 do", "  val t = i * 10", "  print(t)", '  print(" ")', "  i = i + 1",
    NL),
    "0 10 20 \n")

# rozlisovani velikosti pismen v identifikatorech
ok("129_case_sensitive_names", H +
   "def f(): String = \"f\"\n\ndef F(): String = \"F\"\n\n"
   "@main def run(): Unit =\n  val a = 1\n  val A = 2\n  print(a)\n  print(A)\n"
   "  val x = f()\n  print(x)\n  val y = F()\n  print(y)\n  print(\"\\n\")\n",
   "12fF\n")

# identifikatory podobne klicovym slovum
ok("130_keyword_like_identifiers", body(
    "val iff = 1", "val Int2 = 2", "val then_ = 3", "val whileX = 4", "val _x = 5",
    "print(iff)", "print(Int2)", "print(then_)", "print(whileX)", "print(_x)", NL),
    "12345\n")

# ruzne zapisy ciselnych literalu
ok("131_numeric_literal_forms", body(
    "val a = 1_000", "print(a)", 'print(" ")',
    "val b = 1e3", "val bi = toInt(b)", "print(bi)", 'print(" ")',
    "val c = 2.5e-1", "print(c)", 'print(" ")',
    "val d = 1.5d", "print(d)", 'print(" ")',
    "val e = 1_0.2_5", "print(e)", 'print(" ")',
    "val f = 1E1", "val fi = toInt(f)", "print(fi)", NL),
    "1000 1000 0x1p-2 0x1.8p+0 0x1.48p+3 10\n")

# operace s prazdnym retezcem
ok("132_empty_string_ops", body(
    'val e = ""', "val ee = e + e", "val n = strLength(ee)", "print(n)",
    'if e == "" then', '  print("t")', "else", '  print("f")',
    'val a = "a" + e',
    'if a == "a" then', '  print("t")', "else", '  print("f")',
    NL),
    "0tt\n")

# porovnani retezcu se spolecnou predponou
ok("133_string_prefix_compare", body(
    'if "abc" < "abcd" then', '  print("t")', "else", '  print("f")',
    'if "abcd" > "abc" then', '  print("t")', "else", '  print("f")',
    'if "abc" >= "abd" then', '  print("t")', "else", '  print("f")',
    NL),
    "ttf\n")

# cyklus s Double pocitadlem
ok("134_double_counter_loop", body(
    "var x = 1.0", "var steps = 0",
    "while x > 0.1 do", "  x = x / 2", "  steps = steps + 1",
    "print(steps)", 'print(" ")', "print(x)", NL),
    "4 0x1p-4\n")

# max/min s return v obou vetvich
ok("135_min_max", H +
   "def max(a: Int, b: Int): Int =\n  if a > b then\n    return a\n  else\n    return b\n\n"
   "def min(a: Int, b: Int): Int =\n  if a < b then\n    return a\n  else\n    return b\n\n"
   "@main def run(): Unit =\n  val x = max(3, 7)\n  print(x)\n  print(\" \")\n  val y = min(3, 7)\n  print(y)\n  print(\"\\n\")\n",
   "7 3\n")

# absolutni hodnota; zaporny argument pres promennou (argument musi byt term)
ok("136_abs", H +
   "def abs(x: Int): Int =\n  if x < 0 then\n    return -x\n  else\n    return x\n\n"
   "@main def run(): Unit =\n  val m = -5\n  val a = abs(m)\n  print(a)\n  print(\" \")\n  val b = abs(3)\n  print(b)\n"
   "  print(\" \")\n  val c = abs(0)\n  print(c)\n  print(\"\\n\")\n",
   "5 3 0\n")

# vnorene if, vsechny vetve konci return
ok("137_sign", H +
   "def sign(x: Int): Int =\n  if x < 0 then\n    return -1\n  else\n    if x == 0 then\n      return 0\n    else\n      return 1\n\n"
   "@main def run(): Unit =\n  val a = -9\n  val s1 = sign(a)\n  print(s1)\n  print(\" \")\n  val s2 = sign(0)\n  print(s2)\n"
   "  print(\" \")\n  val s3 = sign(4)\n  print(s3)\n  print(\"\\n\")\n",
   "-1 0 1\n")

# kap. 2.3 pravidlo 3: bez typu, if s vetvemi typu Unit -> odvodi se Unit
ok("138_inferred_unit_if_function", H +
   "def show(x: Int) =\n  if x > 0 then\n    print(\"+\")\n  else\n    print(\"-\")\n\n"
   "@main def run(): Unit =\n  show(1)\n  val m = -1\n  show(m)\n  print(\"\\n\")\n",
   "+-\n")

# kap. 2.3 pravidlo 3+4: explicitni Unit, vetve konci Int vyrazem -> zahodi se
ok("139_explicit_unit_if_discards", H +
   "def f(x: Int): Unit =\n  if x > 0 then\n    print(\"p\")\n    1\n  else\n    print(\"n\")\n    2\n\n"
   "@main def run(): Unit =\n  val a = f(1)\n  print(a)\n  val b = f(0)\n  print(b)\n  print(\"\\n\")\n",
   "p()n()\n")

# readDouble: ruzne formaty, neplatny vstup -> 0
ok("140_readdouble_formats", body(
    *[x for i in range(4) for x in (f"val d{i} = readDouble()", f"print(d{i})", 'print(" ")')], NL),
    "0x1.f4p+9 -0x1p-2 0x1p-1 0x0p+0 \n", inp="1e3\n-0.25\n.5\nabc\n")

# readLine s prazdnym radkem uprostred
ok("141_readline_empty_line", body(
    *[x for i in range(3) for x in (f"val l{i} = readLine()", 'print("[")', f"print(l{i})", 'print("]")')]),
    "[a\n][\n][b\n]", inp="a\n\nb\n")

# print hodnot ruznych typu
ok("142_print_mixed_types", body(
    "val i = 1", "val d = 2.5", 'val s = "x"', "val u = ()",
    "print(i)", 'print(" ")', "print(d)", 'print(" ")', "print(s)", 'print(" ")', "print(u)", NL),
    "1 0x1.4p+1 x ()\n")

# vice prikazu na jednom radku
ok("143_statements_one_line", body(
    "var i = 0; var s = 0; s = s + 5; i = i + 1; print(s); print(i)", NL),
    "51\n")

# kap. 1.1: vnorene blokove komentare, viceradkovy komentar jako konec radku
ok("144_comments_between_statements", M +
   "  val a = 1 /* komentar\n    pres dva radky */\n  /* /* vnoreny */ */ val b = 2\n  print(a); print(b) // konec\n  print(\"\\n\")\n",
   "12\n")

# argumenty pres vice radku s komentari
ok("145_args_multiline_comments", H +
   "def add(a: Int, b: Int): Int = a + b\n\n"
   "@main def run(): Unit =\n  val r = add(\n    1, // prvni\n    2  /* druhy */\n    )\n  print(r)\n  print(\"\\n\")\n",
   "3\n")

# vyraz v zavorkach pres vice radku
ok("146_paren_expr_multiline", M +
   "  val x = (1 +\n      2) * 3\n  print(x)\n  print(\"\\n\")\n",
   "9\n")

# podminka v zavorkach pres vice radku
ok("147_condition_multiline", M +
   "  val a = 1\n  val b = 2\n  if (a <\n      b) then\n    print(\"t\")\n  else\n    print(\"f\")\n  print(\"\\n\")\n",
   "t\n")

# opakovane prirazeni vysledku volani
ok("148_reassign_with_calls", H +
   "def dbl(x: Int): Int = x * 2\n\n"
   "@main def run(): Unit =\n  var x = 1\n  x = dbl(x)\n  x = dbl(x)\n  x = dbl(x)\n  print(x)\n  print(\"\\n\")\n",
   "8\n")

# while uvnitr if uvnitr while
ok("149_nested_control", body(
    "var i = 0", "var total = 0",
    "while i < 4 do",
    "  if i == 2 then",
    "    var j = 0",
    "    while j < 3 do", "      total = total + 100", "      j = j + 1",
    "  else",
    "    total = total + 1",
    "  i = i + 1",
    "print(total)", NL),
    "303\n")

# =====================================================================
# H) CHYBY PRI PREKLADU (vlna 3)
# =====================================================================
err("e1_06_unterminated_block_comment", 1, body("print(1)", "/* neukonceny"))
err("e1_07_newline_in_string", 1, M + '  print("ab\ncd")\n')
err("e1_08_unknown_char_tilde", 1, body("val x = ~1", "print(x)"))
err("e1_09_unterminated_multiline_string", 1, body('val s = """abc', "print(s)"))
err("e1_10_bad_exponent", 1, body("val x = 1e+", "print(x)"))
err("e1_11_tab_in_nested_block", 1, M + "  val x = 1\n  if x > 0 then\n\t\tprint(x)\n  else\n    ()\n")
err("e1_12_char_literal", 1, body("val c = 'a'", "print(c)"))

err("e2_25_val_missing_assign", 2, body("val x 1", "print(x)"))
err("e2_26_nested_def", 2, body("def g(): Int = 1", "print(1)"))
err("e2_27_else_without_if", 2, body("val x = 1", "else", "  print(x)"))
err("e2_28_if_without_condition", 2, body("if then", "  print(1)", "else", "  ()"))
err("e2_29_while_without_condition", 2, body("while do", "  print(1)"))
err("e2_30_return_at_top_level", 2, H + "return 1\n\n@main def run(): Unit =\n  print(1)\n")
err("e2_31_call_without_parens", 2, body("print 1"))
err("e2_32_call_only_comma", 2, H + "def f(a: Int): Int = a\n\n@main def run(): Unit =\n  val x = f(,)\n  print(x)\n")
err("e2_33_unbalanced_rparen", 2, body("val x = 1)", "print(x)"))
err("e2_34_val_missing_expression", 2, body("val x =", "print(1)"))
err("e2_35_assign_missing_rhs", 2, body("var x = 1", "x =", "print(x)"))
err("e2_36_prolog_extra_token", 2, "import ifj26.* foo\n\n@main def run(): Unit =\n  print(1)\n")
err("e2_37_prolog_missing_star", 2, "import ifj26\n\n@main def run(): Unit =\n  print(1)\n")
err("e2_38_else_with_statement_same_line", 2, body("val x = 1", "if x > 0 then", "  print(1)", "else print(2)"))
err("e2_39_then_on_next_line", 2, body("val x = 1", "if x > 0", "then", "  print(1)", "else", "  ()"))
err("e2_40_do_on_next_line", 2, body("var x = 1", "while x > 0", "do", "  x = x - 1"))
err("e2_41_param_without_type", 2, H + "def f(a): Int = 1\n\n@main def run(): Unit =\n  print(1)\n")
err("e2_42_param_missing_colon", 2, H + "def f(a Int): Int = 1\n\n@main def run(): Unit =\n  print(1)\n")
err("e2_43_two_binary_operators", 2, body("val x = 1 * / 2", "print(x)"))
err("e2_44_while_body_same_line", 2, body("var x = 1", "while x > 0 do x = x - 1", "print(x)"))
err("e2_45_indent_after_one_line_function", 2, H + "def f(): Int = 1\n  2\n\n@main def run(): Unit =\n  print(1)\n")

err("e3_10_undefined_var_as_argument", 3, body("print(zz)"))
err("e3_11_var_from_other_branch", 3, body("val a = 1", "if a > 0 then", "  val t = 1", "  print(t)", "else", "  print(t)"))
err("e3_13_undefined_function_in_return", 3, H + "def f(): Int =\n  return g()\n\n@main def run(): Unit =\n  val x = f()\n  print(x)\n")
err("e3_14_undefined_function_in_assignment", 3, body("var x = 1", "x = g()", "print(x)"))

err("e4_08_three_mains", 4, H + "".join(f"@main def m{i}(): Unit =\n  print({i})\n\n" for i in range(3)))
err("e4_09_redefine_after_nested_block", 4, body("val x = 1", "if x > 0 then", "  val x = 2", "  print(x)", "else", "  ()", "val x = 3", "print(x)"))
err("e4_10_redefine_function_different_forms", 4, H + "def f(): Int = 1\n\ndef f(): Int =\n  2\n\n@main def run(): Unit =\n  print(1)\n")
err("e4_11_redefine_in_while_body", 4, body("var i = 0", "while i < 1 do", "  val t = 1", "  val t = 2", "  i = i + 1"))

err("e5_15_zero_arg_fn_with_arg", 5, H + "def f(): Int = 1\n\n@main def run(): Unit =\n  val x = f(1)\n  print(x)\n")
err("e5_16_print_two_args", 5, body("print(1, 2)"))
err("e5_17_substr_string_end", 5, body('val s = subStr("abc", 0, "1")', "print(s)"))
err("e5_18_ord_swapped_args", 5, body('val x = ord(1, "a")', "print(x)"))
err("e5_19_chr_double", 5, body("val c = chr(1.5)", "print(c)"))
err("e5_20_readline_with_arg", 5, body('val s = readLine("x")', "print(s)"))
err("e5_21_strlength_two_args", 5, body('val n = strLength("a", "b")', "print(n)"))
err("e5_22_string_param_given_int", 5, H + "def f(s: String): String = s\n\n@main def run(): Unit =\n  val x = f(1)\n  print(x)\n")
err("e5_23_double_param_given_string", 5, H + "def f(d: Double): Double = d\n\n@main def run(): Unit =\n  val x = f(\"s\")\n  print(x)\n")
err("e5_24_main_two_params", 5, H + "@main def run(a: Int, b: Int): Unit =\n  print(1)\n")
err("e5_25_unit_to_int_param", 5, H + "def f(a: Int): Int = a\n\n@main def run(): Unit =\n  val x = f(())\n  print(x)\n")

err("e6_28_string_minus_string", 6, body('val s = "a" - "b"', "print(s)"))
err("e6_29_double_plus_string", 6, body('val s = 1.5 + "a"', "print(s)"))
err("e6_30_unit_eq_int", 6, body("if () == 1 then", "  print(1)", "else", "  ()"))
err("e6_31_assign_unit_to_int_var", 6, body("var x = 1", "x = ()", "print(x)"))
err("e6_32_unit_var_init_int", 6, body("val x: Unit = 1", "print(x)"))
err("e6_33_int_fn_ends_with_while", 6, H + "def f(): Int =\n  var i = 0\n  while i < 3 do\n    i = i + 1\n\n@main def run(): Unit =\n  val x = f()\n  print(x)\n")
err("e6_34_int_fn_ends_with_assignment", 6, H + "def f(): Int =\n  var x = 1\n  x = 2\n\n@main def run(): Unit =\n  val y = f()\n  print(y)\n")
err("e6_35_int_fn_ends_with_val", 6, H + "def f(): Int =\n  val x = 1\n\n@main def run(): Unit =\n  val y = f()\n  print(y)\n")
err("e6_36_return_string_in_int_fn", 6, H + "def f(): Int =\n  return \"s\"\n\n@main def run(): Unit =\n  val x = f()\n  print(x)\n")
err("e6_37_unary_minus_unit", 6, body("val u = ()", "val x = -u", "print(x)"))
err("e6_38_mutual_recursion_without_types", 6, H + "def a(n: Int) = b(n)\n\ndef b(n: Int) = a(n)\n\n@main def run(): Unit =\n  val x = a(1)\n  print(x)\n")
err("e6_39_assign_double_result_to_int_var", 6, H + "def f(): Double = 1.5\n\n@main def run(): Unit =\n  var x = 1\n  x = f()\n  print(x)\n")
err("e6_40_string_eq_unit", 6, body('if "a" == () then', "  print(1)", "else", "  ()"))
err("e6_41_main_returns_string", 6, H + "@main def run(): String =\n  print(1)\n  \"s\"\n")
err("e6_42_while_condition_int", 6, body("var x = 3", "while x do", "  x = x - 1"))
err("e6_43_double_lt_string", 6, body('if 1.5 < "a" then', "  print(1)", "else", "  ()"))

err("e7_05_assign_inner_val_shadowing_var", 7, body("var x = 1", "if x > 0 then", "  val x = 2", "  x = 3", "else", "  ()", "print(x)"))
err("e7_06_assign_param_in_nested_if", 7, H + "def f(a: Int): Int =\n  if a > 0 then\n    a = 0\n  else\n    ()\n  a\n\n@main def run(): Unit =\n  val x = f(1)\n  print(x)\n")
err("e7_07_assign_val_after_loop", 7, body("val v = 1", "var i = 0", "while i < 2 do", "  i = i + 1", "v = 2", "print(v)"))

# =====================================================================
# I) BEHOVE CHYBY (vlna 3)
# =====================================================================
rt("r40_07_substr_end_negative", 40, body('print("pred\\n")', 'val s = "abc"', "val e = -1", "val t = subStr(s, 0, e)", "print(t)"), "pred\n")
rt("r40_08_substr_in_function", 40, H +
   "def cut(s: String): String = subStr(s, 1, 5)\n\n"
   "@main def run(): Unit =\n  print(\"pred\\n\")\n  val t = cut(\"ab\")\n  print(t)\n", "pred\n")
rt("r40_09_substr_after_loop_output", 40, body(
    'val s = "abc"', "var i = 0",
    "while i < 5 do", "  val j = i + 1", "  val c = subStr(s, i, j)", "  print(c)", "  i = j"),
   "abc")
rt("r57_04_div_zero_from_input", 57, body("val d = readInt()", 'print("pred\\n")', "val r = 10 / d", "print(r)"), "pred\n", inp="0\n")
rt("r57_05_div_zero_recursive", 57, H +
   "def f(n: Int): Int =\n  val r = 100 / n\n  print(r)\n  print(\" \")\n  val m = n - 1\n  return f(m)\n\n"
   "@main def run(): Unit =\n  val x = f(2)\n  print(x)\n", "50 100 ")
rt("r58_04_chr_1000", 58, body('print("pred\\n")', "val c = chr(1000)", "print(c)"), "pred\n")
rt("r58_05_chr_in_loop", 58, body(
    "var i = 126",
    "while i < 130 do", "  print(i)", '  print(" ")', "  val c = chr(i)", "  i = i + 1"),
   "126 127 128 ")

# =====================================================================
for name, t in T.items():
    base = os.path.join(OUT, name)
    with open(base + ".ifj26", "w", newline="\n") as f:
        f.write(t["src"])
    for ext in (".out", ".in", ".code", ".rc"):
        if os.path.exists(base + ext):
            os.remove(base + ext)
    if "code" in t:
        with open(base + ".code", "w", newline="\n") as f:
            f.write(f"{t['code']}\n")
        continue
    with open(base + ".out", "w", newline="\n") as f:
        f.write(t["out"])
    if t.get("inp") is not None:
        with open(base + ".in", "w", newline="\n") as f:
            f.write(t["inp"])
    if "rc" in t:
        with open(base + ".rc", "w", newline="\n") as f:
            f.write(f"{t['rc']}\n")
print(len(T), "testu")
