/**
 * Project : IFJ26 language compiler
 *
 * @brief Function signatures
 * @author xsucham00
 */

#include "semantic.h"
#include "error.h"
#include <stdlib.h>
#include <string.h>

#define BUILTIN_MAX_PARAMS 3

// Vestavene funkce (kazda ma prave jeden seznam parametru)
static const struct
{
    const char *name;
    data_type ret_type;
    int param_count;
    data_type params[BUILTIN_MAX_PARAMS];
} builtins[] = {
    {"print", UNIT, 1, {UNKNOWN}},
    {"readLine", STRING, 0, {UNKNOWN}},
    {"readInt", INT, 0, {UNKNOWN}},
    {"readDouble", DOUBLE, 0, {UNKNOWN}},
    {"toStr", STRING, 1, {UNKNOWN}},
    {"toInt", INT, 1, {DOUBLE}},
    {"strLength", INT, 1, {STRING}},
    {"subStr", STRING, 3, {STRING, INT, INT}},
    {"ord", INT, 2, {STRING, INT}},
    {"chr", STRING, 1, {INT}},
};

// Vlozi jmeno funkce s indexem do funcs do stromu
static int index_insert(semantic_t *sem, const char *name, size_t index)
{
    // TODO
    (void)sem;
    (void)name;
    (void)index;
    return OK;
}

// Najde ve stromu index funkce do funcs, jinak vrati false
static bool index_find(const semantic_t *sem, const char *name, size_t *index)
{
    // TODO
    (void)sem;
    (void)name;
    (void)index;
    return false;
}

// Uvolni polozku vektoru funkci
static void func_free(void *item)
{
    func_info_t *func = item;
    free(func->name);
    vector_free(&func->params);
    vector_free(&func->list_sizes);
}

func_info_t *semantic_function_at(const semantic_t *sem, size_t index)
{
    return VECTOR_AT_AS(&sem->funcs, index, func_info_t);
}

int semantic_begin_function(semantic_t *sem, const char *name, size_t *index)
{
    size_t len = strlen(name) + 1;
    func_info_t func = {.ret_type = UNKNOWN};
    func.name = malloc(len);
    if (func.name == NULL)
    {
        return INT_ERROR;
    }
    memcpy(func.name, name, len);

    if (!vector_init(&func.params, sizeof(data_type)) || !vector_init(&func.list_sizes, sizeof(size_t)) || !vector_push(&sem->funcs, &func))
    {
        free(func.name);
        return INT_ERROR;
    }
    *index = vector_size(&sem->funcs) - 1;
    return index_insert(sem, name, *index);
}

int semantic_begin_param_list(semantic_t *sem, size_t func)
{
    size_t zero = 0;
    return vector_push(&semantic_function_at(sem, func)->list_sizes, &zero) ? OK : INT_ERROR;
}

int semantic_add_param(semantic_t *sem, size_t func, data_type type)
{
    func_info_t *f = semantic_function_at(sem, func);
    size_t *last = VECTOR_TOP_AS(&f->list_sizes, size_t);
    if (last == NULL)
    {
        return INT_ERROR;
    }
    (*last)++;
    return vector_push(&f->params, &type) ? OK : INT_ERROR;
}

void semantic_set_return_type(semantic_t *sem, size_t func, data_type type, bool explicit_ret)
{
    func_info_t *f = semantic_function_at(sem, func);
    f->ret_type = type;
    f->explicit_ret = explicit_ret;
}

void semantic_set_body(semantic_t *sem, size_t func, size_t body_pos)
{
    // TODO
    (void)sem;
    (void)func;
    (void)body_pos;
}

int semantic_init(semantic_t *sem)
{
    sem->index = NULL; // TODO: init_symtable()
    if (!vector_init(&sem->funcs, sizeof(func_info_t)))
    {
        return INT_ERROR;
    }

    size_t count = sizeof(builtins) / sizeof(builtins[0]);
    for (size_t i = 0; i < count; i++)
    {
        size_t index;
        int res = semantic_begin_function(sem, builtins[i].name, &index);
        if (res == OK)
        {
            res = semantic_begin_param_list(sem, index);
        }
        for (int j = 0; res == OK && j < builtins[i].param_count; j++)
        {
            res = semantic_add_param(sem, index, builtins[i].params[j]);
        }
        if (res != OK)
        {
            semantic_free(sem);
            return res;
        }
        semantic_set_return_type(sem, index, builtins[i].ret_type, true);
        semantic_function_at(sem, index)->builtin = true;
    }
    return OK;
}

void semantic_free(semantic_t *sem)
{
    vector_free_with(&sem->funcs, func_free);
    kill_symtable(sem->index);
    sem->index = NULL;
}

func_info_t *semantic_find_function(const semantic_t *sem, const char *name)
{
    size_t index;
    if (index_find(sem, name, &index))
    {
        return semantic_function_at(sem, index);
    }

    // linearni hledani, dokud neni strom
    for (size_t i = 0; i < vector_size(&sem->funcs); i++)
    {
        func_info_t *func = semantic_function_at(sem, i);
        if (strcmp(func->name, name) == 0)
        {
            return func;
        }
    }
    return NULL;
}
