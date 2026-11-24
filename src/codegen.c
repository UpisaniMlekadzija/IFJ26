/**
 * Project : IFJ26 language compiler
 *
 * @brief Code generator (IFJcode26)
 * @author Sava Rakic (xrakic00), Matej Stefan (xstefam00)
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

// Visible variable: name in source -> unique name in IFJcode26 (shadowing)
typedef struct {
    char *name;
    char *uniq; // points to locals
} binding;

static vector_t bindings;        // binding: stack of visible variables
static vector_t scope_marks;     // size_t: size of bindings at start of block
static int var_counter =0;       // suffix of unique names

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
    BI_READ_BOOL,
    BI_IDIV, // internal: integer division rounded towards zero
    BI_FLOOR, // internal: Double member .floor (VALMEM)
    BI_COUNT
} builtin_id;

static const char *builtin_names[BI_COUNT] = {
    "print", "readLine", "readInt", "readDouble", "toStr",
    "toInt", "strLength", "subStr", "ord", "chr", "readBoolean",
    "$idiv", // not a valid identifier
    "$floor"
};

// Kod vestavenych funkci; stejna konvence jako uzivatelske funkce.
// toInt, strLength a chr nemaju podprogram, generuju se primo v cg_call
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

    /* Taken from previous version (IFJ25), modified: empty string at EOF */
    [BI_READ_LINE] =
        "LABEL $bi$readLine\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@v\n"
        "DEFVAR LF@t\n"
        "READ LF@v string\n"
        "TYPE LF@t LF@v\n"
        "JUMPIFNEQ $bi$readLine$ok LF@t string@nil\n"
        "MOVE LF@v string@\n"
        "LABEL $bi$readLine$ok\n"
        "PUSHS LF@v\n"
        "POPFRAME\n"
        "RETURN\n",

    [BI_READ_DOUBLE] =
        "LABEL $bi$readDouble\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@v\n"
        "DEFVAR LF@t\n"
        "READ LF@v float\n"
        "TYPE LF@t LF@v\n"
        "JUMPIFNEQ $bi$readDouble$ok LF@t string@nil\n"
        "MOVE LF@v float@0x0p+0\n"
        "LABEL $bi$readDouble$ok\n"
        "PUSHS LF@v\n"
        "POPFRAME\n"
        "RETURN\n",
    
    [BI_READ_BOOL] =
        "LABEL $bi$readBoolean\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@v\n"
        "DEFVAR LF@t\n"
        "READ LF@v bool\n"
        "TYPE LF@t LF@v\n"
        "JUMPIFNEQ $bi$readBoolean$ok LF@t string@nil\n"
        "MOVE LF@v bool@false\n"
        "LABEL $bi$readBoolean$ok\n"
        "PUSHS LF@v\n"
        "POPFRAME\n"
        "RETURN\n",

    /* Taken from previous version (IFJ25), modified: conversion by type of value */
    [BI_TO_STR] =
        "LABEL $bi$toStr\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@v\n"
        "DEFVAR LF@t\n"
        "POPS LF@v\n"
        "TYPE LF@t LF@v\n"
        "JUMPIFEQ $bi$toStr$int LF@t string@int\n"
        "JUMPIFEQ $bi$toStr$float LF@t string@float\n"
        "JUMPIFEQ $bi$toStr$nil LF@t string@nil\n"
        "JUMPIFEQ $bi$toStr$bool LF@t string@bool\n"
        "JUMP $bi$toStr$end\n"
        "LABEL $bi$toStr$int\n"
        "INT2STR LF@v LF@v\n"
        "JUMP $bi$toStr$end\n"
        "LABEL $bi$toStr$float\n"
        "FLOAT2STR LF@v LF@v\n"
        "JUMP $bi$toStr$end\n"
        "LABEL $bi$toStr$nil\n"
        "MOVE LF@v string@()\n"
        "JUMP $bi$toStr$end\n"
        "LABEL $bi$toStr$bool\n"
        "JUMPIFEQ $bi$toStr$true LF@v bool@true\n"
        "MOVE LF@v string@false\n"
        "JUMP $bi$toStr$end\n"
        "LABEL $bi$toStr$true\n"
        "MOVE LF@v string@true\n"
        "LABEL $bi$toStr$end\n"
        "PUSHS LF@v\n"
        "POPFRAME\n"
        "RETURN\n",

    /* Taken from previous version (IFJ25), modified: error 40 instead of clamping */
    [BI_SUB_STR] =
        "LABEL $bi$subStr\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@s\n"
        "DEFVAR LF@b\n"
        "DEFVAR LF@e\n"
        "DEFVAR LF@len\n"
        "DEFVAR LF@c\n"
        "DEFVAR LF@r\n"
        "POPS LF@e\n"
        "POPS LF@b\n"
        "POPS LF@s\n"
        "STRLEN LF@len LF@s\n"
        "LT LF@c LF@b int@0\n"
        "JUMPIFEQ $bi$subStr$err LF@c bool@true\n"
        "LT LF@c LF@e int@0\n"
        "JUMPIFEQ $bi$subStr$err LF@c bool@true\n"
        "GT LF@c LF@b LF@e\n"
        "JUMPIFEQ $bi$subStr$err LF@c bool@true\n"
        "LT LF@c LF@b LF@len\n"
        "JUMPIFEQ $bi$subStr$err LF@c bool@false\n"
        "GT LF@c LF@e LF@len\n"
        "JUMPIFEQ $bi$subStr$err LF@c bool@true\n"
        "MOVE LF@r string@\n"
        "LABEL $bi$subStr$loop\n"
        "JUMPIFEQ $bi$subStr$done LF@b LF@e\n"
        "GETCHAR LF@c LF@s LF@b\n"
        "CONCAT LF@r LF@r LF@c\n"
        "ADD LF@b LF@b int@1\n"
        "JUMP $bi$subStr$loop\n"
        "LABEL $bi$subStr$done\n"
        "PUSHS LF@r\n"
        "POPFRAME\n"
        "RETURN\n"
        "LABEL $bi$subStr$err\n"
        "EXIT int@40\n",

    /* Taken from previous version (IFJ25), modified: -1 instead of error */
    [BI_ORD] =
        "LABEL $bi$ord\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@s\n"
        "DEFVAR LF@i\n"
        "DEFVAR LF@len\n"
        "DEFVAR LF@c\n"
        "POPS LF@i\n"
        "POPS LF@s\n"
        "STRLEN LF@len LF@s\n"
        "LT LF@c LF@i int@0\n"
        "JUMPIFEQ $bi$ord$bad LF@c bool@true\n"
        "LT LF@c LF@i LF@len\n"
        "JUMPIFEQ $bi$ord$bad LF@c bool@false\n"
        "STRI2INT LF@c LF@s LF@i\n"
        "PUSHS LF@c\n"
        "POPFRAME\n"
        "RETURN\n"
        "LABEL $bi$ord$bad\n"
        "PUSHS int@-1\n"
        "POPFRAME\n"
        "RETURN\n",

    /* IDIV rounds down, IFJ26 towards zero: with nonzero remainder and
     * different signs of operands the result is increased by 1 */
    [BI_IDIV] =
        "LABEL $bi$idiv\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@a\n"
        "DEFVAR LF@b\n"
        "DEFVAR LF@q\n"
        "DEFVAR LF@t\n"
        "DEFVAR LF@x\n"
        "POPS LF@b\n"
        "POPS LF@a\n"
        "IDIV LF@q LF@a LF@b\n"
        "MUL LF@t LF@q LF@b\n"
        "JUMPIFEQ $bi$idiv$end LF@t LF@a\n"
        "LT LF@t LF@a int@0\n"
        "LT LF@x LF@b int@0\n"
        "JUMPIFEQ $bi$idiv$end LF@t LF@x\n"
        "ADD LF@q LF@q int@1\n"
        "LABEL $bi$idiv$end\n"
        "PUSHS LF@q\n"
        "POPFRAME\n"
        "RETURN\n",

    /* FLOAT2INT truncates towards zero, for negative non-integer value
     * the result is decreased by 1 */
    [BI_FLOOR] =
        "LABEL $bi$$floor\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@x\n"
        "DEFVAR LF@f\n"
        "DEFVAR LF@c\n"
        "POPS LF@x\n"
        "FLOAT2INT LF@f LF@x\n"
        "INT2FLOAT LF@f LF@f\n"
        "LT LF@c LF@x LF@f\n"
        "JUMPIFEQ $bi$floor$end LF@c bool@false\n"
        "SUB LF@f LF@f float@0x1p+0\n"
        "LABEL $bi$floor$end\n"
        "PUSHS LF@f\n"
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

