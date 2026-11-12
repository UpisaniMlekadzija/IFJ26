/**
 * Project : IFJ26 language compiler
 *
 * @brief Code generator (IFJcode26)
 * @author Sava Rakic (xrakic00)
 *
 */

#include "codegen.h"
#include "dynamic_string.h"
#include "error.h"
#include "vector.h"
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

static dynamic_string code;      // hotove funkce
static dynamic_string body;      // telo prave generovane funkce
static char *main_name = NULL;   // funkce s anotaci @main
static char *func_name = NULL;   // prave generovana funkce
static bool func_returns_unit = false;
static bool in_function = false;
static bool initialized = false;
static int label_counter = 0;    // unikatni navesti if/while

static vector_t locals;          // char *: promenne funkce (DEFVAR v prologu)
static vector_t params;          // char *: parametry v poradi (ukazuji do locals)

/* ---------------------------------------------------------------------------
 * Vestavene funkce
 * ------------------------------------------------------------------------- */

typedef enum {
    BI_PRINT,
    BI_READ_LINE,
    BI_READ_INT,
    BI_READ_DOUBLE,
    BI_TO_STR,
    BI_TO_INT,
    BI_STR_LENGTH,
    BI_SUB_STR,
    BI_ORD,
    BI_CHR,
    BI_COUNT
} builtin_id;

static const char *builtin_names[BI_COUNT] = {
    "print", "readLine", "readInt", "readDouble", "toStr",
    "toInt", "strLength", "subStr", "ord", "chr"
};

// Kod vestavenych funkci; stejna konvence jako uzivatelske funkce.
// TODO: doplnit ostatni (NULL zatim nic nevygeneruje)
static const char *builtin_code[BI_COUNT] = {
    [BI_PRINT] =
        "LABEL $bi$print\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@v\n"
        "DEFVAR LF@t\n"
        "POPS LF@v\n"
        "TYPE LF@t LF@v\n"
        "JUMPIFNEQ $bi$print$val LF@t string@nil\n"
        "WRITE string@()\n"
        "JUMP $bi$print$end\n"
        "LABEL $bi$print$val\n"
        "WRITE LF@v\n"
        "LABEL $bi$print$end\n"
        "PUSHS nil@nil\n"
        "POPFRAME\n"
        "RETURN\n",

    [BI_READ_INT] =
        "LABEL $bi$readInt\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@v\n"
        "DEFVAR LF@t\n"
        "READ LF@v int\n"
        "TYPE LF@t LF@v\n"
        "JUMPIFNEQ $bi$readInt$ok LF@t string@nil\n"
        "MOVE LF@v int@0\n"
        "LABEL $bi$readInt$ok\n"
        "PUSHS LF@v\n"
        "POPFRAME\n"
        "RETURN\n",
};

static bool builtin_used[BI_COUNT];

/* ---------------------------------------------------------------------------
 * Pomocne funkce
 * ------------------------------------------------------------------------- */

static bool append_str(dynamic_string *ds, const char *str) {
    for (; *str != '\0'; str++) {
        if (!ds_append_char(ds, *str))
            return false;
    }
    return true;
}

static char *str_dup(const char *s) {
    char *copy = malloc(strlen(s) + 1);
    if (copy != NULL)
        strcpy(copy, s);
    return copy;
}

// Prida jeden radek (instrukci) do tela funkce, mimo funkci do hlavniho kodu
static int emit(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int len = vsnprintf(NULL, 0, fmt, args);
    va_end(args);
    if (len < 0)
        return INT_ERROR;

    char *line = malloc((size_t)len + 1);
    if (line == NULL)
        return INT_ERROR;
    va_start(args, fmt);
    vsnprintf(line, (size_t)len + 1, fmt, args);
    va_end(args);

    dynamic_string *target = in_function ? &body : &code;
    bool ok = append_str(target, line) && ds_append_char(target, '\n');
    free(line);
    return ok ? OK : INT_ERROR;
}

#define TRY(call) do { int res_ = (call); if (res_ != OK) return res_; } while (0)

static void free_str_item(void *item) {
    free(*(char **)item);
}

// Zaregistruje promennou funkce (kazde jmeno jen jednou)
static int declare_local(const char *name, char **stored) {
    for (size_t i = 0; i < vector_size(&locals); i++) {
        *stored = *VECTOR_AT_AS(&locals, i, char *);
        if (strcmp(*stored, name) == 0)
            return OK;
    }
    *stored = str_dup(name);
    if (*stored == NULL || !vector_push(&locals, stored)) {
        free(*stored);
        return INT_ERROR;
    }
    return OK;
}

// Uvolni stav prave generovane funkce
static void function_state_free(void) {
    vector_free_with(&locals, free_str_item);
    vector_free(&params);
    if (in_function)
        ds_free(&body);
    free(func_name);
    func_name = NULL;
    in_function = false;
}

/* ---------------------------------------------------------------------------
 * Zivotni cyklus generatoru
 * ------------------------------------------------------------------------- */

