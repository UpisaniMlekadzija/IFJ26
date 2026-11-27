/**
 * Project : IFJ26 language compiler
 *
 * @brief Code generator interface (IFJcode26)
 * @author Sava Rakic (xrakic00)
 *
 */

#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include "scanner.h"
#include "symtable.h"

/* ---------------------------------------------------------------------------
 * Zivotni cyklus generatoru
 * ------------------------------------------------------------------------- */

// Inicializuje generator (pred parse_program)
int cg_init(void);

// Vypise cely vygenerovany program do out (az po uspesne analyze)
int cg_output(FILE *out);

// Uvolni pamet generatoru (vzdy, i pri chybe)
void cg_free(void);

/* ---------------------------------------------------------------------------
 * Funkce
 * ------------------------------------------------------------------------- */

// Zacatek definice funkce; is_main = anotace @main, returns_unit = v hlavicce
// je explicitne navratovy typ Unit (vysledek se pak zahodi a vraci se ())
int cg_function_start(const char *name, bool is_main, bool returns_unit);

// Parametr funkce v poradi z hlavicky (vola se po cg_function_start)
int cg_function_param(const char *name);

// Konec funkce; vysledek tela je na vrcholu datoveho zasobniku
int cg_function_end(void);

// Prikaz return; has_value = false pro samostatny return (vraci ())
int cg_return(bool has_value);

/* ---------------------------------------------------------------------------
 * Bloky (rozsahy platnosti promennych)
 * ------------------------------------------------------------------------- */

int cg_block_start(void);
int cg_block_end(void);

/* ---------------------------------------------------------------------------
 * Promenne a prikazy
 * ------------------------------------------------------------------------- */

// Definice promenne (val / var); inicializacni hodnota je na zasobniku.
// Promenna je viditelna az po tomto volani.
int cg_var_def(const char *name);

// Prirazeni do promenne; hodnota je na zasobniku
int cg_assign(const char *name);

// Zahozeni hodnoty na vrcholu zasobniku
int cg_discard(void);

/* ---------------------------------------------------------------------------
 * Expressions(called by PSA,postfix order)
 * ------------------------------------------------------------------------- */

int cg_push_literal(const token *tok);
int cg_push_var(const char *name);
int cg_push_unit(void);

// left and right are types of operands (Int -> Double conversion inside)
int cg_binary_op(token_type op, data_type left, data_type right);
int cg_unary_minus(data_type type);
int cg_not(void);
int cg_logic_left(token_type op, int *id);
int cg_logic_end(int id);
int cg_int_to_double(void);

/* ---------------------------------------------------------------------------
 * Volani funkci
 * ------------------------------------------------------------------------- */

// Je name vestavena funkce IFJ26 (print, readInt, ...)?
bool cg_is_builtin(const char *name);

int cg_call(const char *name);

// VALMEM member (length, toInt, toString, floor) applied to value on top
int cg_member(const char *name, data_type recv);

/* ---------------------------------------------------------------------------
 * Ridici struktury (podminka je hodnota typu bool na zasobniku)
 * ------------------------------------------------------------------------- */
int cg_if_start(int *id);
int cg_if_else(int id);
int cg_if_end(int id);

int cg_while_start(int *id);
int cg_while_body(int id);
int cg_while_end(int id);

#endif // CODEGEN_H
