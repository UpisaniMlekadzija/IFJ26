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
//
// Parametry vsech seznamu jsou ulozeny za sebou v params, list_sizes udava
// pocet parametru v jednotlivych seznamech (rozsireni PARAMLISTS). Funkce
// bez seznamu parametru ma list_sizes prazdny, def f() ma jeden seznam
// s nulou parametru.
typedef struct
{
    char *name;
    vector_t params;     // data_type; UNKNOWN znamena any u vestavenych funkci
    vector_t list_sizes; // size_t; pocet parametru v kazdem seznamu
    data_type ret_type;  // UNKNOWN, dokud neni navratovy typ znam
    bool explicit_ret;   // navratovy typ uveden v hlavicce
    bool builtin;
    size_t body_pos; // TODO: pozice tela funkce v tokenu pr oduhy beh
    bool inferring;  // TODO: odvozeni navratoveho typu
} func_info_t;

typedef struct
{
    vector_t funcs;       // func_info_t
    struct symtbl *index; // TODO: AVL strom funkcu
} semantic_t;

// Inicializuje kontext a zaregistruje vestavene funkce, vraci kod z error.h
int semantic_init(semantic_t *sem);

// Uvolni kontext vcetne vsech funkci
void semantic_free(semantic_t *sem);

// Najde funkci podle jmena, jinak NULL. Ukazatel plati jen do dalsiho
// pridani funkce (viz vector.h).
func_info_t *semantic_find_function(const semantic_t *sem, const char *name);

// Vrati funkci s danym indexem (ukazatel plati do dalsiho pridani funkce)
func_info_t *semantic_function_at(const semantic_t *sem, size_t index);

// Prida novou uzivatelskou funkci a vrati jeji index
int semantic_begin_function(semantic_t *sem, const char *name, size_t *index);

// Zahaji novy (zatim prazdny) seznam parametru funkce s danym indexem
int semantic_begin_param_list(semantic_t *sem, size_t func);

// Prida parametr do posledniho seznamu funkce s danym indexem
int semantic_add_param(semantic_t *sem, size_t func, data_type type);

// Nastavi navratovy typ funkce s danym indexem; explicit = uveden v hlavicce
void semantic_set_return_type(semantic_t *sem, size_t func, data_type type, bool explicit_ret);

// nastavi pozici tela funkce s danym indexem (pro odlozene zpracovani)
void semantic_set_body(semantic_t *sem, size_t func, size_t body_pos);

#endif // SEMANTIC_H