int cg_init(void) {
    if (!ds_init(&code))
        return INT_ERROR;
    main_name = NULL;
    func_name = NULL;
    in_function = false;
    label_counter = 0;
    memset(builtin_used, 0, sizeof(builtin_used));
    vector_init(&locals, sizeof(char *));
    vector_init(&params, sizeof(char *));
    initialized = true;
    return OK;
}

int cg_output(FILE *out) {
    fprintf(out, ".IFJcode26\n");
    fprintf(out, "DEFVAR GF@%%trash\n");
    fprintf(out, "DEFVAR GF@%%l\n");
    fprintf(out, "DEFVAR GF@%%r\n");
    if (main_name != NULL) {
        fprintf(out, "CALL fn$%s\n", main_name);
        fprintf(out, "POPS GF@%%trash\n");
    }
    fprintf(out, "EXIT int@0\n");

    for (int i = 0; i < BI_COUNT; i++) {
        if (builtin_used[i] && builtin_code[i] != NULL)
            fprintf(out, "\n%s", builtin_code[i]);
    }
    if (initialized)
        fputs(code.str, out);
    return ferror(out) ? INT_ERROR : OK;
}

void cg_free(void) {
    if (!initialized)
        return;
    function_state_free();
    ds_free(&code);
    free(main_name);
    main_name = NULL;
    initialized = false;
}

/* ---------------------------------------------------------------------------
 * Funkce
 * ------------------------------------------------------------------------- */

int cg_function_start(const char *name, bool is_main, bool returns_unit) {
    if (is_main) {
        free(main_name);
        main_name = str_dup(name);
        if (main_name == NULL)
            return INT_ERROR;
    }
    func_name = str_dup(name);
    if (func_name == NULL || !ds_init(&body))
        return INT_ERROR;
    in_function = true;
    func_returns_unit = returns_unit;
    return OK;
}

int cg_function_param(const char *name) {
    char *stored;
    TRY(declare_local(name, &stored));
    return vector_push(&params, &stored) ? OK : INT_ERROR;
}

int cg_function_end(void) {
    // Epilog, na ktery skace i return
    TRY(emit("LABEL fn$%s$end", func_name));
    if (func_returns_unit) {
        // explicitni Unit: vysledek tela se zahodi a vraci se ()
        TRY(emit("POPS GF@%%trash"));
        TRY(emit("PUSHS nil@nil"));
    }
    TRY(emit("POPFRAME"));
    TRY(emit("RETURN"));

    // Prolog se vsemi DEFVAR, pak bufferovane telo
    in_function = false;
    TRY(emit("\nLABEL fn$%s", func_name));
    TRY(emit("CREATEFRAME"));
    TRY(emit("PUSHFRAME"));
    for (size_t i = 0; i < vector_size(&locals); i++)
        TRY(emit("DEFVAR LF@%s", *VECTOR_AT_AS(&locals, i, char *)));
    // posledni argument je na vrcholu zasobniku
    for (size_t i = vector_size(&params); i > 0; i--)
        TRY(emit("POPS LF@%s", *VECTOR_AT_AS(&params, i - 1, char *)));
    bool ok = append_str(&code, body.str);

    ds_free(&body);
    function_state_free();
    return ok ? OK : INT_ERROR;
}

int cg_return(bool has_value) {
    if (!has_value)
        TRY(emit("PUSHS nil@nil"));
    return emit("JUMP fn$%s$end", func_name);
}

/* ---------------------------------------------------------------------------
 * Bloky
 * ------------------------------------------------------------------------- */

int cg_block_start(void) {
    // TODO: zapamatovat si zacatek rozsahu (prekryti promennych)
    return OK;
}

int cg_block_end(void) {
    // TODO: zrusit promenne rozsahu
    return OK;
}

/* ---------------------------------------------------------------------------
 * Promenne a prikazy
 * ------------------------------------------------------------------------- */

int cg_var_def(const char *name) {
    char *stored;
    TRY(declare_local(name, &stored));
    return emit("POPS LF@%s", stored);
}

int cg_assign(const char *name) {
    return emit("POPS LF@%s", name);
}

int cg_discard(void) {
    return emit("POPS GF@%%trash");
}

/* ---------------------------------------------------------------------------
 * Expressions
 * ------------------------------------------------------------------------- */

/* Taken from previous version (IFJ25), modified: PUSHS directly, no length limit */
static int push_string(const char *str){
    dynamic_string ds;
    if(!ds_init(&ds))
        return INT_ERROR;

    bool ok=true;
    for(const unsigned char *c=(const unsigned char *)str; ok && *c != '\0'; c++){
        if(*c <= 32 || *c == '#' || *c == '\\' || *c >= 127){
            char esc[5];
            snprintf(esc, sizeof(esc), "\\%03d", *c);
            ok = append_str(&ds, esc);
        } else {
            ok= ds_append_char(&ds, (char)*c);
        }
    }

    int res=ok ? emit("PUSHS string@%s", ds.str) : INT_ERROR;
    ds_free(&ds);
    return res;
}

