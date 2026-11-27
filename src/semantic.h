/**
 * Project : IFJ26 language compiler
 *
 * @brief Function signatures
 * @author xsucham00
 */

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "symtable.h"
#include "vector.h"
#include <stdbool.h>
#include <stddef.h>


// Description of a function (user-defined and built-in)
//
// Parameters of all lists are stored one after another in params, list_sizes gives
// the number of parameters in the individual lists (PARAMLISTS extension). A function
// without a parameter list has an empty list_sizes, def f() has one list
// with zero parameters.
typedef struct
{
    char *name;
    vector_t params;     // data_type; UNKNOWN means any for built-in functions
    vector_t list_sizes; // size_t; number of parameters in each list
    data_type ret_type;  // UNKNOWN until the return type is known
    bool explicit_ret;   // return type declared in the header
    bool builtin;
    size_t body_pos; // position of the function definition in the token buffer (for return type inference)
    bool inferring;  // return type inference is in progress
} func_info_t;

typedef struct
{
    vector_t funcs;       // func_info_t
    struct symtbl *index; // AVL tree of function names, the symbol index points into funcs
} semantic_t;

/**
 * @brief
 * Initializes the context and registers the built-in functions, returns a code from error.h
 */
int semantic_init(semantic_t *sem);

/**
 * @brief
 * Frees the context including all functions
 */
void semantic_free(semantic_t *sem);

/**
 * @brief
 * Finds a function by name, otherwise NULL. The pointer is valid only until
 * the next function is added (see vector.h).
 */
func_info_t *semantic_find_function(const semantic_t *sem, const char *name);

/**
 * @brief
 * Returns the function with the given index (the pointer is valid until the next function is added)
 */
func_info_t *semantic_function_at(const semantic_t *sem, size_t index);

/**
 * @brief
 * Adds a new user-defined function and returns its index
 */
int semantic_begin_function(semantic_t *sem, const char *name, size_t *index);

/**
 * @brief
 * Starts a new (still empty) parameter list of the function with the given index
 */
int semantic_begin_param_list(semantic_t *sem, size_t func);

/**
 * @brief
 * Adds a parameter to the last list of the function with the given index
 */
int semantic_add_param(semantic_t *sem, size_t func, data_type type);

/**
 * @brief
 * Sets the return type of the function with the given index; explicit = declared in the header
 */
void semantic_set_return_type(semantic_t *sem, size_t func, data_type type, bool explicit_ret);

/**
 * @brief
 * Sets the position of the definition of the function with the given index (for return type inference)
 */
void semantic_set_body(semantic_t *sem, size_t func, size_t body_pos);

#endif // SEMANTIC_H
