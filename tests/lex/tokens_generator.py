import os, sys
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "tokens")
os.makedirs(OUT, exist_ok=True)
ALIAS = {"ID":"IDENTIFIER"}
def ID(s):  return f"TOKEN_IDENTIFIER({s})"
def INT(s): return f"TOKEN_INT_LITERAL({s})"
def FL(s):  return f"TOKEN_FLOAT_LITERAL({s})"
def STR(s): return f'TOKEN_STRING_LITERAL("{s}")'
def tk(t):  return t if t.startswith("TOKEN_") else "TOKEN_" + t
def L(indent, *toks):
    """jeden logicky radek: [indent] tokeny ... TOKEN_EOL"""
    parts = [tk(t) for t in toks]
    pre = f"[{indent}] " if indent is not None else ""
    return pre + " ".join(parts) + " TOKEN_EOL\n"
EOF = "TOKEN_EOF\n"
tests = {}
def T(name, src, *lines):
    tests[name] = (src, "".join(lines) + EOF)

# ---------- klicova slova vs identifikatory ----------
T("01_keywords",
  "def do Double else if import Int return String then Unit val var while\n",
  L(0,"DEF","DO","DOUBLE_TYPE","ELSE","IF","IMPORT","INT_TYPE","RETURN","STRING_TYPE","THEN","UNIT_TYPE","VAL","VAR","WHILE"))
T("02_keyword_like_identifiers",
  "valx Val VAL iff If _if if_ int Unit2 _a a_1 A _ab_ __x\n",
  L(0,*[ID(x) for x in "valx Val VAL iff If _if if_ int Unit2 _a a_1 A _ab_ __x".split()]))
T("03_keyword_glued_to_paren",
  "if(x)then\n",
  L(0,"IF","LPAREN",ID("x"),"RPAREN","THEN"))

# ---------- operatory ----------
T("04_operators_spaced",
  "+ - * / = == != < > <= >= : ( ) , . ;\n",
  L(0,"PLUS","MINUS","MULTIPLY","DIVIDE","ASSIGN","EQ","NEQ","LT","GT","LTE","GTE","COLON","LPAREN","RPAREN","COMMA","DOT","SEMICOLON"))
T("05_operators_glued",
  "a<=-b\na==b\na!=b\nx=-1\na>=b\n",
  L(0,ID("a"),"LTE","MINUS",ID("b")),
  L(0,ID("a"),"EQ",ID("b")),
  L(0,ID("a"),"NEQ",ID("b")),
  L(0,ID("x"),"ASSIGN","MINUS",INT(1)),
  L(0,ID("a"),"GTE",ID("b")))
T("06_maximal_munch",
  "<== === >=< =!=\n",
  L(0,"LTE","ASSIGN","EQ","ASSIGN","GTE","LT","ASSIGN","NEQ"))
T("07_prolog",
  "import ifj26.*\n",
  L(0,"IMPORT",ID("ifj26"),"DOT","MULTIPLY"))
T("08_at_main",
  "@main def f(): Unit =\n",
  L(0,"AT_MAIN","DEF",ID("f"),"LPAREN","RPAREN","COLON","UNIT_TYPE","ASSIGN"))
T("09_unit_literal",
  "val u = ()\n",
  L(0,"VAL",ID("u"),"ASSIGN","LPAREN","RPAREN"))

# ---------- cisla ----------
T("10_int_values",
  "0 7 42 1_000_000 1_2_3 2147483647\n",
  L(0,INT(0),INT(7),INT(42),INT(1000000),INT(123),INT(2147483647)))
T("11_negative_is_minus_token",
  "-5 - 7\n",
  L(0,"MINUS",INT(5),"MINUS",INT(7)))
T("12_float_values",
  "1.5 .5 0.0 12.25 3.14159\n",
  L(0,FL("1.5"),FL("0.5"),FL("0"),FL("12.25"),FL("3.14159")))
T("13_float_exponent",
  "1e10 1E-3 2.5e+2 3e0 .5e1\n",
  L(0,FL("1e+10"),FL("0.001"),FL("250"),FL("3"),FL("5")))
T("14_float_suffix_d",
  "1.5d 2.0D 1e3d .25D\n",
  L(0,FL("1.5"),FL("2"),FL("1000"),FL("0.25")))
