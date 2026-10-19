/**
 * Project : IFJ26 language compiler
 *
 * @brief Syntax analysis interface (recursive descent)
 * @author Michal Suchanek
 */

#ifndef PARSER_H
#define PARSER_H

#include "scanner.h"
#include "symtable.h"
#include "vector.h"
#include <stdbool.h>

// Stav parseru sdileny s precedencni analyzou vyrazu (PSA)
typedef struct
{
    token cur;                // aktualni token
    token next;               // token nacteny dopredu (platny jen pri has_next)
    bool has_next;
    int line_indent;          // odsazeni aktualniho logickeho radku
    int paren_depth;          // hloubka zanoreni kulatych zavorek
    bool eol_skipped;         // posledni posun preskocil konec radku uvnitr zavorek
    struct symtbl *functions; // globalni tabulka funkci
    vector_t scopes;          // zasobnik rozsahu platnosti (struct symtbl *)
    int main_count;           // pocet funkci s anotaci @main
} parser_t;

// Provede syntaktickou analyzu celeho programu ze stdin, vraci kod z error.h
int parse_program(void);

// Posune se na dalsi token. Uvnitr zavorek preskakuje konce radku
// (nastavi eol_skipped) a kontroluje odsazeni pokracovacich radku.
int parser_advance(parser_t *p);

// Nahled na nasledujici token bez posunu. Konce radku uvnitr zavorek
// zde preskakovany nejsou.
int parser_peek(parser_t *p, const token **out);

// Najde promennou (vc. parametru) od nejvnitrnejsiho rozsahu, jinak NULL
symbol *parser_find_var(parser_t *p, const char *name);

#endif // PARSER_H
