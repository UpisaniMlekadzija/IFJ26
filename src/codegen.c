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
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

static dynamic_string code;      // vygenerovany kod funkci
static char *main_name = NULL;   // funkce s anotaci @main
static bool initialized = false;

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

    bool ok = append_str(&code, line) && ds_append_char(&code, '\n');
    free(line);
    return ok ? OK : INT_ERROR;
}

/* ---------------------------------------------------------------------------
 * Zivotni cyklus generatoru
 * ------------------------------------------------------------------------- */

int cg_init(void) {
    if (!ds_init(&code))
        return INT_ERROR;
    main_name = NULL;
    initialized = true;
    return OK;
}

int cg_output(FILE *out) {
    fprintf(out, ".IFJcode26\n");
    if (main_name != NULL)
        fprintf(out, "CALL fn$%s\n", main_name);
    fprintf(out, "EXIT int@0\n");
    if (initialized)
        fputs(code.str, out);
    return ferror(out) ? INT_ERROR : OK;
}

void cg_free(void) {
    if (initialized)
        ds_free(&code);
    free(main_name);
    main_name = NULL;
    initialized = false;
}

/* ---------------------------------------------------------------------------
 * Funkce
 * ------------------------------------------------------------------------- */

int cg_function_start(const char *name, bool is_main, bool returns_unit) {
    (void)returns_unit;
    if (is_main) {
        free(main_name);
        main_name = malloc(strlen(name) + 1);
        if (main_name == NULL)
            return INT_ERROR;
        strcpy(main_name, name);
    }
    int res = emit("\nLABEL fn$%s", name);
    if (res == OK)
        res = emit("CREATEFRAME");
    if (res == OK)
        res = emit("PUSHFRAME");
    return res;
}

int cg_function_param(const char *name) {
    (void)name;
    return OK;
}

int cg_function_end(void) {
    int res = emit("POPFRAME");
    if (res == OK)
        res = emit("RETURN");
    return res;
}

int cg_return(bool has_value) {
    // TODO
    (void)has_value;
    return OK;
}

/* ---------------------------------------------------------------------------
 * Bloky
 * ------------------------------------------------------------------------- */

int cg_block_start(void) {
    return OK;
}

int cg_block_end(void) {
    // TODO
    return OK;
}

/* ---------------------------------------------------------------------------
 * Promenne a prikazy
 * ------------------------------------------------------------------------- */

int cg_var_def(const char *name) {
    // TODO
    (void)name;
    return OK;
}

int cg_assign(const char *name) {
    // TODO
    (void)name;
    return OK;
}

int cg_discard(void) {
    // TODO
    return OK;
}

/* ---------------------------------------------------------------------------
 * Volani funkci
 * ------------------------------------------------------------------------- */

bool cg_is_builtin(const char *name) {
    (void)name;
    return false;
}

int cg_call(const char *name) {
    // TODO
    (void)name;
    return OK;
}

/* ---------------------------------------------------------------------------
 * Ridici struktury
 * ------------------------------------------------------------------------- */

int cg_if_start(int *id) {
    // TODO
    *id = 0;
    return OK;
}

int cg_if_else(int id) {
    // TODO
    (void)id;
    return OK;
}

int cg_if_end(int id) {
    // TODO
    (void)id;
    return OK;
}

int cg_while_start(int *id) {
    // TODO
    *id = 0;
    return OK;
}

int cg_while_body(int id) {
    // TODO
    (void)id;
    return OK;
}

int cg_while_end(int id) {
    // TODO
    (void)id;
    return OK;
}