T("15_float_underscores",
  "1_2.2_5 1_0e1_0\n",
  L(0,FL("12.25"),FL("1e+11")))
T("16_int_vs_float_type",
  "15 1.5 15e0 150\n",
  L(0,INT(15),FL("1.5"),FL("15"),INT(150)))
T("17_number_then_operator",
  "1+2*3-4/5\n1.5*2\n",
  L(0,INT(1),"PLUS",INT(2),"MULTIPLY",INT(3),"MINUS",INT(4),"DIVIDE",INT(5)),
  L(0,FL("1.5"),"MULTIPLY",INT(2)))
T("18_number_paren_comma",
  "f(1,2.5)\n",
  L(0,ID("f"),"LPAREN",INT(1),"COMMA",FL("2.5"),"RPAREN"))

# ---------- retezce ----------
T("19_string_simple",
  'print("ahoj svete")\n',
  L(0,ID("print"),"LPAREN",STR("ahoj svete"),"RPAREN"))
T("20_string_empty",
  'x = ""\n',
  L(0,ID("x"),"ASSIGN",STR("")))
T("21_string_escapes",
  r'"a\nb" "c\td" "e\rf" "q\"q" "s\\s"' + "\n",
  L(0,STR("a\nb"),STR("c\td"),STR("e\rf"),STR('q"q'),STR("s\\s")))
T("22_string_backslash_n_literal",
  r'"\\n"' + "\n",
  L(0,STR("\\n")))
T("23_string_contains_comment",
  '"// ne" "/* ne */"\n',
  L(0,STR("// ne"),STR("/* ne */")))
T("24_string_glued",
  'f("a")+"b"\n',
  L(0,ID("f"),"LPAREN",STR("a"),"RPAREN","PLUS",STR("b")))

# ---------- viceradkove retezce ----------
T("25_multiline_one_line",
  'x = """abc"""\n',
  L(0,ID("x"),"ASSIGN",STR("abc")))
T("26_multiline_no_escapes",
  'x = """a\\nb\\q"""\n',
  L(0,ID("x"),"ASSIGN",STR("a\\nb\\q")))
T("27_multiline_inner_quotes",
  'x = """a"b""c"""\n',
  L(0,ID("x"),"ASSIGN",STR('a"b""c')))
T("28_multiline_spec_example",          # primo priklad ze zadani, kap. 1.1
  'val x = """A\n   hoj s\\nvete\n    """\nprint(x)\n',
  L(0,"VAL",ID("x"),"ASSIGN",STR("A\n   hoj s\\nvete\n    ")),
  L(0,ID("print"),"LPAREN",ID("x"),"RPAREN"))
T("29_multiline_empty",
  'x = """"""\n',
  L(0,ID("x"),"ASSIGN",STR("")))

# ---------- odsazeni a EOL ----------
T("30_indent_values",
  "a\n  b\n    c\n  d\ne\n",
  L(0,ID("a")),L(2,ID("b")),L(4,ID("c")),L(2,ID("d")),L(0,ID("e")))
T("31_indent_only_first_token",
  "  a b c\n",
  L(2,ID("a"),ID("b"),ID("c")))
T("32_empty_lines_no_eol",
  "a\n\n\n   \nb\n\n",
  L(0,ID("a")),L(0,ID("b")))
T("33_no_newline_at_eof",
  "a = 1",
  L(0,ID("a"),"ASSIGN",INT(1)))
T("34_empty_file", "")
T("35_only_whitespace", "   \n\n  \n")
T("36_semicolons_one_line",
  "a = 1; b = 2\n",
  L(0,ID("a"),"ASSIGN",INT(1),"SEMICOLON",ID("b"),"ASSIGN",INT(2)))
T("37_tab_inside_line",
  "a =\t1\n",
  L(0,ID("a"),"ASSIGN",INT(1)))
T("38_tab_on_whitespace_only_line",
  "a\n\t\n  b\n",
  L(0,ID("a")),L(2,ID("b")))

# ---------- komentare ----------
T("39_line_comment_after_code",
  "a = 1 // komentar\nb\n",
  L(0,ID("a"),"ASSIGN",INT(1)),L(0,ID("b")))