static void free_binding_item(void *item){
    free(((binding *)item)->name);
}

/* Creates new variable name$n of the function and makes it visible as name */
static int declare_local(const char *name, char **stored){
    int len= snprintf(NULL, 0, "%s$%d", name, var_counter);
    *stored = malloc((size_t)len + 1);
    if(*stored == NULL)
        return INT_ERROR;
    snprintf(*stored, (size_t)len + 1, "%s$%d", name, var_counter++);
    if(!vector_push(&locals, stored)){
        free(*stored);
        return INT_ERROR;
    }

    binding b ={str_dup(name), *stored};
    if(b.name == NULL || !vector_push(&bindings, &b)){
        free(b.name);
        return INT_ERROR;
    }
    return OK;
}

/* Unique name of the innermost visible variable name */
static const char *lookup(const char *name){
    for(size_t i = vector_size(&bindings); i > 0; i--){
        binding *b= VECTOR_AT_AS(&bindings, i - 1, binding);
        if(strcmp(b->name, name) == 0)
            return b->uniq;
    }
    return NULL;
}

// Uvolni stav prave generovane funkce
static void function_state_free(void) {
    vector_free_with(&locals, free_str_item);
    vector_free(&params);
    vector_free_with(&bindings, free_binding_item);
    vector_free(&scope_marks);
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
    vector_init(&bindings, sizeof(binding));
    vector_init(&scope_marks, sizeof(size_t));
    var_counter= 0;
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

int cg_block_start(void){
    size_t mark =vector_size(&bindings);
    return vector_push(&scope_marks, &mark) ? OK : INT_ERROR;
}

/* Variables of the block stop being visible (DEFVAR stays in prolog) */
int cg_block_end(void){
    size_t mark;
    if(!vector_pop(&scope_marks, &mark))
        return INT_ERROR;
    binding b;
    while(vector_size(&bindings) > mark && vector_pop(&bindings, &b)){
        free(b.name);
    }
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

int cg_assign(const char *name){
    const char *uniq= lookup(name);
    if(uniq == NULL)
        return INT_ERROR;
    return emit("POPS LF@%s", uniq);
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
    const char *uniq =lookup(name);
    if(uniq == NULL)
        return INT_ERROR;
    return emit("PUSHS LF@%s", uniq);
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
        if(left==INT){
            builtin_used[BI_IDIV]= true;
            return emit("CALL $bi$idiv");
        }
        return emit("DIVS");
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

int cg_logic_left(token_type op, int *id){
    *id = label_counter++;
    TRY(emit("POPS GF@%%r"));
    TRY(emit("PUSHS GF@%%r"));
    TRY(emit("PUSHS GF@%%r"));
    TRY(emit(op == TOKEN_AND ? "PUSHS bool@false" : "PUSHS bool@true"));
    TRY(emit("JUMPIFEQS $logic$%d", *id));
    return emit("POPS GF@%%trash");
}

int cg_logic_end(int id){
    return emit("LABEL $logic$%d", id);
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

/* toInt, chr and strLength are generated directly, no subroutine needed */
int cg_call(const char *name) {
    int id =find_builtin(name);
    if(id < 0 || id==BI_IDIV){
        return emit("CALL fn$%s", name);
    }
    if(id == BI_TO_INT){
        return emit("FLOAT2INTS");
    }
    if(id == BI_CHR){
        return emit("INT2CHARS");
    }
    if(id == BI_STR_LENGTH){
        int res= emit("POPS GF@%%r");
        if(res == OK)
            res = emit("STRLEN GF@%%r GF@%%r");
        if(res == OK)
            res=emit("PUSHS GF@%%r");
        return res;
    }

    builtin_used[id]= true;
    return emit("CALL $bi$%s", name);
}

/* VALMEM: member is the same as call of builtin function with one argument */
int cg_member(const char *name, data_type recv){
    (void)recv; // toStr converts by type of value at runtime
    if(strcmp(name, "toString") == 0)
        return cg_call("toStr");
    if(strcmp(name, "length") == 0)
        return cg_call("strLength");
    if(strcmp(name, "floor") == 0)
        return cg_call("$floor");
    if(strcmp(name, "toInt") == 0)
        return cg_call("toInt");
    return INT_ERROR;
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
