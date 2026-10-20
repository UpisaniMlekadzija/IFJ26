/**
 * Project : IFJ26 language compiler
 *
 * @brief Precedence syntax analysis of expressions interface
 * @author Michal Suchanek
 */

#ifndef PSA_H
#define PSA_H

#include "parser.h"
#include "symtable.h"

// Zpracuje vyraz od aktualniho tokenu precedencni analyzou a do type vrati
// jeho vysledny typ. Konci na prvnim tokenu, ktery do vyrazu nepatri
// (EOL, then, do, carka, ')' bez parove '(' ve vyrazu, ...); ten nespotrebuje.
//
// Prekladac je jednopruchodovy: pri kazde redukci se hned provede semanticka
// akce (kontrola a odvozeni typu) a na stejnem miste se bude generovat kod.
// Redukce vznikaji v postfixovem poradi, coz odpovida zasobnikovym
// instrukcim IFJcode26 (PUSHS, ADDS, LTS, ...).
int parse_expression(parser_t *p, data_type *type);

#endif // PSA_H
