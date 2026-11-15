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