T("40_comment_only_lines_no_eol",
  "a\n// cely radek\n    // odsazeny\nb\n",
  L(0,ID("a")),L(0,ID("b")))
T("41_line_comment_at_eof",
  "a // konec bez noveho radku",
  L(0,ID("a")))
T("42_block_comment_as_space",
  "a/**/b /* x */ c\n",
  L(0,ID("a"),ID("b"),ID("c")))
T("43_block_comment_before_first_token",
  "  /* x */ a\n",
  L(2,ID("a")))
T("44_block_comment_nested",
  "a /* 1 /* 2 /* 3 */ 2 */ 1 */ b\n",
  L(0,ID("a"),ID("b")))
T("45_block_comment_multiline_after_code",
  "a /* x\ny */\nb\n",
  L(0,ID("a")),L(0,ID("b")))
T("46_block_comment_multiline_own_lines",
  "a\n/* x\n   y */\n  b\n",
  L(0,ID("a")),L(2,ID("b")))
T("47_divide_not_comment",
  "a / b /c\n",
  L(0,ID("a"),"DIVIDE",ID("b"),"DIVIDE",ID("c")))
T("48_comment_before_prolog",
  "// a\n/* b\n c */\nimport ifj26.*\n",
  L(0,"IMPORT",ID("ifj26"),"DOT","MULTIPLY"))

# ---------- konce radku v zavorkach (rozhodnuti tymu, viz README) ----------
T("49_newline_in_parens",
  "f(a,\n  b)\nc\n",
  L(0,ID("f"),"LPAREN",ID("a"),"COMMA",ID("b"),"RPAREN"),
  L(0,ID("c")))

# ---------- cely program ----------
T("50_full_program",
  "import ifj26.*\n\n@main def run(): Unit =\n  var i: Int = 3\n  while i > 0 do\n    print(i)\n    i = i - 1\n",
  L(0,"IMPORT",ID("ifj26"),"DOT","MULTIPLY"),
  L(0,"AT_MAIN","DEF",ID("run"),"LPAREN","RPAREN","COLON","UNIT_TYPE","ASSIGN"),
  L(2,"VAR",ID("i"),"COLON","INT_TYPE","ASSIGN",INT(3)),
  L(2,"WHILE",ID("i"),"GT",INT(0),"DO"),
  L(4,ID("print"),"LPAREN",ID("i"),"RPAREN"),
  L(4,ID("i"),"ASSIGN",ID("i"),"MINUS",INT(1)))


# =================== DALSI TESTY ===================
T("51_prolog_extra_whitespace",
  "import   ifj26 .  *\n",
  L(0,"IMPORT",ID("ifj26"),"DOT","MULTIPLY"))
T("52_at_main_own_line",            # anotace muze byt na samostatnem radku
  "@main\ndef f(): Unit =\n",
  L(0,"AT_MAIN"), L(0,"DEF",ID("f"),"LPAREN","RPAREN","COLON","UNIT_TYPE","ASSIGN"))
T("53_line_comment_inside_block",
  "a /* // */ b\n",
  L(0,ID("a"),ID("b")))
T("54_block_end_inside_line_comment",
  "a // */ b\nc\n",
  L(0,ID("a")), L(0,ID("c")))
T("55_block_comment_many_stars",
  "a /***/ b /** x **/ c\n",
  L(0,ID("a"),ID("b"),ID("c")))
T("56_block_comment_starts_with_slash",
  "a /*/ x */ b\n",
  L(0,ID("a"),ID("b")))
T("57_trailing_spaces",
  "a   \nb  \t \n",
  L(0,ID("a")), L(0,ID("b")))
T("58_indent_after_blank_and_comment",
  "a\n\n      // komentar s jinym odsazenim\n  b\n",
  L(0,ID("a")), L(2,ID("b")))
T("59_multiline_comment_keeps_indent",
  "  a /* x\n       y */\n  b\n",
  L(2,ID("a")), L(2,ID("b")))
T("60_block_comment_at_eof_no_newline",
  "a /* x */",
  L(0,ID("a")))
T("61_comment_only_file",
  "// jen komentar")
T("62_string_printable_ascii",
  '"' + "".join(chr(i) for i in range(32,127) if chr(i) not in '"\\') + '"\n',
  L(0,STR("".join(chr(i) for i in range(32,127) if chr(i) not in '"\\'))))
