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

/**
 * @brief
 * Parses an expression starting at the current token and stores its type.
 */
int parse_expression(parser_t *p, data_type *type);

/**
 * @brief
 * Parses an expression whose first identifier has already been read.
 */
int parse_expression_rest(parser_t *p, const ptoken *first, data_type *type);

#endif // PSA_H
