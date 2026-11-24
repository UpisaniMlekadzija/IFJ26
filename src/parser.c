/**
 * Project : IFJ26 language compiler
 *
 * @brief Syntax analysis (recursive descent)
 * @author Michal Suchanek
 *
 *
 * Gramatika (zaklad + FUNEXP, PARAMLISTS, VALMEM):
 *
 *    1  <program>         -> <prolog> <func_list> EOF
 *    2  <prolog>          -> IMPORT IDENTIFIER DOT MULTIPLY EOL
 *    3  <func_list>       -> <function> <func_list>
 *    4  <func_list>       -> eps
 *    5  <function>        -> <main_annot> DEF IDENTIFIER <param_lists> <opt_type> ASSIGN <func_body>
 *    6  <main_annot>      -> AT_MAIN <opt_eol>
 *    7  <main_annot>      -> eps
 *    8  <opt_eol>         -> EOL
 *    9  <opt_eol>         -> eps
 *   10  <param_lists>     -> LPAREN <params> RPAREN <param_lists>     [PARAMLISTS]
 *   11  <param_lists>     -> eps                                      [PARAMLISTS]
 *   12  <params>          -> <param> <params_n>
 *   13  <params>          -> eps
 *   14  <params_n>        -> COMMA <params_tail>
 *   15  <params_n>        -> eps
 *   16  <params_tail>     -> <param> <params_n>
 *   17  <params_tail>     -> eps                    {RPAREN.eol_before}
 *   18  <param>           -> IDENTIFIER COLON <type>
 *   19  <type>            -> INT_TYPE
 *   20  <type>            -> DOUBLE_TYPE
 *   21  <type>            -> STRING_TYPE
 *   22  <type>            -> UNIT_TYPE
 *   23  <opt_type>        -> COLON <type>
 *   24  <opt_type>        -> eps
 *   25  <func_body>       -> EOL <block>
 *   26  <func_body>       -> <expr> EOL
 *   27  <block>           -> INDENT <stmt_line> <block_n> DEDENT
 *   28  <block_n>         -> <stmt_line> <block_n>
 *   29  <block_n>         -> eps
 *   30  <stmt_line>       -> <if>
 *   31  <stmt_line>       -> <while>
 *   32  <stmt_line>       -> <stmt> <stmt_n> EOL
 *   33  <stmt_n>          -> SEMICOLON <stmt_after_semi>
 *   34  <stmt_n>          -> eps
 *   35  <stmt_after_semi> -> <stmt> <stmt_n>
 *   36  <stmt_after_semi> -> eps
 *   37  <stmt>            -> VAL IDENTIFIER <opt_type> ASSIGN <expr>
 *   38  <stmt>            -> VAR IDENTIFIER <opt_type> ASSIGN <expr>
 *   39  <stmt>            -> RETURN <ret_val>
 *   40  <stmt>            -> IDENTIFIER <stmt_id>
 *   41  <stmt>            -> <expr_nid>
 *   42  <stmt_id>         -> ASSIGN <expr>
 *   43  <stmt_id>         -> <expr_rest>
 *   44  <ret_val>         -> <expr>
 *   45  <ret_val>         -> eps
 *   46  <if>              -> IF <expr> THEN EOL <block> ELSE EOL <block>
 *   47  <while>           -> WHILE <expr> DO EOL <block>
 *   48  <call>            -> IDENTIFIER <arg_lists>
 *   49  <arg_lists>       -> LPAREN <args> RPAREN <arg_lists_n>
 *   50  <arg_lists_n>     -> <arg_lists>                              [PARAMLISTS]
 *   51  <arg_lists_n>     -> eps
 *   52  <args>            -> <expr> <args_n>                          [FUNEXP]
 *   53  <args>            -> eps
 *   54  <args_n>          -> COMMA <args_tail>
 *   55  <args_n>          -> eps
 *   56  <args_tail>       -> <expr> <args_n>                          [FUNEXP]
 *   57  <args_tail>       -> eps                    {RPAREN.eol_before}
 *
 * <expr>, <expr_nid> a <expr_rest> jsou zpracovane PSA (psa.c).
 *
 * Prubeh: scanner cte stdin jen jednou, proto se nejdriv nacte cely proud
 * tokenu do vektoru. 1. pruchod
 * provede kompletni syntaktickou analyzu a zaregistruje signatury vsech
 * funkci. Semanticke chyby z 1. pruchodu se odlozi, aby mela syntakticka
 * chyba prednost. 2. pruchod projde tytez tokeny se semantickymi akcemi.
 */

#include "parser.h"
#include "psa.h"
#include "codegen.h"
#include "error.h"
#include <stdlib.h>
#include <string.h>

// Provede volani a pri chybe vrati jeji kod
#define TRY(call)          \
    do                     \
    {                      \
        int res_ = (call); \
        if (res_ != OK)    \
            return res_;   \
    } while (0)

#define GEN(call)                                    \
    do                                               \
    {                                                \
        if (parser_semantic(p) && p->inferring == 0) \
            TRY(call);                               \
    } while (0)

static const ptoken *ptoken_at(const parser_t *p, size_t index)
{
    return VECTOR_AT_AS(&p->tokens, index, ptoken);
}

