/**
 * Project : IFJ26 language compiler
 *
 * @brief Precedence syntax analysis of expressions
 * @author Michal Suchanek
 *
 * With PARAMLISTS, an identifier can also denote a function without a parameter list.
 *
 * All rules are reduced right after they are recognized, so semantic actions
 * and code generation run without building a tree. Syntax is checked in both
 * passes, semantic actions only in the 2nd pass (parser_semantic).
 */

#include "psa.h"
#include "codegen.h"
#include "error.h"
#include "vector.h"
#include <stdlib.h>
#include <string.h>

// Performs the call and returns its code on error
#define TRY(call)          \
    do                     \
    {                      \
        int res_ = (call); \
        if (res_ != OK)    \
            return res_;   \
    } while (0)

// Performs a code generator call only in the semantic pass outside of return type inference
#define GEN(call)                                    \
    do                                               \
    {                                                \
        if (parser_semantic(p) && p->inferring == 0) \
            TRY(call);                               \
    } while (0)

// Terminals of the precedence table
typedef enum
{
    PSA_UMINUS, // unary -
    PSA_NOT,    // !  (BOOLTHEN)
    PSA_MULDIV, // * /
    PSA_ADDSUB, // + -
    PSA_REL,    // < <= > >=
    PSA_EQ,     // == !=
    PSA_AND,    // && (BOOLTHEN)
    PSA_OR,     // || (BOOLTHEN)
    PSA_LPAR,   // (
    PSA_RPAR,   // )
    PSA_ID,     // identifier, literal
    PSA_END,    // $
    PSA_SYM_COUNT
} psa_sym;

typedef enum
{
    PSA_TERM,    // terminal
    PSA_NONTERM, // E
    PSA_HANDLE   // handle '<'
} psa_kind;

typedef struct
{
    psa_kind kind;
    psa_sym sym;
    token_type tok;
    token_value val;
    bool is_call;
    data_type type;
    int label;
} psa_item_t;

