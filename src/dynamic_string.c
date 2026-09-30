/**
 * Project : IFJ26 language compiler
 *
 * @brief Implementation of dynamic string
 * @author Sava Rakic (xrakic00)
 */

#include "dynamic_string.h"
#include <stdlib.h>

#define INITIAL_CAPACITY 32

bool ds_init(dynamic_string *ds) {
    ds->str = malloc(INITIAL_CAPACITY);
    if (!ds->str) return false;
    ds->str[0] = '\0';
    ds->length = 0;
    ds->capacity = INITIAL_CAPACITY;
    return true;
}

void ds_free(dynamic_string *ds) {
    if (ds->str) {
        free(ds->str);
        ds->str = NULL;
    }
    ds->length = 0;
    ds->capacity = 0;
}

bool ds_append_char(dynamic_string *ds, char c) {
    if (ds->length + 1 >= ds->capacity) {
        size_t new_capacity = ds->capacity * 2;
        char *new_str = realloc(ds->str, new_capacity);
        if (!new_str) return false;
        ds->str = new_str;
        ds->capacity = new_capacity;
    }
    ds->str[ds->length] = c;
    ds->length++;
    ds->str[ds->length] = '\0';
    return true;
}