// Vlozi token ze scanneru do bufferu (buffer prevezme jeho retezec)
static int push_token(parser_t *p, const token *tok, bool eol_before)
{
    ptoken pt = {
        .tok = *tok,
        .eol_before = eol_before,
    };
    if (!vector_push(&p->tokens, &pt))
    {
        token_free(&pt.tok);
        return INT_ERROR;
    }
    return OK;
}

// Vlozi do bufferu vygenerovany token (TOKEN_INDENT / TOKEN_DEDENT)
static int push_virtual(parser_t *p, token_type type)
{
    token tok = {
        .type = type,
        .value.str_val = NULL,
        .indent = -1,
    };
    return push_token(p, &tok, false);
}

// Porovna odsazeni prvniho tokenu radku se zasobnikem odsazeni (int)
// a vygeneruje INDENT, nebo jeden ci vice DEDENT. Pokles na uroven, ktera
// na zasobniku neni, je chyba.
static int emit_indentation(parser_t *p, vector_t *indent_stack, int indent)
{
    int top = *VECTOR_TOP_AS(indent_stack, int);

    if (indent > top)
    {
        if (!vector_push(indent_stack, &indent))
        {
            return INT_ERROR;
        }
        return push_virtual(p, TOKEN_INDENT);
    }

    while (indent < top && vector_size(indent_stack) > 1)
    {
        vector_pop(indent_stack, NULL);
        TRY(push_virtual(p, TOKEN_DEDENT));
        top = *VECTOR_TOP_AS(indent_stack, int);
    }

    return indent == top ? OK : SYN_ERROR;
}

// Nacte cely vstup do bufferu. Uvnitr zavorek nevklada EOL (dalsimu tokenu
// nastavi eol_before) ani INDENT / DEDENT a kontroluje odsazeni
// pokracovacich radku. Pred EOF uzavre vsechny otevrene urovne (DEDENT).
static int read_tokens(parser_t *p)
{

    vector_t indents;
    int depth = 0;
    bool line_start = true;
    bool eol_before = false;
    int line_indent = 0;
    init_scanner();
    if (!vector_init(&indents, sizeof(int)))
    {
        return INT_ERROR;
    }
    int res = OK;
    while (res == OK)
    {
        token tok;
        res = get_next_token(&tok);
        if (res != OK)
        {
            break;
        }

        if (vector_is_empty(&indents) && !vector_push(&indents, &tok.indent))
        {
            token_free(&tok);
            res = INT_ERROR;
            break;
        }

        if (tok.type == TOKEN_EOL)
        {
            if (depth > 0)
            {
                eol_before = true;
            }
            else
            {
                res = push_token(p, &tok, false);
                line_start = true;
            }
            continue;
        }

        if (tok.type == TOKEN_EOF)
        {
            for (size_t i = 1; res == OK && i < vector_size(&indents); i++)
            {
                res = push_virtual(p, TOKEN_DEDENT);
            }
            if (res == OK)
            {
                res = push_token(p, &tok, false);
            }
            break;
        }

        if (line_start)
        {
            res = emit_indentation(p, &indents, tok.indent);
            line_indent = tok.indent;
            line_start = false;
        }
        else if (depth > 0 && tok.indent >= 0 && tok.indent <= line_indent && tok.type != TOKEN_RPAREN)
        {
            res = SYN_ERROR;
        }
        if (res != OK)
        {
            token_free(&tok);
            break;
        }

        if (tok.type == TOKEN_LPAREN)
        {
            depth++;
        }
        else if (tok.type == TOKEN_RPAREN && depth > 0)
        {
            depth--;
        }

        res = push_token(p, &tok, eol_before);
        eol_before = false;
    }

    vector_free(&indents);
    return res;
}

static void tokens_free(parser_t *p)
{
    for (size_t i = 0; i < vector_size(&p->tokens); i++)
    {
        token_free(&VECTOR_AT_AS(&p->tokens, i, ptoken)->tok);
    }
    vector_free(&p->tokens);
}

bool parser_semantic(const parser_t *p)
{
    return p->pass == PASS_SEMANTIC;
}

int parser_advance(parser_t *p)
{
    if (p->pos + 1 < vector_size(&p->tokens))
    {
        p->pos++;
    }
    p->cur = ptoken_at(p, p->pos);
    return OK;
}

const ptoken *parser_peek(const parser_t *p)
{
    if (p->pos + 1 < vector_size(&p->tokens))
    {
        return VECTOR_AT_AS(&p->tokens, p->pos + 1, ptoken);
    }
    return ptoken_at(p, p->pos);
}

// Overi typ aktualniho tokenu a posune se za nej
static int expect(parser_t *p, token_type type)
{
    if (p->cur->tok.type != type)
    {
        return SYN_ERROR;
    }
    return parser_advance(p);
}

static int take_identifier(parser_t *p, const char **name)
{
    if (p->cur->tok.type != TOKEN_IDENTIFIER)
    {
        return SYN_ERROR;
    }
    *name = p->cur->tok.value.str_val;
    return parser_advance(p);
}

// Zapamatuje si prvni semantickou chybu z 1. pruchodu
static void defer_error(parser_t *p, int err)
{
    if (p->deferred == OK)
    {
        p->deferred = err;
    }
}

static int scope_push(parser_t *p)
{
    if (!parser_semantic(p))
    {
        return OK;
    }
    struct symtbl *scope = init_symtable();
    if (scope == NULL)
    {
        return INT_ERROR;
    }
    if (!vector_push(&p->scopes, &scope))
    {
        kill_symtable(&scope);
        return INT_ERROR;
    }
    return OK;
}

