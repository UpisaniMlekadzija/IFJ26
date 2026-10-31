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

// Popis funkce (uzivatelske i vestavene)
typedef struct
{
    char *name;
    vector_t params;    // data_type; UNKNOWN znamena any u vestavenych funkci
    data_type ret_type; // UNKNOWN, dokud neni navratovy typ znam
    bool builtin;
} func_info_t;

typedef struct
{
    vector_t funcs; // func_info_t
} semantic_t;

// Inicializuje kontext a zaregistruje vestavene funkce, vraci kod z error.h
int semantic_init(semantic_t *sem);

// Uvolni kontext vcetne vsech funkci
void semantic_free(semantic_t *sem);

// Najde funkci podle jmena, jinak NULL. Ukazatel plati jen do dalsiho
// pridani funkce (viz vector.h).
func_info_t *semantic_find_function(const semantic_t *sem, const char *name);

// Prida novou uzivatelskou funkci a vrati jeji index
int semantic_begin_function(semantic_t *sem, const char *name, size_t *index);

// Prida parametr funkci s danym indexem
int semantic_add_param(semantic_t *sem, size_t func, data_type type);

// Nastavi navratovy typ funkce s danym indexem
void semantic_set_return_type(semantic_t *sem, size_t func, data_type type);

#endif // SEMANTIC_H
