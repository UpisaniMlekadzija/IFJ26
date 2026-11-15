#ifndef VECTOR_H
#define VECTOR_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// Genericke dynamicke pole uchovavajici prvky v souvislem bloku pameti.
//
// POZOR: Ukazatele vracene funkcemi vector_top a vector_at prestavaji
// platit po kazde operaci, ktera muze pole zvetsit (vector_push,
// vector_insert_at), protoze realloc muze data presunout. Pokud hodnotu
// potrebujete i po teto operaci, zkopirujte si ji nebo si pamatujte index.
//
// Vektor nevlastni obsah prvku. Pokud prvky obsahuji ukazatele na
// alokovanou pamet, uvolnete ji pomoci vector_free_with.
typedef struct
{
    void *data;
    size_t item_size;
    size_t size;
    size_t capacity;
} vector_t;

// Navratova hodnota vyhledavacich funkci, pokud prvek nebyl nalezen
#define VECTOR_NPOS SIZE_MAX

// Pretypovane pristupy k prvkum
#define VECTOR_AT_AS(vec, index, type) ((type *)vector_at((vec), (index)))
#define VECTOR_TOP_AS(vec, type) ((type *)vector_top(vec))

// Inicializace a uvolneni vektoru
bool vector_init(vector_t *vec, size_t item_size);
void vector_free(vector_t *vec);
// Zavola destroy na kazdy prvek (od vrcholu) a pak uvolni vektor
void vector_free_with(vector_t *vec, void (*destroy)(void *item));
void vector_clear(vector_t *vec);

// Prace s koncem pole (zasobnikove operace)
bool vector_push(vector_t *vec, const void *item);
bool vector_pop(vector_t *vec, void *out_item);
void *vector_top(const vector_t *vec);

// Pristup a vkladani na index (nutne pro PSA a vkladani zarazky)
void *vector_at(const vector_t *vec, size_t index);
bool vector_insert_at(vector_t *vec, size_t index, const void *item);

// Vrati index posledniho prvku, pro ktery pred vrati true, jinak VECTOR_NPOS
// (napr. hledani nejvyssiho terminalu na zasobniku PSA)
size_t vector_find_last(const vector_t *vec, bool (*pred)(const void *item));

// Stavove funkce
bool vector_is_empty(const vector_t *vec);
size_t vector_size(const vector_t *vec);

#endif // VECTOR_H