static void scope_free(void *item)
{
    kill_symtable((struct symtbl **)item);
}

static void scope_pop(parser_t *p)
{
    struct symtbl *scope;
    if (parser_semantic(p) && vector_pop(&p->scopes, &scope))
    {
        kill_symtable(&scope);
    }
}

// Deklaruje promennou v aktualnim rozsahu; v nadrazenem ji smi prekryt
static int declare_var(parser_t *p, const char *name, data_type type, id_type kind)
{
    if (!parser_semantic(p))
    {
        return OK;
    }
    struct symtbl *scope = *VECTOR_TOP_AS(&p->scopes, struct symtbl *);
    if (search_symbol(scope, name) != NULL)
    {
        return SEM_ERROR_REDEF;
    }
    symbol sym = {.name = (char *)name, .Dtype = type, .IDtype = kind};
    return insert_symbol(scope, &sym) ? OK : INT_ERROR;
}

symbol *parser_find_var(parser_t *p, const char *name)
{
    for (size_t i = vector_size(&p->scopes); i > 0; i--)
    {
        symbol *sym = search_symbol(*VECTOR_AT_AS(&p->scopes, i - 1, struct symtbl *), name);
        if (sym != NULL)
        {
            return sym;
        }
    }
    return NULL;
}

// konverze
static bool type_assignable(data_type target, data_type value)
{
    return target == value || (target == DOUBLE && value == INT);
}

// 1. pruchod: zaregistruje funkci; chyby redefinice se odkladaji
static int register_function(parser_t *p, const char *name)
{
    p->reg_func = VECTOR_NPOS;
    if (p->pass != PASS_SIGNATURES)
    {
        return OK;
    }
    if (semantic_find_function(&p->sem, name) != NULL)
    {
        defer_error(p, SEM_ERROR_REDEF);
        return OK;
    }
    return semantic_begin_function(&p->sem, name, &p->reg_func);
}

static int register_param_list(parser_t *p)
{
    if (p->pass == PASS_SIGNATURES && p->reg_func != VECTOR_NPOS)
    {
        return semantic_begin_param_list(&p->sem, p->reg_func);
    }
    return OK;
}

static int register_param(parser_t *p, const char *name, data_type type)
{
    if (p->pass == PASS_SIGNATURES && p->reg_func != VECTOR_NPOS)
    {
        TRY(semantic_add_param(&p->sem, p->reg_func, type));
    }
    return declare_var(p, name, type, VAL);
}

// 1. pruchod: navratovy typ a kontroly vstupni funkce
static void finish_signature(parser_t *p, bool is_main, size_t param_count, bool has_type, data_type ret_type)
{
    if (p->pass != PASS_SIGNATURES)
    {
        return;
    }
    if (p->reg_func != VECTOR_NPOS)
    {
        semantic_set_return_type(&p->sem, p->reg_func, ret_type, has_type);
    }
    if (is_main)
    {
        if (++p->main_count > 1)
        {
            defer_error(p, SEM_ERROR_REDEF);
        }
        if (param_count > 0)
        {
            defer_error(p, SEM_ERROR_ARGS);
        }
        // TODO (semantika): bez uvedeneho typu overit odvozeny typ Unit
        if (has_type && ret_type != UNIT)
        {
            defer_error(p, SEM_ERROR_TYPE);
        }
    }
}

// val / var: typ inicializace a deklarace promenne
static int sem_var_def(parser_t *p, const char *name, id_type kind, bool has_type, data_type type, data_type init_type)
{
    if (parser_semantic(p) && has_type && !type_assignable(type, init_type))
    {
        return SEM_ERROR_TYPE;
    }
    return declare_var(p, name, has_type ? type : init_type, kind);
}

// Prirazeni: cil
static int sem_assign_target(parser_t *p, const char *name, data_type *target)
{
    *target = UNKNOWN;
    if (!parser_semantic(p))
    {
        return OK;
    }
    symbol *var = parser_find_var(p, name);
    if (var == NULL)
    {
        return SEM_ERROR_UNDEF;
    }
    if (var->IDtype != VAR)
    {
        return SEM_ERROR_IMMUTABLE;
    }
    *target = var->Dtype;
    return OK;
}

// Prirazeni: typ hodnoty
static int sem_assign_value(parser_t *p, data_type target, data_type type)
{
    if (parser_semantic(p) && !type_assignable(target, type))
    {
        return SEM_ERROR_TYPE;
    }
    return OK;
}

// if / while musi byt relacni vyraz
static int sem_condition(parser_t *p, data_type type)
{
    if (parser_semantic(p) && type != BOOL)
    {
        return SEM_ERROR_TYPE;
    }
    return OK;
}

// Kontext kontroly argumentu jednoho volani
typedef struct
{
    const func_info_t *fn;
    size_t list;
    size_t offset;
    size_t count;
} call_ctx_t;

// Volani: funkce musi existovat
static int sem_call_begin(parser_t *p, const char *name, call_ctx_t *call)
{
    memset(call, 0, sizeof(*call));
    if (!parser_semantic(p))
    {
        return OK;
    }
    func_info_t *fn = semantic_find_function(&p->sem, name);
    if (fn == NULL)
    {
        return SEM_ERROR_UNDEF;
    }
    TRY(parser_infer_return(p, fn));
    call->fn = fn;
    return OK;
}

