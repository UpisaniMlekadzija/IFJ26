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
 * Generator life cycle
 * ------------------------------------------------------------------------- */

/**
 * @brief
 * Initializes the generator (before parse_program)
 */
int cg_init(void);

/**
 * @brief
 * Prints the whole generated program to out (only after successful analysis)
 */
int cg_output(FILE *out);

/**
 * @brief
 * Frees the memory of the generator (always, even on error)
 */
void cg_free(void);

/* ---------------------------------------------------------------------------
 * Functions
 * ------------------------------------------------------------------------- */

/**
 * @brief
 * Start of a function definition; is_main = @main annotation, returns_unit = the header
 * explicitly declares return type Unit (the result is then discarded and () is returned)
 */
int cg_function_start(const char *name, bool is_main, bool returns_unit);

/**
 * @brief
 * Function parameter in the order from the header (called after cg_function_start)
 */
int cg_function_param(const char *name);

/**
 * @brief
 * End of a function; the result of the body is on top of the data stack
 */
int cg_function_end(void);

/**
 * @brief
 * Return statement; has_value = false for a bare return (returns ())
 */
int cg_return(bool has_value);

/* ---------------------------------------------------------------------------
 * Blocks (scopes of variables)
 * ------------------------------------------------------------------------- */

/**
 * @brief
 * Starts a block whose variables stop being visible at its end.
 */
int cg_block_start(void);

/**
 * @brief
 * Ends a block, its variables stop being visible.
 */
int cg_block_end(void);

/* ---------------------------------------------------------------------------
 * Variables and statements
 * ------------------------------------------------------------------------- */

/**
 * @brief
 * Variable definition (val / var); the initial value is on the stack.
 * The variable is visible only after this call.
 */
int cg_var_def(const char *name);

/**
 * @brief
 * Assignment to a variable; the value is on the stack
 */
int cg_assign(const char *name);

/**
 * @brief
 * Discards the value on top of the stack
 */
int cg_discard(void);

/* ---------------------------------------------------------------------------
 * Expressions(called by PSA,postfix order)
 * ------------------------------------------------------------------------- */

/**
 * @brief
 * Pushes the value of a literal token onto the stack.
 */
int cg_push_literal(const token *tok);

/**
 * @brief
 * Pushes the value of a variable onto the stack.
 */
int cg_push_var(const char *name);

/**
 * @brief
 * Pushes the Unit value () onto the stack.
 */
int cg_push_unit(void);

/**
 * @brief
 * left and right are types of operands (Int -> Double conversion inside)
 */
int cg_binary_op(token_type op, data_type left, data_type right);

/**
 * @brief
 * Negates the numeric value on top of the stack.
 */
int cg_unary_minus(data_type type);

/**
 * @brief
 * Negates the Boolean value on top of the stack.
 */
int cg_not(void);

/**
 * @brief
 * Generates the short-circuit jump after the left operand of && or ||.
 */
int cg_logic_left(token_type op, int *id);

/**
 * @brief
 * Generates the label after the right operand of && or ||.
 */
int cg_logic_end(int id);

/**
 * @brief
 * Converts the Int value on top of the stack to Double.
 */
int cg_int_to_double(void);

/* ---------------------------------------------------------------------------
 * Function calls
 * ------------------------------------------------------------------------- */

/**
 * @brief
 * Is name a built-in function of IFJ26 (print, readInt, ...)?
 */
bool cg_is_builtin(const char *name);

/**
 * @brief
 * Generates a call of a user-defined or built-in function, the arguments are on the stack.
 */
int cg_call(const char *name);

/**
 * @brief
 * VALMEM member (length, toInt, toString, floor) applied to value on top
 */
int cg_member(const char *name, data_type recv);

/* ---------------------------------------------------------------------------
 * Control structures (the condition is a bool value on the stack)
 * ------------------------------------------------------------------------- */
/**
 * @brief
 * Generates the jump to the else branch if the condition is false.
 */
int cg_if_start(int *id);

/**
 * @brief
 * Ends the then branch and starts the else branch.
 */
int cg_if_else(int id);

/**
 * @brief
 * Generates the label ending the if statement.
 */
int cg_if_end(int id);

/**
 * @brief
 * Generates the label at the start of the loop before the condition.
 */
int cg_while_start(int *id);

/**
 * @brief
 * Generates the jump out of the loop if the condition is false.
 */
int cg_while_body(int id);

/**
 * @brief
 * Generates the jump back to the condition and the label ending the loop.
 */
int cg_while_end(int id);

#endif // CODEGEN_H
