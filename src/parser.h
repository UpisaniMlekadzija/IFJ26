/**
 * Project : IFJ26 language compiler
 *
 * @brief Syntax analysis interface (recursive descent)
 * @author Michal Suchanek
 */

#ifndef PARSER_H
#define PARSER_H

#include "scanner.h"
#include "semantic.h"
#include "symtable.h"
#include "vector.h"
#include <stdbool.h>
#include <stddef.h>

#ifndef EXT_FUNEXP
#define EXT_FUNEXP 1
#endif
#ifndef EXT_PARAMLISTS
#define EXT_PARAMLISTS 1
#endif
#ifndef EXT_VALMEM
#define EXT_VALMEM 1
#endif

// Token v bufferu parseru. TOKEN_INDENT a TOKEN_DEDENT
typedef struct
{
    token tok;
    bool eol_before;
} ptoken;

// Prekladac je dvoupruchodovy nad ulozenym proudem tokenu:
//  1. pruchod: kompletni syntakticka kontrola + sber signatur funkci
//  2. pruchod: stejna pravidla, navic semanticke akce (rozsahy, typy)
typedef enum
{
    PASS_SIGNATURES = 1,
    PASS_SEMANTIC = 2,
} parser_pass_t;

// Stav parseru sdileny s precedencni analyzou vyrazu (PSA)
typedef struct
{
    vector_t tokens;     // ptoken; cely vstup vc. INDENT / DEDENT
    size_t pos;          // index aktualniho tokenu
    const ptoken *cur;   // aktualni token
    parser_pass_t pass;  // aktualni pruchod
    semantic_t sem;      // signatury funkci (vc. vestavenych)
    size_t reg_func;     // 1. pruchod: index registrovane funkce, jinak VECTOR_NPOS
    vector_t scopes;     // 2. pruchod: zasobnik rozsahu platnosti (struct symtbl *)
    int main_count;      // pocet funkci s anotaci @main
    int deferred;        // prvni semanticka chyba nalezena v 1. pruchodu
    func_info_t *cur_fn; // druhy pruchod, prave zpracovana funkce
    int inferring;       // probiha odvozeni navratoveho typu
    int block_depth;
} parser_t;

// Vysledek bloku
typedef struct
{
    data_type type; // typ vysledku (UNIT u prikazu bez hodnoty)
    bool returns;   // vsechny cesty konci prikazem return
    bool if_value;  // konci if, jehoz vetve nejsou vsechny Unit
    bool has_value;
} block_result_t;

// Provede analyzu celeho programu ze stdin, vraci kod z error.h
int parse_program(void);

// Posune se na dalsi token
int parser_advance(parser_t *p);

// Nahled na nasledujici token bez posunu (PSA: rozpoznani volani id '(')
const ptoken *parser_peek(const parser_t *p);

// Probiha pruchod se semantickymi akcemi?
bool parser_semantic(const parser_t *p);

// Najde promennou od nejvnitrnejsiho rozsahu, jinak NULL
symbol *parser_find_var(parser_t *p, const char *name);

// <call> -> IDENTIFIER <arg_lists> (pravidlo 48); vola PSA (E6).
int parser_parse_call(parser_t *p, const char *name, data_type *type);

// Odvodi navratovy typ funkce bez uvedeneho typu (2. pruchod, na pozadani).
// Rekurze bez uvedeneho typu vrati SEM_ERROR_TYPE.
int parser_infer_return(parser_t *p, func_info_t *fn);

#endif // PARSER_H