/**
 * Project : IFJ26 language compiler
 *
 * @brief Symtable interface
 * @author Martin Koval (xkovalm00)
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>
#include <stddef.h>

// type of data
typedef enum
{
    INT,
    DOUBLE,
    STRING,
    UNIT,
    BOOL,   // for BOOLTHEN ext
    UNKNOWN // type not inferred yet (e.g. call of a function defined later)
} data_type;

// type of identifier
typedef enum
{
    VAR,
    VAL,
    FUNCTION
} id_type;

// symbol stucture
typedef struct Symbol
{
    char *name;                     // symbol name
    data_type Dtype;                // symbol data type 
    id_type IDtype;                 // symbol identifier type
    size_t index;
    int number_of_parameters;       // for functions only, else 0
    data_type *FCE_parameter_types; // array of types with a lenght of number_of_parameters
} symbol;

// symtable opaque structure
struct symtbl;

// initialization of symtable
struct symtbl *init_symtable(void);

// destruction of symtable
void kill_symtable(struct symtbl **stbl);

// insert symbol
bool insert_symbol(struct symtbl *stbl, symbol *sym);

// search for symbol using its name
symbol *search_symbol(struct symtbl *stbl, const char *name);

// delete symbol using its name
bool delete_symbol(struct symtbl *stbl, const char *name);

#endif