/* Taken from previous version (IFJ25), modified: stack instructions, no null literal */
int cg_push_literal(const token *tok){
    switch(tok->type){
    case TOKEN_INT_LITERAL:
        return emit("PUSHS int@%lld", tok->value.int_val);
    case TOKEN_FLOAT_LITERAL:
        return emit("PUSHS float@%a", tok->value.float_val);
    case TOKEN_STRING_LITERAL:
        return push_string(tok->value.str_val);
    case TOKEN_TRUE:
        return emit("PUSHS bool@true");
    case TOKEN_FALSE:
        return emit("PUSHS bool@false");
    default:
        return INT_ERROR;
    }
}

int cg_push_var(const char *name){
    return emit("PUSHS LF@%s", name);
}

int cg_push_unit(void){
    return emit("PUSHS nil@nil");
}

int cg_int_to_double(void){
    return emit("INT2FLOATS");
}

/* CONCAT has no stack version */
static int concat(void){
    int res = emit("POPS GF@%%r");
    if(res == OK)
        res= emit("POPS GF@%%l");
    if(res == OK)
        res=emit("CONCAT GF@%%l GF@%%l GF@%%r");
    if(res == OK)
        res = emit("PUSHS GF@%%l");
    return res;
}

static int negated(const char *instr){
    int res=emit(instr);
    if(res == OK)
        res = emit("NOTS");
    return res;
}

// Taken from previous version (IFJ25), modified: stack instructions, types known
int cg_binary_op(token_type op, data_type left, data_type right){
    int res=OK;
    if(left == DOUBLE && right == INT){
        res= emit("INT2FLOATS");
    } else if(left == INT && right == DOUBLE){
        // left operand is under the top of the stack
        res=emit("POPS GF@%%r");
        if(res == OK)
            res=emit("INT2FLOATS");
        if(res == OK)
            res=emit("PUSHS GF@%%r");
        left=DOUBLE;
    }
    if(res != OK)
        return res;

    switch(op){
    case TOKEN_PLUS:
        if(left == STRING)
            return concat();
        return emit("ADDS");
    case TOKEN_MINUS:
        return emit("SUBS");
    case TOKEN_MULTIPLY:
        return emit("MULS");
    case TOKEN_DIVIDE:
        return emit(left == INT ? "IDIVS" : "DIVS");
    case TOKEN_LT:
        return emit("LTS");
    case TOKEN_GT:
        return emit("GTS");
    case TOKEN_EQ:
        return emit("EQS");
    case TOKEN_NEQ:
        return negated("EQS");
    case TOKEN_LTE:
        return negated("GTS");
    case TOKEN_GTE:
        return negated("LTS");
    case TOKEN_AND:
        return emit("ANDS");
    case TOKEN_OR:
        return emit("ORS");
    default:
        return INT_ERROR;
    }
}

/* 0 - x */
int cg_unary_minus(data_type type){
    int res = emit("POPS GF@%%r");
    if(res == OK)
        res = emit(type == DOUBLE ? "PUSHS float@0x0p+0" : "PUSHS int@0");
    if(res == OK)
        res =emit("PUSHS GF@%%r");
    if(res == OK)
        res=emit("SUBS");
    return res;
}

int cg_not(void){
    return emit("NOTS");
}

/* ---------------------------------------------------------------------------
 * Volani funkci
 * ------------------------------------------------------------------------- */

static int find_builtin(const char *name) {
    for (int i = 0; i < BI_COUNT; i++) {
        if (strcmp(builtin_names[i], name) == 0)
            return i;
    }
    return -1;
}

bool cg_is_builtin(const char *name) {
    return find_builtin(name) >= 0;
}

int cg_call(const char *name) {
    int id = find_builtin(name);
    if (id < 0)
        return emit("CALL fn$%s", name);
    builtin_used[id] = true;
    return emit("CALL $bi$%s", name);
}

/* ---------------------------------------------------------------------------
 * Ridici struktury
 * ------------------------------------------------------------------------- */

int cg_if_start(int *id) {
    *id = label_counter++;
    TRY(emit("PUSHS bool@false"));
    return emit("JUMPIFEQS $else$%d", *id);
}

// Vola se vzdy, i kdyz vetev else chybi
int cg_if_else(int id) {
    TRY(emit("JUMP $endif$%d", id));
    return emit("LABEL $else$%d", id);
}

int cg_if_end(int id) {
    return emit("LABEL $endif$%d", id);
}

int cg_while_start(int *id) {
    *id = label_counter++;
    return emit("LABEL $while$%d", *id);
}

int cg_while_body(int id) {
    TRY(emit("PUSHS bool@false"));
    return emit("JUMPIFEQS $endwhile$%d", id);
}

int cg_while_end(int id) {
    TRY(emit("JUMP $while$%d", id));
    return emit("LABEL $endwhile$%d", id);
}