// Volani: zacatek seznamu argumentu
static int sem_call_list_begin(call_ctx_t *call)
{
    call->count = 0;
    if (call->fn != NULL && call->list >= vector_size(&call->fn->list_sizes))
    {
        return SEM_ERROR_ARGS;
    }
    return OK;
}

// Volani: jeden argument proti parametru na stejne pozici
static int sem_call_argument(call_ctx_t *call, data_type type)
{
    if (call->fn != NULL)
    {
        size_t list_size = *VECTOR_AT_AS(&call->fn->list_sizes, call->list, size_t);
        if (call->count >= list_size)
        {
            return SEM_ERROR_ARGS;
        }
        data_type param = *VECTOR_AT_AS(&call->fn->params, call->offset + call->count, data_type);
        if (param != UNKNOWN && !type_assignable(param, type))
        {
            return SEM_ERROR_ARGS;
        }
    }
    call->count++;
    return OK;
}

// Volani: konec seznamu argumentu
static int sem_call_list_end(call_ctx_t *call)
{
    if (call->fn != NULL)
    {
        size_t list_size = *VECTOR_AT_AS(&call->fn->list_sizes, call->list, size_t);
        if (call->count != list_size)
        {
            return SEM_ERROR_ARGS;
        }
        call->offset += list_size;
    }
    call->list++;
    return OK;
}

// Volani: konec
static int sem_call_end(const call_ctx_t *call, data_type *type)
{
    if (call->fn != NULL && call->list != vector_size(&call->fn->list_sizes))
    {
        return SEM_ERROR_ARGS; // chybi seznam argumentu
    }
    *type = call->fn != NULL ? call->fn->ret_type : UNKNOWN;
    return OK;
}

static bool is_unit(const block_result_t *r)
{
    return !r->returns && !r->if_value && r->type == UNIT;
}

static int sem_function_end(parser_t *p, const block_result_t *res, bool is_main)
{
    if (!parser_semantic(p))
    {
        return OK;
    }
    func_info_t *fn = p->cur_fn;
    if (fn->explicit_ret)
    {
        if (fn->ret_type == UNIT || res->returns)
        {
            return OK; // Unit: hodnota se zahodi; jinak vsechny cesty vraceji
        }
        if (res->if_value || !type_assignable(fn->ret_type, res->type))
        {
            return SEM_ERROR_TYPE;
        }
        return OK;
    }
    // Bez uvedeneho typu: odvodit z tela (return tu byt nemuze, hlida ho parse_ret_val)
    if (res->if_value)
    {
        return SEM_ERROR_TYPE;
    }
    if (is_main && res->type != UNIT)
    {
        return SEM_ERROR_TYPE;
    }
    fn->ret_type = res->type;
    return OK;
}

// 19-22  <type> -> INT_TYPE | DOUBLE_TYPE | STRING_TYPE | UNIT_TYPE
static int parse_type(parser_t *p, data_type *type)
{
    switch (p->cur->tok.type)
    {
    case TOKEN_INT_TYPE:
        *type = INT;
        break;
    case TOKEN_DOUBLE_TYPE:
        *type = DOUBLE;
        break;
    case TOKEN_STRING_TYPE:
        *type = STRING;
        break;
    case TOKEN_UNIT_TYPE:
        *type = UNIT;
        break;
    case TOKEN_BOOLEAN:      
        *type = BOOL;
        break;
    default:
        return SYN_ERROR;
    }
    return parser_advance(p);
}

// 23  <opt_type> -> COLON <type>
// 24  <opt_type> -> eps
static int parse_opt_type(parser_t *p, bool *has_type, data_type *type)
{
    *has_type = p->cur->tok.type == TOKEN_COLON;
    *type = UNKNOWN;
    if (!*has_type)
    {
        return OK;
    }
    TRY(parser_advance(p));
    return parse_type(p, type);
}

// 2  <prolog> -> IMPORT IDENTIFIER DOT MULTIPLY EOL
static int parse_prolog(parser_t *p)
{
    TRY(expect(p, TOKEN_IMPORT));
    if (p->cur->tok.type != TOKEN_IDENTIFIER || strcmp(p->cur->tok.value.str_val, "ifj26") != 0)
    {
        return SYN_ERROR;
    }
    TRY(parser_advance(p));
    TRY(expect(p, TOKEN_DOT));
    TRY(expect(p, TOKEN_MULTIPLY));
    return expect(p, TOKEN_EOL);
}

// 8  <opt_eol> -> EOL
// 9  <opt_eol> -> eps
static int parse_opt_eol(parser_t *p)
{
    switch (p->cur->tok.type)
    {
    case TOKEN_EOL: // 8
        return parser_advance(p);
    case TOKEN_DEF: // 9
        return OK;
    default:
        return SYN_ERROR; // napr. INDENT = def za @main odsazeny
    }
}

// 6  <main_annot> -> AT_MAIN <opt_eol>
// 7  <main_annot> -> eps
static int parse_main_annot(parser_t *p, bool *is_main)
{
    switch (p->cur->tok.type)
    {
    case TOKEN_AT_MAIN: // 6
        *is_main = true;
        TRY(parser_advance(p));
        return parse_opt_eol(p);
    case TOKEN_DEF: // 7
        *is_main = false;
        return OK;
    default:
        return SYN_ERROR;
    }
}

