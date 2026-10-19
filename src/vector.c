#include "vector.h"
#include <stdlib.h>
#include <string.h>

#define VECTOR_INIT_CAPACITY 8

// Zvetseni kapacity pole na dvojnasobek
static bool vector_grow(vector_t *vec)
{
    size_t new_cap = (vec->capacity == 0) ? VECTOR_INIT_CAPACITY : vec->capacity * 2;
    // Ochrana proti preteceni kapacity i velikosti v bajtech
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

void vector_clear(vector_t *vec)
{
    if (vec)
    {
        vec->size = 0;
    }
}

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

void *vector_top(const vector_t *vec)
{
    if (!vec || vec->size == 0)
    {
        return NULL;
    }
    return (char *)vec->data + ((vec->size - 1) * vec->item_size);
}

void *vector_at(const vector_t *vec, size_t index)
{
    if (!vec || index >= vec->size)
    {
        return NULL;
    }
    return (char *)vec->data + (index * vec->item_size);
}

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

bool vector_is_empty(const vector_t *vec)
{
    return !vec || vec->size == 0;
}

size_t vector_size(const vector_t *vec)
{
    return vec ? vec->size : 0;
}