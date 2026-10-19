/**
 * Project : IFJ26 language compiler
 *
 * @brief Precedence syntax analysis of expressions
 * @author Michal Suchanek
 *
 * Pravidla (E = vyraz):
 *
 *   E -> i            (identifikator nebo literal)
 *   E -> ( )          (literal typu Unit)
 *   E -> ( E )
 *   E -> - E          (unarni minus)
 *   E -> E op E       (op: * / + - < <= > >= == !=)
 *
 * Vsechny pravidla se redukuji ihned po rozpoznani, takze semanticke akce
 * a generovani kodu probiha v jednom pruchodu bez stavby stromu.
 */

#include "psa.h"
#include "error.h"
#include "vector.h"
#include <stdlib.h>

#define TRY(call)                \
    do                           \
    {                            \
        int res_ = (call);       \
        if (res_ != OK)          \
            return res_;         \
    } while (0)

// Terminaly precedencni tabulky (operatory jsou slouceny do trid)
typedef enum
{
    PSA_UMINUS, // unarni -
    PSA_MULDIV, // * /
    PSA_ADDSUB, // + -
    PSA_REL,    // < <= > >=
    PSA_EQ,     // == !=
    PSA_LPAR,   // (
    PSA_RPAR,   // )
    PSA_ID,     // identifikator, literal
    PSA_END,    // $ (dno zasobniku / konec vyrazu)
    PSA_SYM_COUNT
} psa_sym;

typedef enum
{
    PSA_TERM,    // terminal
    PSA_NONTERM, // E
    PSA_HANDLE   // zarazka '<'
} psa_kind;

typedef struct
{
    psa_kind kind;
    psa_sym sym;      // jen u terminalu
    token_type tok;   // puvodni typ tokenu (rozlisi napr. + a -)
    token_value val;  // hodnota literalu / jmeno identifikatoru (vlastnena)
    data_type type;   // jen u neterminalu
} psa_item_t;

// < shift se zarazkou, = shift bez zarazky, > redukce, A prijeti, X chyba
static const char table[PSA_SYM_COUNT][PSA_SYM_COUNT] = {
    //            U    M    A    R    E    (    )    i    $
    /* U */     {'<', '>', '>', '>', '>', '<', '>', '<', '>'},
    /* M */     {'<', '>', '>', '>', '>', '<', '>', '<', '>'},
    /* A */     {'<', '<', '>', '>', '>', '<', '>', '<', '>'},
    /* R */     {'<', '<', '<', 'X', '>', '<', '>', '<', '>'},
    /* E */     {'<', '<', '<', '<', 'X', '<', '>', '<', '>'},
    /* ( */     {'<', '<', '<', '<', '<', '<', '=', '<', 'X'},
    /* ) */     {'X', '>', '>', '>', '>', 'X', '>', 'X', '>'},
    /* i */     {'X', '>', '>', '>', '>', 'X', '>', 'X', '>'},
    /* $ */     {'<', '<', '<', '<', '<', '<', 'X', '<', 'A'},
};

/* ---------------------------------------------------------------------------
 * Pomocne funkce
 * ------------------------------------------------------------------------- */

static bool owns_string(token_type tok)
{
    return tok == TOKEN_IDENTIFIER || tok == TOKEN_STRING_LITERAL;
}

static void item_free(void *ptr)
{
    psa_item_t *item = ptr;
    if (item->kind == PSA_TERM && owns_string(item->tok))
    {
        free(item->val.str_val);
        item->val.str_val = NULL;
    }
}

static bool is_terminal(const void *ptr)
{
    return ((const psa_item_t *)ptr)->kind == PSA_TERM;
}

static bool is_handle(const void *ptr)
{
    return ((const psa_item_t *)ptr)->kind == PSA_HANDLE;
}

static bool is_numeric(data_type t)
{
    return t == INT || t == DOUBLE;
}

// Prevede aktualni token na terminal tabulky. Minus je unarni, pokud mu
// nepredchazi operand; ')' bez parove '(' ve vyrazu vyraz ukoncuje.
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
        return PSA_ID;
    default:
        return PSA_END;
    }
}

/* ---------------------------------------------------------------------------
 * Semanticke akce redukci
 * ------------------------------------------------------------------------- */

// E -> i
static int reduce_operand(parser_t *p, const psa_item_t *i, data_type *type)
{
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
    case TOKEN_IDENTIFIER:
    {
        symbol *sym = parser_find_var(p, i->val.str_val);
        if (sym == NULL)
        {
            return SEM_ERROR_UNDEF;
        }
        *type = sym->Dtype;
        break;
    }
    default:
        return SYN_ERROR;
    }
    // CODEGEN: PUSHS literalu (int@, float@, string@) nebo promenne (LF@)
    return OK;
}

// E -> - E
static int reduce_unary(const psa_item_t *e, data_type *type)
{
    if (e->type != UNKNOWN && !is_numeric(e->type))
    {
        return SEM_ERROR_TYPE;
    }
    *type = e->type;
    // CODEGEN: zaporne cislo na vrcholu (PUSHS int@-1 / float@-0x1p+0; MULS)
    return OK;
}