// 18  <param> -> IDENTIFIER COLON <type>
static int parse_param(parser_t *p, size_t *param_count)
{
    const char *name;
    data_type type;
    TRY(take_identifier(p, &name));
    TRY(expect(p, TOKEN_COLON));
    TRY(parse_type(p, &type));
    (*param_count)++;
    TRY(register_param(p, name, type));
    GEN(cg_function_param(name)); // CODEGEN G4
    return OK;
}

static int parse_params_n(parser_t *p, size_t *param_count);

// 16  <params_tail> -> <param> <params_n>
// 17  <params_tail> -> eps                 {RPAREN.eol_before}
static int parse_params_tail(parser_t *p, size_t *param_count)
{
    switch (p->cur->tok.type)
    {
    case TOKEN_IDENTIFIER: // 16
        TRY(parse_param(p, param_count));
        return parse_params_n(p, param_count);
    case TOKEN_RPAREN: // 17: koncova carka jen pred koncem radku
        return p->cur->eol_before ? OK : SYN_ERROR;
    default:
        return SYN_ERROR;
    }
}

// 14  <params_n> -> COMMA <params_tail>
// 15  <params_n> -> eps
static int parse_params_n(parser_t *p, size_t *param_count)
{
    switch (p->cur->tok.type)
    {
    case TOKEN_COMMA: // 14
        TRY(parser_advance(p));
        return parse_params_tail(p, param_count);
    case TOKEN_RPAREN: // 15
        return OK;
    default:
        return SYN_ERROR;
    }
}

// 12  <params> -> <param> <params_n>
// 13  <params> -> eps
static int parse_params(parser_t *p, size_t *param_count)
{
    switch (p->cur->tok.type)
    {
    case TOKEN_IDENTIFIER: // 12
        TRY(parse_param(p, param_count));
        return parse_params_n(p, param_count);
    case TOKEN_RPAREN: // 13
        return OK;
    default:
        return SYN_ERROR;
    }
}

// 10  <param_lists> -> LPAREN <params> RPAREN <param_lists>
// 11  <param_lists> -> eps
// (bez PARAMLISTS prave jeden seznam). Semantika: register_param_list
static int parse_param_lists(parser_t *p, size_t *param_count)
{
    switch (p->cur->tok.type)
    {
    case TOKEN_LPAREN: // 10
        TRY(register_param_list(p));
        TRY(parser_advance(p));
        TRY(parse_params(p, param_count));
        TRY(expect(p, TOKEN_RPAREN));
        if (!EXT_PARAMLISTS)
        {
            return OK; // zaklad: prave jeden seznam
        }
        return parse_param_lists(p, param_count);
    case TOKEN_COLON: // 11
    case TOKEN_ASSIGN:
        return EXT_PARAMLISTS ? OK : SYN_ERROR;
    default:
        return SYN_ERROR;
    }
}

static int parse_block(parser_t *p, block_result_t *res);

// 25  <func_body> -> EOL <block>
// 26  <func_body> -> <expr> EOL
static int parse_func_body(parser_t *p, block_result_t *res)
{
    if (p->cur->tok.type == TOKEN_EOL) // 25
    {
        TRY(parser_advance(p));
        return parse_block(p, res);
    }
    // 26
    *res = (block_result_t){.type = UNKNOWN, .has_value = true}; // CODEGEN: hodnota = vysledek funkce
    TRY(parse_expression(p, &res->type));
    return expect(p, TOKEN_EOL);
}

// 5  <function> -> <main_annot> DEF IDENTIFIER <param_lists> <opt_type> ASSIGN <func_body>
static int parse_function(parser_t *p)
{
    bool is_main;
    const char *name;
    size_t param_count = 0;
    bool has_type;
    data_type ret_type;
    block_result_t res;

    size_t start = p->pos; // zacatek definice (pro odvozeni navratoveho typu)
    TRY(parse_main_annot(p, &is_main));
    TRY(expect(p, TOKEN_DEF));
    TRY(take_identifier(p, &name));
    p->cur_fn = parser_semantic(p) ? semantic_find_function(&p->sem, name) : NULL;
    TRY(register_function(p, name));
    if (p->pass == PASS_SIGNATURES && p->reg_func != VECTOR_NPOS)
    {
        semantic_set_body(&p->sem, p->reg_func, start);
    }
    // CODEGEN G3: returns_unit z tabulky funkci (signatura znama z 1. pruchodu)
    GEN(cg_function_start(name, is_main, p->cur_fn->explicit_ret && p->cur_fn->ret_type == UNIT));
    TRY(scope_push(p)); // rozsah parametru (telo-blok ma vlastni vnoreny)
    TRY(parse_param_lists(p, &param_count));
    TRY(parse_opt_type(p, &has_type, &ret_type));
    finish_signature(p, is_main, param_count, has_type, ret_type);
    TRY(expect(p, TOKEN_ASSIGN));
    TRY(parse_func_body(p, &res));
    TRY(sem_function_end(p, &res, is_main));

    // CODEGEN G5: vysledek tela na zasobnik (telo nekoncici vyrazem ma vysledek ())
    if (!res.has_value)
    {
        GEN(cg_push_unit());
    }
    else if (parser_semantic(p) && p->cur_fn->ret_type == DOUBLE && res.type == INT)
    {
        GEN(cg_int_to_double());
    }
    GEN(cg_function_end());
    scope_pop(p);
    return OK;
}