T("63_string_real_tab_inside",
  '"a\tb"\n',
  L(0,STR("a\tb")))
T("64_string_only_spaces",
  '"   "\n',
  L(0,STR("   ")))
T("65_float_zero_forms",
  "0.0 0e0 1e-0 0.0d 0.5\n",
  L(0,FL("0"),FL("0"),FL("1"),FL("0"),FL("0.5")))
T("66_unary_minus_paren",
  "-(-1)\n",
  L(0,"MINUS","LPAREN","MINUS",INT(1),"RPAREN"))
T("67_function_header_params",
  "def f(a: Int, b: Double, c: String): Unit =\n",
  L(0,"DEF",ID("f"),"LPAREN",ID("a"),"COLON","INT_TYPE","COMMA",ID("b"),"COLON","DOUBLE_TYPE",
       "COMMA",ID("c"),"COLON","STRING_TYPE","RPAREN","COLON","UNIT_TYPE","ASSIGN"))
T("68_if_else_spec_example",        # priklad ze zadani, kap. 2.1
  'if x < 5 then\n  print("prilis malo")\nelse\n  ()\n',
  L(0,"IF",ID("x"),"LT",INT(5),"THEN"),
  L(2,ID("print"),"LPAREN",STR("prilis malo"),"RPAREN"),
  L(0,"ELSE"),
  L(2,"LPAREN","RPAREN"))
T("69_return_forms",
  "return\nreturn x\n",
  L(0,"RETURN"), L(0,"RETURN",ID("x")))
T("70_one_line_function",
  "def sq(x: Int): Int = x * x\n",
  L(0,"DEF",ID("sq"),"LPAREN",ID("x"),"COLON","INT_TYPE","RPAREN","COLON","INT_TYPE","ASSIGN",
       ID("x"),"MULTIPLY",ID("x")))
T("71_spec_factorial",              # cely priklad ze zadani, kap. 2
  "import ifj26.*\n\ndef factorial(n: Int): Int =\n  var result = 1\n  var i: Int = n // uvedeni typu je nepovinne\n"
  "  while i > 1 do\n    result = result * i\n    i = i - 1\n  result // posledni vyraz\n\n"
  "@main def runFoo(): Unit =\n  val n = readInt()\n  val result = factorial(n)\n  print(result)\n  print(\"\\n\")\n",
  L(0,"IMPORT",ID("ifj26"),"DOT","MULTIPLY"),
  L(0,"DEF",ID("factorial"),"LPAREN",ID("n"),"COLON","INT_TYPE","RPAREN","COLON","INT_TYPE","ASSIGN"),
  L(2,"VAR",ID("result"),"ASSIGN",INT(1)),
  L(2,"VAR",ID("i"),"COLON","INT_TYPE","ASSIGN",ID("n")),
  L(2,"WHILE",ID("i"),"GT",INT(1),"DO"),
  L(4,ID("result"),"ASSIGN",ID("result"),"MULTIPLY",ID("i")),
  L(4,ID("i"),"ASSIGN",ID("i"),"MINUS",INT(1)),
  L(2,ID("result")),
  L(0,"AT_MAIN","DEF",ID("runFoo"),"LPAREN","RPAREN","COLON","UNIT_TYPE","ASSIGN"),
  L(2,"VAL",ID("n"),"ASSIGN",ID("readInt"),"LPAREN","RPAREN"),
  L(2,"VAL",ID("result"),"ASSIGN",ID("factorial"),"LPAREN",ID("n"),"RPAREN"),
  L(2,ID("print"),"LPAREN",ID("result"),"RPAREN"),
  L(2,ID("print"),"LPAREN",STR("\n"),"RPAREN"))

T("72_line_comment_after_multiline_comment",
  "a /* x\ny */ // c\nb\n",
  L(0,ID("a")), L(0,ID("b")))
T("73_multiline_comment_then_block_comment",
  "a /* x\ny */ /* z */\nb\n",
  L(0,ID("a")), L(0,ID("b")))
for name,(src,exp) in tests.items():
    with open(f"{OUT}/{name}.ifj26","w",newline="\n") as f: f.write(src)
    with open(f"{OUT}/{name}.out","w",newline="\n") as f: f.write(exp)
print(len(tests))
