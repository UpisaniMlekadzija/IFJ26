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

// Vestavene funkce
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

// Uvolni polozku vektoru funkci
static void func_free(void *item)
{
    func_info_t *func = item;
    free(func->name);
    vector_free(&func->params);
}

// Vrati funkci s indexem
static func_info_t *func_at(const semantic_t *sem, size_t index)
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

    if (!vector_init(&func.params, sizeof(data_type)) ||
        !vector_push(&sem->funcs, &func))
    {
        free(func.name);
        return INT_ERROR;
    }
    *index = vector_size(&sem->funcs) - 1;
    return OK;
}

int semantic_add_param(semantic_t *sem, size_t func, data_type type)
{
    return vector_push(&func_at(sem, func)->params, &type) ? OK : INT_ERROR;
}

void semantic_set_return_type(semantic_t *sem, size_t func, data_type type)
{
    func_at(sem, func)->ret_type = type;
}

int semantic_init(semantic_t *sem)
{
    if (!vector_init(&sem->funcs, sizeof(func_info_t)))
    {
        return INT_ERROR;
    }

    size_t count = sizeof(builtins) / sizeof(builtins[0]);
    for (size_t i = 0; i < count; i++)
    {
        size_t index;
        int res = semantic_begin_function(sem, builtins[i].name, &index);
        for (int j = 0; res == OK && j < builtins[i].param_count; j++)
        {
            res = semantic_add_param(sem, index, builtins[i].params[j]);
        }
        if (res != OK)
        {
            semantic_free(sem);
            return res;
        }
        semantic_set_return_type(sem, index, builtins[i].ret_type);
        func_at(sem, index)->builtin = true;
    }
    return OK;
}

void semantic_free(semantic_t *sem)
{
    vector_free_with(&sem->funcs, func_free);
}

func_info_t *semantic_find_function(const semantic_t *sem, const char *name)
{
    for (size_t i = 0; i < vector_size(&sem->funcs); i++)
    {
        func_info_t *func = func_at(sem, i);
        if (strcmp(func->name, name) == 0)
        {
            return func;
        }
    }
    return NULL;
}