// Odvodi navratovy typ funkce bez uvedeneho typu (2. pruchod, na pozadani):
// projde jeji definici znovu a vrati se zpet. Rekurze bez typu je chyba 6.
int parser_infer_return(parser_t *p, func_info_t *fn)
{
    if (!parser_semantic(p) || fn->builtin || fn->explicit_ret || fn->ret_type != UNKNOWN)
    {
        return OK; // typ je znamy
    }
    if (fn->inferring)
    {
        return SEM_ERROR_TYPE; // rekurze bez uvedeneho navratoveho typu
    }

    // Ulozit stav a prejit na definici funkce s prazdnymi rozsahy
    size_t saved_pos = p->pos;
    func_info_t *saved_fn = p->cur_fn;
    vector_t saved_scopes = p->scopes;
    int saved_depth = p->block_depth;
    p->block_depth = 0;
    vector_init(&p->scopes, sizeof(struct symtbl *));
    fn->inferring = true;
    p->inferring++;
    p->pos = fn->body_pos;
    p->cur = ptoken_at(p, p->pos);

    int res = parse_function(p);

    // Obnovit stav (i pri chybe)
    vector_free_with(&p->scopes, scope_free);
    p->scopes = saved_scopes;
    p->pos = saved_pos;
    p->cur = ptoken_at(p, saved_pos);
    p->cur_fn = saved_fn;
    p->block_depth = saved_depth;
    fn->inferring = false;
    p->inferring--;
    return res;
}

// 3  <func_list> -> <function> <func_list>
// 4  <func_list> -> eps
static int parse_func_list(parser_t *p)
{
    switch (p->cur->tok.type)
    {
    case TOKEN_AT_MAIN: // 3
    case TOKEN_DEF:
        TRY(parse_function(p));
        return parse_func_list(p);
    case TOKEN_EOF: // 4
        return OK;
    default:
        return SYN_ERROR; // napr. INDENT = funkce odsazena na nejvyssi urovni
    }
}

// 1  <program> -> <prolog> <func_list> EOF
// Semantika: v 1. pruchodu bez @main odlozit SEM_ERROR_UNDEF
static int parse_program_body(parser_t *p)
{
    TRY(parse_prolog(p));
    TRY(parse_func_list(p));
    if (p->cur->tok.type != TOKEN_EOF)
    {
        return SYN_ERROR;
    }
    if (p->pass == PASS_SIGNATURES && p->main_count == 0)
    {
        defer_error(p, SEM_ERROR_UNDEF); // chybi vstupni funkce
    }
    return OK;
}

static int parse_stmt_line(parser_t *p, block_result_t *res);
// 28  <block_n> -> <stmt_line> <block_n>
// 29  <block_n> -> eps
static int parse_block_n(parser_t *p, block_result_t *res)
{
    if (p->cur->tok.type == TOKEN_DEDENT) // 29: konec bloku
    {
        return OK;
    }
    // 28: neplatny zacatek prikazu odmitne parse_stmt_line (resp. PSA)
    TRY(parse_stmt_line(p, res));
    return parse_block_n(p, res);
}

// 27  <block> -> INDENT <stmt_line> <block_n> DEDENT
static int parse_block(parser_t *p, block_result_t *res)
{
    TRY(expect(p, TOKEN_INDENT)); // chybi-li, je blok prazdny -> chyba 2
    TRY(scope_push(p));
    p->block_depth++;
    GEN(cg_block_start()); // CODEGEN
    TRY(parse_stmt_line(p, res));
    TRY(parse_block_n(p, res));
    TRY(expect(p, TOKEN_DEDENT));
    GEN(cg_block_end()); // CODEGEN
    p->block_depth--;
    scope_pop(p);
    return OK;
}
// 46  <if> -> IF <expr> THEN EOL <block> [ELSE (EOL <block> | <if>)]
static int parse_if(parser_t *p, block_result_t *res)
{
    data_type type;
    int id = 0;
    block_result_t then_res;
    block_result_t else_res = {.type = UNIT};
    bool has_else = false;
    TRY(expect(p, TOKEN_IF));
    TRY(parse_expression(p, &type));
    TRY(sem_condition(p, type));
    GEN(cg_if_start(&id));
    TRY(expect(p, TOKEN_THEN));
    TRY(expect(p, TOKEN_EOL));
    TRY(parse_block(p, &then_res));
    GEN(cg_if_else(id));
    if (p->cur->tok.type == TOKEN_ELSE)
    {
        has_else = true;
        TRY(parser_advance(p));
        if (p->cur->tok.type == TOKEN_IF)
        {
            TRY(parse_if(p, &else_res));
        }
        else
        {
            TRY(expect(p, TOKEN_EOL));
            TRY(parse_block(p, &else_res));
        }
    }
    GEN(cg_if_end(id));

    res->type = UNIT;
    res->returns = has_else && then_res.returns && else_res.returns;
    res->if_value = has_else && !res->returns && !(is_unit(&then_res) && is_unit(&else_res));
    res->has_value = false;
    return OK;
}
// 47  <while> -> WHILE <expr> DO EOL <block>
static int parse_while(parser_t *p, block_result_t *res)
{
    data_type type;
    int id = 0;
    block_result_t body_res;
    TRY(expect(p, TOKEN_WHILE));
    GEN(cg_while_start(&id)); // CODEGEN G14: pred podminkou (vyhodnoti se v kazde iteraci)
    TRY(parse_expression(p, &type));
    TRY(sem_condition(p, type));
    GEN(cg_while_body(id)); // CODEGEN G15: podminka je na zasobniku
    TRY(expect(p, TOKEN_DO));
    TRY(expect(p, TOKEN_EOL));
    TRY(parse_block(p, &body_res));
    GEN(cg_while_end(id)); // CODEGEN G16
    *res = (block_result_t){.type = UNIT};
    return OK;
}