// < shift with a handle, = shift without a handle, > reduction, A accept, X error
static const char table[PSA_SYM_COUNT][PSA_SYM_COUNT] = {
    //            U    N    M    A    R    E    &    |    (    )    i    $
    /* U */ {'<', '<', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>'},
    /* N */ {'<', '<', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>'},
    /* M */ {'<', '<', '>', '>', '>', '>', '>', '>', '<', '>', '<', '>'},
    /* A */ {'<', '<', '<', '>', '>', '>', '>', '>', '<', '>', '<', '>'},
    /* R */ {'<', '<', '<', '<', 'X', '>', '>', '>', '<', '>', '<', '>'},
    /* E */ {'<', '<', '<', '<', '<', 'X', '>', '>', '<', '>', '<', '>'},
    /* & */ {'<', '<', '<', '<', '<', '<', '>', '>', '<', '>', '<', '>'},
    /* | */ {'<', '<', '<', '<', '<', '<', '<', '>', '<', '>', '<', '>'},
    /* ( */ {'<', '<', '<', '<', '<', '<', '<', '<', '<', '=', '<', 'X'},
    /* ) */ {'X', 'X', '>', '>', '>', '>', '>', '>', 'X', '>', 'X', '>'},
    /* i */ {'X', 'X', '>', '>', '>', '>', '>', '>', 'X', '>', 'X', '>'},
    /* $ */ {'<', '<', '<', '<', '<', '<', '<', '<', '<', 'X', '<', 'A'},
};

/**
 * @brief
 * Returns true if the stack item is a terminal.
 */
static bool is_terminal(const void *ptr)
{
    return ((const psa_item_t *)ptr)->kind == PSA_TERM;
}

/**
 * @brief
 * Returns true if the stack item is a handle.
 */
static bool is_handle(const void *ptr)
{
    return ((const psa_item_t *)ptr)->kind == PSA_HANDLE;
}

/**
 * @brief
 * Returns true if the type is Int or Double.
 */
static bool is_numeric(data_type t)
{
    return t == INT || t == DOUBLE;
}

/**
 * @brief
 * Converts the current token to a terminal of the table.
 */
static psa_sym input_symbol(const token *tok, int depth, bool prev_operand)
{
    switch (tok->type)
    {
    case TOKEN_MINUS:
        return prev_operand ? PSA_ADDSUB : PSA_UMINUS;
    case TOKEN_PLUS:
        return PSA_ADDSUB;
    case TOKEN_MULTIPLY:
    case TOKEN_DIVIDE:
        return PSA_MULDIV;
    case TOKEN_NEG:
        return PSA_NOT;
    case TOKEN_AND:
        return PSA_AND;
    case TOKEN_OR:
        return PSA_OR;
    case TOKEN_LT:
    case TOKEN_LTE:
    case TOKEN_GT:
    case TOKEN_GTE:
        return PSA_REL;
    case TOKEN_EQ:
    case TOKEN_NEQ:
        return PSA_EQ;
    case TOKEN_LPAREN:
        return PSA_LPAR;
    case TOKEN_RPAREN:
        return depth > 0 ? PSA_RPAR : PSA_END;
    case TOKEN_IDENTIFIER:
    case TOKEN_INT_LITERAL:
    case TOKEN_FLOAT_LITERAL:
    case TOKEN_STRING_LITERAL:
    case TOKEN_TRUE:
    case TOKEN_FALSE:
        return PSA_ID;
    default:
        return PSA_END;
    }
}

/**
 * @brief
 * Resolves the type of an identifier operand: a variable, or a function without a parameter list (PARAMLISTS).
 */
static int resolve_identifier(parser_t *p, const char *name, data_type *type)
{
    symbol *sym = parser_find_var(p, name);
    if (sym != NULL)
    {
        *type = sym->Dtype;
        return OK;
    }
    func_info_t *fn = semantic_find_function(&p->sem, name);
    if (!EXT_PARAMLISTS || fn == NULL)
    {
        return SEM_ERROR_UNDEF;
    }
    if (vector_size(&fn->list_sizes) != 0)
    {
        return SEM_ERROR_ARGS;
    }
    TRY(parser_infer_return(p, fn)); // the return type must be known
    *type = fn->ret_type;
    return OK;
}

/**
 * @brief
 * E -> i
 */
static int reduce_operand(parser_t *p, const psa_item_t *i, data_type *type)
{
    if (i->is_call)
    {
        *type = i->type;
        return OK;
    }
    switch (i->tok)
    {
    case TOKEN_INT_LITERAL:
        *type = INT;
        break;
    case TOKEN_FLOAT_LITERAL:
        *type = DOUBLE;
        break;
    case TOKEN_STRING_LITERAL:
        *type = STRING;
        break;
    case TOKEN_TRUE:
    case TOKEN_FALSE:
        *type = BOOL;
        break;
    case TOKEN_IDENTIFIER:
        return resolve_identifier(p, i->val.str_val, type);
    default:
        return SYN_ERROR;
    }
    return OK;
}

/**
 * @brief
 * E -> - E
 */
static int reduce_unary(const psa_item_t *e, data_type *type)
{
    if (!is_numeric(e->type))
    {
        return SEM_ERROR_TYPE;
    }
    *type = e->type;
    return OK;
}

/**
 * @brief
 * E -> ! E (BOOLTHEN)
 */
static int reduce_not(const psa_item_t *e, data_type *type)
{
    if (e->type != BOOL)
    {
        return SEM_ERROR_TYPE;
    }
    *type = BOOL;
    return OK;
}

/**
 * @brief
 * E -> E op E
 */
static int reduce_binary(const psa_item_t *l, token_type op, const psa_item_t *r, data_type *type)
{
    data_type lt = l->type;
    data_type rt = r->type;

    bool numeric = is_numeric(lt) && is_numeric(rt);
    data_type num_type = (lt == DOUBLE || rt == DOUBLE) ? DOUBLE : INT;

    switch (op)
    {
    case TOKEN_PLUS:
        if (lt == STRING && rt == STRING)
        {
            *type = STRING; // concatenation
            return OK;
        }
        // fallthrough
    case TOKEN_MINUS:
    case TOKEN_MULTIPLY:
    case TOKEN_DIVIDE:
        if (!numeric)
        {
            return SEM_ERROR_TYPE;
        }
        *type = num_type;
        return OK;

    case TOKEN_LT:
    case TOKEN_LTE:
    case TOKEN_GT:
    case TOKEN_GTE:
        if (!numeric && !(lt == STRING && rt == STRING))
        {
            return SEM_ERROR_TYPE;
        }
        *type = BOOL;
        return OK;

    case TOKEN_EQ:
    case TOKEN_NEQ:
        if (!numeric && lt != rt)
        {
            return SEM_ERROR_TYPE;
        }
        *type = BOOL;
        return OK;
    case TOKEN_AND:
    case TOKEN_OR:
        if (lt != BOOL || rt != BOOL)
        {
            return SEM_ERROR_TYPE;
        }
        *type = BOOL;
        return OK;
        
    default:
        return SYN_ERROR;
    }
}

/**
 * @brief
 * Finds the handle, removes the right-hand side of the rule and replaces it with E
 */
static int reduce(parser_t *p, vector_t *stack)
{
    size_t h = vector_find_last(stack, is_handle);
    if (h == VECTOR_NPOS)
    {
        return SYN_ERROR;
    }
    size_t count = vector_size(stack) - h - 1;
    if (count < 1 || count > 3)
    {
        return SYN_ERROR;
    }

    // Take over the items of the rule
    psa_item_t rhs[3];
    for (size_t i = count; i > 0; i--)
    {
        vector_pop(stack, &rhs[i - 1]);
    }
    vector_pop(stack, NULL);

    // semantic action only in the 2nd pass
    bool sem = parser_semantic(p);
    data_type type = UNKNOWN;
    int res = SYN_ERROR;

    if (count == 1 && rhs[0].kind == PSA_TERM && rhs[0].sym == PSA_ID)
    {
        res = sem ? reduce_operand(p, &rhs[0], &type) : OK;
        // CODEGEN P1: operand onto the stack (the result of a call is already on the stack)
        if (res == OK && !rhs[0].is_call)
        {
            if (rhs[0].tok != TOKEN_IDENTIFIER)
            {
                token literal = {.type = rhs[0].tok, .value = rhs[0].val, .indent = -1};
                GEN(cg_push_literal(&literal));
            }
            else if (parser_find_var(p, rhs[0].val.str_val) != NULL)
            {
                GEN(cg_push_var(rhs[0].val.str_val));
            }
            else
            {
                GEN(cg_call(rhs[0].val.str_val)); // PARAMLISTS: function without a parameter list
            }
        }
    }
    else if (count == 2 && rhs[0].kind == PSA_TERM && rhs[0].sym == PSA_LPAR &&
             rhs[1].kind == PSA_TERM && rhs[1].sym == PSA_RPAR)
    {
        type = UNIT;
        res = OK;
        GEN(cg_push_unit()); // CODEGEN P2: literal ()
    }
    else if (count == 2 && rhs[0].kind == PSA_TERM && rhs[0].sym == PSA_UMINUS && rhs[1].kind == PSA_NONTERM)
    {
        res = sem ? reduce_unary(&rhs[1], &type) : OK;
        if (res == OK)
        {
            GEN(cg_unary_minus(type)); // CODEGEN P3
        }
    }
    else if (count == 2 && rhs[0].kind == PSA_TERM && rhs[0].sym == PSA_NOT && rhs[1].kind == PSA_NONTERM)
    {
        res = sem ? reduce_not(&rhs[1], &type) : OK;
        if (res == OK)
        {
            GEN(cg_not());
        }
    }
    else if (count == 3 && rhs[0].kind == PSA_TERM && rhs[0].sym == PSA_LPAR &&
             rhs[1].kind == PSA_NONTERM &&
             rhs[2].kind == PSA_TERM && rhs[2].sym == PSA_RPAR)
    {
        type = rhs[1].type; // ( E ): generate nothing
        res = OK;
    }
    else if (count == 3 && rhs[0].kind == PSA_NONTERM &&
             rhs[1].kind == PSA_TERM && rhs[2].kind == PSA_NONTERM)
    {
        res = sem ? reduce_binary(&rhs[0], rhs[1].tok, &rhs[2], &type) : OK;
        if (res == OK)
        {
            if (rhs[1].sym == PSA_AND || rhs[1].sym == PSA_OR)
            {
                GEN(cg_logic_end(rhs[1].label));
            }
            else
            {
                GEN(cg_binary_op(rhs[1].tok, rhs[0].type, rhs[2].type)); // CODEGEN P5
            }
        }
    }

    if (res != OK)
    {
        return res;
    }

    psa_item_t e = {.kind = PSA_NONTERM, .type = type};
    return vector_push(stack, &e) ? OK : INT_ERROR;
}

/**
 * @brief
 * Shifts the current token onto the stack and moves to the next token.
 */
static int shift(parser_t *p, vector_t *stack, psa_sym sym, int *depth)
{
    psa_item_t item = {.kind = PSA_TERM, .sym = sym, .tok = p->cur->tok.type, .val = p->cur->tok.value};
    if (sym == PSA_AND || sym == PSA_OR)
    {
        GEN(cg_logic_left(item.tok, &item.label));
    }
    if (!vector_push(stack, &item))
    {
        return INT_ERROR;
    }

    if (sym == PSA_LPAR)
    {
        (*depth)++;
    }
    else if (sym == PSA_RPAR)
    {
        (*depth)--;
    }
    return parser_advance(p);
}

/**
 * @brief
 * E -> E . id (VALMEM): type of the member result
 */
static int member_type(const char *name, data_type recv, data_type *type)
{
    if (strcmp(name, "toString") == 0)
    {
        *type = STRING;
        return OK;
    }
    data_type need;
    if (strcmp(name, "toInt") == 0)
    {
        need = DOUBLE;
        *type = INT;
    }
    else if (strcmp(name, "floor") == 0)
    {
        need = DOUBLE;
        *type = DOUBLE;
    }
    else if (strcmp(name, "length") == 0)
    {
        need = STRING;
        *type = INT;
    }
    else
    {
        return SEM_ERROR_UNDEF;
    }
    return recv == need ? OK : SEM_ERROR_TYPE;
}

/**
 * @brief
 * Applies a VALMEM member to the operand on top of the stack, or reduces first.
 */
static int apply_member(parser_t *p, vector_t *stack)
{
    psa_item_t *top = VECTOR_TOP_AS(stack, psa_item_t);
    if (top->kind != PSA_NONTERM)
    {
        return reduce(p, stack);
    }
    TRY(parser_advance(p));
    if (p->cur->tok.type != TOKEN_IDENTIFIER)
    {
        return SYN_ERROR;
    }
    const char *member = p->cur->tok.value.str_val;
    data_type recv = top->type; // save before member_type, it overwrites the type
    if (parser_semantic(p))
    {
        TRY(member_type(member, recv, &top->type));
    }
    GEN(cg_member(member, recv));
    return parser_advance(p);
}

/**
 * @brief
 * E6: shift of the operand
 */
static int shift_call(parser_t *p, vector_t *stack, const char *name)
{
    psa_item_t item = {.kind = PSA_TERM, .sym = PSA_ID, .tok = TOKEN_IDENTIFIER, .is_call = true};
    TRY(parser_parse_call(p, name, &item.type));
    return vector_push(stack, &item) ? OK : INT_ERROR;
}

/**
 * @brief
 * Prepares the stack: pushes the bottom $ and, for <expr_rest>, the already read first operand
 */
static int psa_start(parser_t *p, vector_t *stack, const ptoken *first, bool *prev_operand)
{
    psa_item_t bottom = {.kind = PSA_TERM, .sym = PSA_END, .tok = TOKEN_EOF};
    if (!vector_push(stack, &bottom))
    {
        return INT_ERROR;
    }

    *prev_operand = false;
    if (first == NULL)
    {
        return OK;
    }

    psa_item_t handle = {.kind = PSA_HANDLE};
    if (!vector_push(stack, &handle))
    {
        return INT_ERROR;
    }

    if (p->cur->tok.type == TOKEN_LPAREN)
    {
        TRY(shift_call(p, stack, first->tok.value.str_val));
    }
    else
    {
        psa_item_t operand = {.kind = PSA_TERM, .sym = PSA_ID, .tok = TOKEN_IDENTIFIER, .val = first->tok.value};
        if (!vector_push(stack, &operand))
        {
            return INT_ERROR;
        }
    }
    *prev_operand = true;
    return OK;
}

/**
 * @brief
 * Main loop of the precedence analysis, stores the type of the expression.
 */
static int psa_run(parser_t *p, vector_t *stack, const ptoken *first, data_type *type)
{
    int depth = 0;
    bool prev_operand;
    TRY(psa_start(p, stack, first, &prev_operand));

    while (true)
    {
        if (EXT_VALMEM && prev_operand && p->cur->tok.type == TOKEN_DOT)
        {
            TRY(apply_member(p, stack));
            continue;
        }

        psa_sym in = input_symbol(&p->cur->tok, depth, prev_operand);
        bool call = in == PSA_ID && p->cur->tok.type == TOKEN_IDENTIFIER &&
                    parser_peek(p)->tok.type == TOKEN_LPAREN;
        if (call && !EXT_FUNEXP)
        {
            return SYN_ERROR;
        }

        size_t top_index = vector_find_last(stack, is_terminal);
        psa_sym top = VECTOR_AT_AS(stack, top_index, psa_item_t)->sym;

        switch (table[top][in])
        {
        case '<':
        {
            psa_item_t handle = {.kind = PSA_HANDLE};
            if (!vector_insert_at(stack, top_index + 1, &handle))
            {
                return INT_ERROR;
            }
            if (call)
            {
                const char *name = p->cur->tok.value.str_val;
                TRY(parser_advance(p));
                TRY(shift_call(p, stack, name));
            }
            else
            {
                TRY(shift(p, stack, in, &depth));
            }
            prev_operand = in == PSA_ID || in == PSA_RPAR;
            break;
        }
        case '=':
            TRY(shift(p, stack, in, &depth));
            prev_operand = in == PSA_ID || in == PSA_RPAR;
            break;
        case '>':
            TRY(reduce(p, stack));
            break;
        case 'A':
            // $ E must remain on the stack
            if (vector_size(stack) != 2)
            {
                return SYN_ERROR;
            }
            *type = VECTOR_TOP_AS(stack, psa_item_t)->type;
            return OK;
        default:
            return SYN_ERROR;
        }
    }
}

/**
 * @brief
 * Common base of the entry points
 */
static int psa_parse(parser_t *p, const ptoken *first, data_type *type)
{
    vector_t stack;
    if (!vector_init(&stack, sizeof(psa_item_t)))
    {
        return INT_ERROR;
    }
    int res = psa_run(p, &stack, first, type);
    vector_free(&stack);
    return res;
}

/**
 * @brief
 * Parses an expression starting at the current token and stores its type.
 */
int parse_expression(parser_t *p, data_type *type)
{
    return psa_parse(p, NULL, type);
}

/**
 * @brief
 * Parses an expression whose first identifier has already been read.
 */
int parse_expression_rest(parser_t *p, const ptoken *first, data_type *type)
{
    return psa_parse(p, first, type);
}