// E -> E op E (typova pravidla dle kap. 3 specifikace)
static int reduce_binary(const psa_item_t *l, token_type op,
                         const psa_item_t *r, data_type *type)
{
    data_type lt = l->type;
    data_type rt = r->type;

    // Bez rozsireni BOOLTHEN nelze pravdivostni hodnotu dale pouzit
    if (lt == BOOL || rt == BOOL)
    {
        return SEM_ERROR_TYPE;
    }
    bool relational = op == TOKEN_LT || op == TOKEN_LTE || op == TOKEN_GT ||
                      op == TOKEN_GTE || op == TOKEN_EQ || op == TOKEN_NEQ;

    // TODO: typ operandu zatim neznamy (volani pozdeji definovane funkce),
    // kontrolu bude nutne odlozit na konec prekladu
    if (lt == UNKNOWN || rt == UNKNOWN)
    {
        *type = relational ? BOOL : UNKNOWN;
        return OK;
    }

    bool numeric = is_numeric(lt) && is_numeric(rt);
    data_type num_type = (lt == DOUBLE || rt == DOUBLE) ? DOUBLE : INT;

    switch (op)
    {
    case TOKEN_PLUS:
        if (lt == STRING && rt == STRING)
        {
            *type = STRING; // CODEGEN: konkatenace (POPS + CONCAT + PUSHS)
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
        // CODEGEN: pri smisenych typech prevest Int operand (INT2FLOATS;
        // levy lezi pod vrcholem -> pres docasnou promennou), pak ADDS / SUBS /
        // MULS, deleni DIVS (Double) nebo IDIVS (Int)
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
        // CODEGEN: LTS / GTS, <= a >= jako negace opacneho (GTS + NOTS)
        return OK;

    case TOKEN_EQ:
    case TOKEN_NEQ:
        if (!numeric && lt != rt)
        {
            return SEM_ERROR_TYPE;
        }
        *type = BOOL;
        // CODEGEN: EQS, != jako EQS + NOTS
        return OK;

    default:
        return SYN_ERROR;
    }
}

// Najde zarazku, odebere pravou stranu pravidla a nahradi ji neterminalem E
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

    // Prevezmeme polozky pravidla (vcetne vlastnictvi retezcu)
    psa_item_t rhs[3];
    for (size_t i = count; i > 0; i--)
    {
        vector_pop(stack, &rhs[i - 1]);
    }
    vector_pop(stack, NULL); // zarazka

    data_type type = UNKNOWN;
    int res = SYN_ERROR;

    if (count == 1 && rhs[0].kind == PSA_TERM && rhs[0].sym == PSA_ID)
    {
        res = reduce_operand(p, &rhs[0], &type);
    }
    else if (count == 2 && rhs[0].kind == PSA_TERM && rhs[0].sym == PSA_LPAR &&
             rhs[1].kind == PSA_TERM && rhs[1].sym == PSA_RPAR)
    {
        type = UNIT; // CODEGEN: PUSHS hodnoty () (reprezentace Unit)
        res = OK;
    }
    else if (count == 2 && rhs[0].kind == PSA_TERM && rhs[0].sym == PSA_UMINUS &&
             rhs[1].kind == PSA_NONTERM)
    {
        res = reduce_unary(&rhs[1], &type);
    }
    else if (count == 3 && rhs[0].kind == PSA_TERM && rhs[0].sym == PSA_LPAR &&
             rhs[1].kind == PSA_NONTERM &&
             rhs[2].kind == PSA_TERM && rhs[2].sym == PSA_RPAR)
    {
        type = rhs[1].type;
        res = OK;
    }
    else if (count == 3 && rhs[0].kind == PSA_NONTERM &&
             rhs[1].kind == PSA_TERM && rhs[2].kind == PSA_NONTERM)
    {
        res = reduce_binary(&rhs[0], rhs[1].tok, &rhs[2], &type);
    }

    for (size_t i = 0; i < count; i++)
    {
        item_free(&rhs[i]);
    }
    if (res != OK)
    {
        return res;
    }

    psa_item_t e = {.kind = PSA_NONTERM, .type = type};
    return vector_push(stack, &e) ? OK : INT_ERROR;
}

/* ---------------------------------------------------------------------------
 * Hlavni smycka
 * ------------------------------------------------------------------------- */

// Presune aktualni token na zasobnik a posune se na dalsi
static int shift(parser_t *p, vector_t *stack, psa_sym sym, int *depth)
{
    psa_item_t item = {.kind = PSA_TERM, .sym = sym, .tok = p->cur.type,
                       .val = p->cur.value};
    if (!vector_push(stack, &item))
    {
        return INT_ERROR;
    }
    // Hodnotu ted vlastni zasobnik
    if (owns_string(p->cur.type))
    {
        p->cur.value.str_val = NULL;
    }

    // Zanoreni zavorek sdilime s parserem kvuli koncum radku v zavorkach
    if (sym == PSA_LPAR)
    {
        (*depth)++;
        p->paren_depth++;
    }
    else if (sym == PSA_RPAR)
    {
        (*depth)--;
        p->paren_depth--;
    }
    return parser_advance(p);
}

static int psa_run(parser_t *p, vector_t *stack, data_type *type)
{
    int depth = 0;
    bool prev_operand = false;

    psa_item_t bottom = {.kind = PSA_TERM, .sym = PSA_END, .tok = TOKEN_EOF};
    if (!vector_push(stack, &bottom))
    {
        return INT_ERROR;
    }

    while (true)
    {
        psa_sym in = input_symbol(&p->cur, depth, prev_operand);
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
            TRY(shift(p, stack, in, &depth));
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
            // Na zasobniku musi zbyt prave $ E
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

int parse_expression(parser_t *p, data_type *type)
{
    vector_t stack;
    if (!vector_init(&stack, sizeof(psa_item_t)))
    {
        return INT_ERROR;
    }
    int res = psa_run(p, &stack, type);
    vector_free_with(&stack, item_free);
    return res;
}