// 44  <ret_val> -> <expr>
// 45  <ret_val> -> eps
static int parse_ret_val(parser_t *p)
{
    bool sem = parser_semantic(p);
    if (sem && !p->cur_fn->explicit_ret)
    {
        return SEM_ERROR_TYPE;
    }
    switch (p->cur->tok.type)
    {
    case TOKEN_EOL:
    case TOKEN_SEMICOLON:
        if (sem && p->cur_fn->ret_type != UNIT)
        {
            return SEM_ERROR_TYPE;
        }
        GEN(cg_return(false)); // CODEGEN G9
        return OK;
    default:
    {
        data_type type;
        TRY(parse_expression(p, &type));
        if (sem && p->cur_fn->ret_type != UNIT && !type_assignable(p->cur_fn->ret_type, type))
        {
            return SEM_ERROR_TYPE;
        }
        if (sem && p->cur_fn->ret_type == DOUBLE && type == INT)
        {
            GEN(cg_int_to_double()); // CODEGEN
        }
        GEN(cg_return(true)); // CODEGEN G10
        return OK;
    }
    }
}

// 42  <stmt_id> -> ASSIGN <expr>
// 43  <stmt_id> -> <expr_rest>
static int parse_stmt_id(parser_t *p, const ptoken *first, block_result_t *res)
{
    data_type type;
    *res = (block_result_t){.type = UNIT};
    if (p->cur->tok.type == TOKEN_ASSIGN)
    {
        data_type target;
        TRY(sem_assign_target(p, first->tok.value.str_val, &target));
        TRY(parser_advance(p));
        TRY(parse_expression(p, &type));
        TRY(sem_assign_value(p, target, type));
        if (target == DOUBLE && type == INT)
        {
            GEN(cg_int_to_double()); // CODEGEN
        }
        GEN(cg_assign(first->tok.value.str_val)); // CODEGEN G7
        return OK;
    }
    TRY(parse_expression_rest(p, first, &res->type));
    res->has_value = true; // CODEGEN G8: zahodi se, pokud nejde o vysledek funkce
    return OK;
}

// 37  <stmt> -> VAL IDENTIFIER <opt_type> ASSIGN <expr>
// 38  <stmt> -> VAR IDENTIFIER <opt_type> ASSIGN <expr>
// 39  <stmt> -> RETURN <ret_val>
// 40  <stmt> -> IDENTIFIER <stmt_id>
// 41  <stmt> -> <expr_nid>
static int parse_stmt(parser_t *p, block_result_t *res)
{
    *res = (block_result_t){.type = UNIT};
    switch (p->cur->tok.type)
    {
    case TOKEN_VAL:
    case TOKEN_VAR:
    {
        id_type kind = p->cur->tok.type == TOKEN_VAL ? VAL : VAR;
        const char *name;
        bool has_type;
        data_type var_type;
        data_type init_type;
        TRY(parser_advance(p));
        TRY(take_identifier(p, &name));
        TRY(parse_opt_type(p, &has_type, &var_type));
        TRY(expect(p, TOKEN_ASSIGN));
        TRY(parse_expression(p, &init_type));
        TRY(sem_var_def(p, name, kind, has_type, var_type, init_type));
        if (has_type && var_type == DOUBLE && init_type == INT)
        {
            GEN(cg_int_to_double()); // CODEGEN
        }
        GEN(cg_var_def(name)); // CODEGEN G6
        return OK;
    }
    case TOKEN_RETURN:
        res->returns = true;
        TRY(parser_advance(p));
        return parse_ret_val(p);
    case TOKEN_IDENTIFIER:
    {
        const ptoken *first = p->cur;
        TRY(parser_advance(p));
        return parse_stmt_id(p, first, res);
    }
    default:
        TRY(parse_expression(p, &res->type));
        res->has_value = true; // CODEGEN G8: zahodi se, pokud nejde o vysledek funkce
        return OK;
    }
}

static int parse_stmt_n(parser_t *p, block_result_t *res);

// 35  <stmt_after_semi> -> <stmt> <stmt_n>
// 36  <stmt_after_semi> -> eps
static int parse_stmt_after_semi(parser_t *p, block_result_t *res)
{
    if (p->cur->tok.type == TOKEN_EOL) // 36: koncovy strednik (res zustava z posledniho prikazu)
    {
        return OK;
    }
    TRY(parse_stmt(p, res)); // 35
    return parse_stmt_n(p, res);
}

// 33  <stmt_n> -> SEMICOLON <stmt_after_semi>
// 34  <stmt_n> -> eps
static int parse_stmt_n(parser_t *p, block_result_t *res)
{
    switch (p->cur->tok.type)
    {
    case TOKEN_SEMICOLON: // 33
        if (res->has_value) // CODEGEN G8: za strednikem nasleduje dalsi prikaz
        {
            GEN(cg_discard());
            res->has_value = false;
        }
        TRY(parser_advance(p));
        return parse_stmt_after_semi(p, res);
    case TOKEN_EOL: // 34
        return OK;
    default:
        return SYN_ERROR;
    }
}

