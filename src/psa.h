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

int parse_expression(parser_t *p, data_type *type);

int parse_expression_rest(parser_t *p, const ptoken *first, data_type *type);

#endif // PSA_H
