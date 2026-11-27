/**
 * Project : IFJ26 language compiler
 *
 * @brief Dynamic string interface
 * @author Sava Rakic (xrakic00)
 */

#ifndef DYNAMIC_STRING_H
#define DYNAMIC_STRING_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    char *str;
    size_t length;
    size_t capacity;
} dynamic_string;

/**
 * @brief
 * Initializes an empty dynamic string, returns false on allocation failure.
 */
bool ds_init(dynamic_string *ds);

/**
 * @brief
 * Frees the memory of the dynamic string.
 */
void ds_free(dynamic_string *ds);

/**
 * @brief
 * Appends a character to the end of the string, returns false on allocation failure.
 */
bool ds_append_char(dynamic_string *ds, char c);

#endif