// 30  <stmt_line> -> <if>
// 31  <stmt_line> -> <while>
// 32  <stmt_line> -> <stmt> <stmt_n> EOL
static int parse_stmt_line(parser_t *p, block_result_t *res)
{
    switch (p->cur->tok.type)
    {
    case TOKEN_IF: // 30
        return parse_if(p, res);
    case TOKEN_WHILE: // 31
        return parse_while(p, res);
    default: // 32
        TRY(parse_stmt(p, res));
        TRY(parse_stmt_n(p, res));
        TRY(expect(p, TOKEN_EOL));
        // CODEGEN G8: hodnota vyrazu zustane jen jako vysledek tela funkce
        // (posledni prikaz bloku na urovni 1), jinak se zahodi
        bool function_result = p->cur->tok.type == TOKEN_DEDENT && p->block_depth == 1;
        if (res->has_value && !function_result)
        {
            GEN(cg_discard());
            res->has_value = false;
        }
        return OK;
    }
}

static int parse_args_n(parser_t *p, call_ctx_t *call);

// CODEGEN G17: Int argument do Double parametru -> konverze (argument je na vrcholu)
static int gen_arg_conversion(parser_t *p, const call_ctx_t *call, data_type type)
{
    if (call->fn == NULL || type != INT)
    {
        return OK;
    }
    data_type param = *VECTOR_AT_AS(&call->fn->params, call->offset + call->count - 1, data_type);
    if (param == DOUBLE)
    {
        GEN(cg_int_to_double());
    }
    return OK;
}

// 56  <args_tail> -> <expr> <args_n>
// 57  <args_tail> -> eps                 {RPAREN.eol_before}
static int parse_args_tail(parser_t *p, call_ctx_t *call)
{
    if (p->cur->tok.type == TOKEN_RPAREN) // 57: koncova carka jen pred koncem radku
    {
        return p->cur->eol_before ? OK : SYN_ERROR;
    }
    data_type type; // 56
    TRY(parse_expression(p, &type));
    TRY(sem_call_argument(call, type));
    TRY(gen_arg_conversion(p, call, type)); // CODEGEN G17
    return parse_args_n(p, call);
}

// 54  <args_n> -> COMMA <args_tail>
// 55  <args_n> -> eps
static int parse_args_n(parser_t *p, call_ctx_t *call)
{
    switch (p->cur->tok.type)
    {
    case TOKEN_COMMA: // 54
        TRY(parser_advance(p));
        return parse_args_tail(p, call);
    case TOKEN_RPAREN: // 55
        return OK;
    default:
        return SYN_ERROR;
    }
}

// 52  <args> -> <expr> <args_n>
// 53  <args> -> eps
static int parse_args(parser_t *p, call_ctx_t *call)
{
    if (p->cur->tok.type == TOKEN_RPAREN) // 53: prazdny seznam
    {
        return OK;
    }
    data_type type;
    TRY(parse_expression(p, &type));
    TRY(sem_call_argument(call, type));
    TRY(gen_arg_conversion(p, call, type)); // CODEGEN G17
    return parse_args_n(p, call);
}

// 49  <arg_lists>   -> LPAREN <args> RPAREN <arg_lists_n>
// 50  <arg_lists_n> -> <arg_lists>                  [PARAMLISTS]
// 51  <arg_lists_n> -> eps
static int parse_arg_lists(parser_t *p, call_ctx_t *call)
{
    TRY(sem_call_list_begin(call));
    TRY(expect(p, TOKEN_LPAREN));
    TRY(parse_args(p, call));
    TRY(expect(p, TOKEN_RPAREN));
    TRY(sem_call_list_end(call));
    if (EXT_PARAMLISTS && p->cur->tok.type == TOKEN_LPAREN) // 50: dalsi seznam
    {
        return parse_arg_lists(p, call);
    }
    return OK;
}

// 48  <call> -> IDENTIFIER <arg_lists>
int parser_parse_call(parser_t *p, const char *name, data_type *type)
{
    call_ctx_t call;
    TRY(sem_call_begin(p, name, &call));
    TRY(parse_arg_lists(p, &call));
    TRY(sem_call_end(&call, type));
    GEN(cg_call(name)); // CODEGEN G18: argumenty jsou na zasobniku
    return OK;
}

// Projde cely proud tokenu od zacatku v danem pruchodu
static int run_pass(parser_t *p, parser_pass_t pass)
{
    p->pass = pass;
    p->pos = 0;
    p->cur = ptoken_at(p, 0);
    p->reg_func = VECTOR_NPOS;
    return parse_program_body(p);
}

int parse_program(void)
{
    parser_t p;
    memset(&p, 0, sizeof(p));
    vector_init(&p.tokens, sizeof(ptoken));
    vector_init(&p.scopes, sizeof(struct symtbl *));

    int res = semantic_init(&p.sem);
    if (res != OK)
    {
        return res;
    }

    res = read_tokens(&p);
    if (res == OK)
    {
        res = run_pass(&p, PASS_SIGNATURES);
    }
    if (res == OK)
    {
        res = p.deferred;
    }
    if (res == OK)
    {
        res = run_pass(&p, PASS_SEMANTIC);
    }

    // Pri chybe mohou na zasobniku zustat neuzavrene rozsahy
    vector_free_with(&p.scopes, scope_free);
    tokens_free(&p);
    semantic_free(&p.sem);
    return res;
}