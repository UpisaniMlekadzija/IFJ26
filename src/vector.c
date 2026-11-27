/**
 * Project : IFJ26 language compiler
 *
 * @brief Implementation of generic dynamic array
 * @author Sava Rakic (xrakic00)
 */

#include "vector.h"
#include <stdlib.h>
#include <string.h>

#define VECTOR_INIT_CAPACITY 8

/**
 * @brief
 * Doubles the capacity of the array
 */
static bool vector_grow(vector_t *vec)
{
    size_t new_cap = (vec->capacity == 0) ? VECTOR_INIT_CAPACITY : vec->capacity * 2;
    // Protection against overflow of the capacity and of the size in bytes
    if (new_cap < vec->capacity || new_cap > SIZE_MAX / vec->item_size)
    {
        return false;
    }
    void *new_data = realloc(vec->data, new_cap * vec->item_size);
    if (!new_data)
    {
        return false;
    }
    vec->data = new_data;
    vec->capacity = new_cap;
    return true;
}

/**
 * @brief
 * Initializes an empty vector of items of the given size.
 */
bool vector_init(vector_t *vec, size_t item_size)
{
    if (!vec || item_size == 0)
    {
        return false;
    }
    vec->data = NULL;
    vec->item_size = item_size;
    vec->size = 0;
    vec->capacity = 0;
    return true;
}

/**
 * @brief
 * Frees the data of the vector.
 */
void vector_free(vector_t *vec)
{
    if (!vec)
    {
        return;
    }
    free(vec->data);
    vec->data = NULL;
    vec->size = 0;
    vec->capacity = 0;
}

/**
 * @brief
 * Calls destroy on every item (from the top) and then frees the vector.
 */
void vector_free_with(vector_t *vec, void (*destroy)(void *item))
{
    if (!vec)
    {
        return;
    }
    if (destroy)
    {
        for (size_t i = vec->size; i > 0; i--)
        {
            destroy((char *)vec->data + ((i - 1) * vec->item_size));
        }
    }
    vector_free(vec);
}

/**
 * @brief
 * Removes all items without freeing the memory.
 */
void vector_clear(vector_t *vec)
{
    if (vec)
    {
        vec->size = 0;
    }
}

/**
 * @brief
 * Appends a copy of the item to the end of the vector.
 */
bool vector_push(vector_t *vec, const void *item)
{
    if (!vec || !item)
    {
        return false;
    }
    if (vec->size == vec->capacity && !vector_grow(vec))
    {
        return false;
    }
    char *dest = (char *)vec->data + (vec->size * vec->item_size);
    memcpy(dest, item, vec->item_size);
    vec->size++;
    return true;
}

/**
 * @brief
 * Removes the last item and copies it to out_item if it is not NULL.
 */
bool vector_pop(vector_t *vec, void *out_item)
{
    if (!vec || vec->size == 0)
    {
        return false;
    }
    vec->size--;
    if (out_item)
    {
        char *src = (char *)vec->data + (vec->size * vec->item_size);
        memcpy(out_item, src, vec->item_size);
    }
    return true;
}

/**
 * @brief
 * Returns a pointer to the last item, or NULL if the vector is empty.
 */
void *vector_top(const vector_t *vec)
{
    if (!vec || vec->size == 0)
    {
        return NULL;
    }
    return (char *)vec->data + ((vec->size - 1) * vec->item_size);
}

/**
 * @brief
 * Returns a pointer to the item at the given index, or NULL if it is out of range.
 */
void *vector_at(const vector_t *vec, size_t index)
{
    if (!vec || index >= vec->size)
    {
        return NULL;
    }
    return (char *)vec->data + (index * vec->item_size);
}

/**
 * @brief
 * Inserts a copy of the item at the given index and shifts the following items.
 */
bool vector_insert_at(vector_t *vec, size_t index, const void *item)
{
    if (!vec || !item || index > vec->size)
    {
        return false;
    }
    if (vec->size == vec->capacity && !vector_grow(vec))
    {
        return false;
    }
    char *base = (char *)vec->data;
    if (index < vec->size)
    {
        memmove(base + (index + 1) * vec->item_size,
                base + index * vec->item_size,
                (vec->size - index) * vec->item_size);
    }
    memcpy(base + index * vec->item_size, item, vec->item_size);
    vec->size++;
    return true;
}

/**
 * @brief
 * Returns the index of the last item for which pred returns true, otherwise VECTOR_NPOS.
 */
size_t vector_find_last(const vector_t *vec, bool (*pred)(const void *item))
{
    if (!vec || !pred)
    {
        return VECTOR_NPOS;
    }
    for (size_t i = vec->size; i > 0; i--)
    {
        if (pred((char *)vec->data + ((i - 1) * vec->item_size)))
        {
            return i - 1;
        }
    }
    return VECTOR_NPOS;
}

/**
 * @brief
 * Returns true if the vector is empty.
 */
bool vector_is_empty(const vector_t *vec)
{
    return !vec || vec->size == 0;
}

/**
 * @brief
 * Returns the number of items in the vector.
 */
size_t vector_size(const vector_t *vec)
{
    return vec ? vec->size : 0;
}