/**
 * Project : IFJ26 language compiler
 *
 * @brief Generic dynamic array interface
 * @author Sava Rakic (xrakic00)
 */

#ifndef VECTOR_H
#define VECTOR_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// Generic dynamic array storing items in a contiguous block of memory.
//
// WARNING: Pointers returned by vector_top and vector_at stop being
// valid after every operation that may grow the array (vector_push,
// vector_insert_at), because realloc may move the data. If you need the
// value even after such an operation, copy it or remember the index.
//
// The vector does not own the contents of the items. If the items contain
// pointers to allocated memory, free it using vector_free_with.
typedef struct
{
    void *data;
    size_t item_size;
    size_t size;
    size_t capacity;
} vector_t;

// Return value of the search functions if the item was not found
#define VECTOR_NPOS SIZE_MAX

// Typed access to the items
#define VECTOR_AT_AS(vec, index, type) ((type *)vector_at((vec), (index)))
#define VECTOR_TOP_AS(vec, type) ((type *)vector_top(vec))

// Initialization and freeing of the vector

/**
 * @brief
 * Initializes an empty vector of items of the given size.
 */
bool vector_init(vector_t *vec, size_t item_size);

/**
 * @brief
 * Frees the data of the vector.
 */
void vector_free(vector_t *vec);

/**
 * @brief
 * Calls destroy on every item (from the top) and then frees the vector
 */
void vector_free_with(vector_t *vec, void (*destroy)(void *item));

/**
 * @brief
 * Removes all items without freeing the memory.
 */
void vector_clear(vector_t *vec);

// Working with the end of the array (stack operations)

/**
 * @brief
 * Appends a copy of the item to the end of the vector.
 */
bool vector_push(vector_t *vec, const void *item);

/**
 * @brief
 * Removes the last item and copies it to out_item if it is not NULL.
 */
bool vector_pop(vector_t *vec, void *out_item);

/**
 * @brief
 * Returns a pointer to the last item, or NULL if the vector is empty.
 */
void *vector_top(const vector_t *vec);

// Access and insertion at an index (needed for PSA and inserting the handle)

/**
 * @brief
 * Returns a pointer to the item at the given index, or NULL if it is out of range.
 */
void *vector_at(const vector_t *vec, size_t index);

/**
 * @brief
 * Inserts a copy of the item at the given index and shifts the following items.
 */
bool vector_insert_at(vector_t *vec, size_t index, const void *item);

/**
 * @brief
 * Returns the index of the last item for which pred returns true, otherwise VECTOR_NPOS
 * (e.g. searching for the topmost terminal on the PSA stack)
 */
size_t vector_find_last(const vector_t *vec, bool (*pred)(const void *item));

// State functions

/**
 * @brief
 * Returns true if the vector is empty.
 */
bool vector_is_empty(const vector_t *vec);

/**
 * @brief
 * Returns the number of items in the vector.
 */
size_t vector_size(const vector_t *vec);

#endif // VECTOR_H
