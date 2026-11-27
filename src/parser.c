/**
 * Project : IFJ26 language compiler
 *
 * @brief Syntax analysis (recursive descent)
 * @author Michal Suchanek
 *
 * Flow: the scanner reads stdin only once, so the whole token stream is
 * loaded into a vector first. The 1st pass performs a complete syntax
 * analysis and registers the signatures of all functions. Semantic errors
 * from the 1st pass are deferred so that a syntax error takes precedence.
 * The 2nd pass goes through the same tokens with semantic actions.
 */

#include "parser.h"
#include "psa.h"
#include "codegen.h"
#include "error.h"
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

/**
 * @brief
 * Returns the buffered token at the given index.
 */
static const ptoken *ptoken_at(const parser_t *p, size_t index)
{
    return VECTOR_AT_AS(&p->tokens, index, ptoken);
}

/**
 * @brief
 * Pushes a token from the scanner into the buffer (the buffer takes ownership of its string)
 */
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

/**
 * @brief
 * Pushes a generated token (TOKEN_INDENT / TOKEN_DEDENT) into the buffer
 */
static int push_virtual(parser_t *p, token_type type)
{
    token tok = {
        .type = type,
        .value.str_val = NULL,
        .indent = -1,
    };
    return push_token(p, &tok, false);
}

/**
 * @brief
 * Compares the indentation of the first token on a line with the indentation stack (int)
 * and generates INDENT, or one or more DEDENTs. A decrease to a level that
 * is not on the stack is an error.
 */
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

/**
 * @brief
 * Loads the whole input into the buffer. Inside parentheses it inserts no EOL (it sets
 * eol_before of the next token) nor INDENT / DEDENT and checks the indentation
 * of continuation lines. Before EOF it closes all open levels (DEDENT).
 */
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

/**
 * @brief
 * Frees all buffered tokens and the buffer itself.
 */
static void tokens_free(parser_t *p)
{
    for (size_t i = 0; i < vector_size(&p->tokens); i++)
    {
        token_free(&VECTOR_AT_AS(&p->tokens, i, ptoken)->tok);
    }
    vector_free(&p->tokens);
}

/**
 * @brief
 * Returns true if the semantic pass is in progress.
 */
bool parser_semantic(const parser_t *p)
{
    return p->pass == PASS_SEMANTIC;
}

/**
 * @brief
 * Moves to the next token, stays on the last one at the end of the buffer.
 */
int parser_advance(parser_t *p)
{
    if (p->pos + 1 < vector_size(&p->tokens))
    {
        p->pos++;
    }
    p->cur = ptoken_at(p, p->pos);
    return OK;
}

/**
 * @brief
 * Returns the next token without advancing.
 */
const ptoken *parser_peek(const parser_t *p)
{
    if (p->pos + 1 < vector_size(&p->tokens))
    {
        return VECTOR_AT_AS(&p->tokens, p->pos + 1, ptoken);
    }
    return ptoken_at(p, p->pos);
}

/**
 * @brief
 * Checks the type of the current token and moves past it
 */
static int expect(parser_t *p, token_type type)
{
    if (p->cur->tok.type != type)
    {
        return SYN_ERROR;
    }
    return parser_advance(p);
}

/**
 * @brief
 * Stores the name of the current identifier and moves past it.
 */
static int take_identifier(parser_t *p, const char **name)
{
    if (p->cur->tok.type != TOKEN_IDENTIFIER)
    {
        return SYN_ERROR;
    }
    *name = p->cur->tok.value.str_val;
    return parser_advance(p);
}

/**
 * @brief
 * Remembers the first semantic error from the 1st pass
 */
static void defer_error(parser_t *p, int err)
{
    if (p->deferred == OK)
    {
        p->deferred = err;
    }
}

/**
 * @brief
 * Pushes a new empty scope in the semantic pass.
 */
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

/**
 * @brief
 * Frees one scope of the scope stack.
 */
static void scope_free(void *item)
{
    kill_symtable((struct symtbl **)item);
}

/**
 * @brief
 * Pops and frees the innermost scope in the semantic pass.
 */
static void scope_pop(parser_t *p)
{
    struct symtbl *scope;
    if (parser_semantic(p) && vector_pop(&p->scopes, &scope))
    {
        kill_symtable(&scope);
    }
}

/**
 * @brief
 * Declares a variable in the current scope; it may shadow one in an enclosing scope
 */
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

/**
 * @brief
 * Finds a variable starting from the innermost scope, otherwise returns NULL.
 */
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

/**
 * @brief
 * Returns true if a value of type value can be assigned to type target (incl. Int -> Double)
 */
static bool type_assignable(data_type target, data_type value)
{
    return target == value || (target == DOUBLE && value == INT);
}

/**
 * @brief
 * 1st pass: registers the function; redefinition errors are deferred
 */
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

/**
 * @brief
 * 1st pass: starts a new parameter list of the registered function.
 */
static int register_param_list(parser_t *p)
{
    if (p->pass == PASS_SIGNATURES && p->reg_func != VECTOR_NPOS)
    {
        return semantic_begin_param_list(&p->sem, p->reg_func);
    }
    return OK;
}

/**
 * @brief
 * Registers a parameter in the signature (1st pass) and declares it as a variable (2nd pass).
 */
static int register_param(parser_t *p, const char *name, data_type type)
{
    if (p->pass == PASS_SIGNATURES && p->reg_func != VECTOR_NPOS)
    {
        TRY(semantic_add_param(&p->sem, p->reg_func, type));
    }
    return declare_var(p, name, type, VAL);
}

/**
 * @brief
 * 1st pass: return type and checks of the entry function
 */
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
        if (has_type && ret_type != UNIT)
        {
            defer_error(p, SEM_ERROR_TYPE);
        }
    }
}

/**
 * @brief
 * val / var: type of the initialization and declaration of the variable
 */
static int sem_var_def(parser_t *p, const char *name, id_type kind, bool has_type, data_type type, data_type init_type)
{
    if (parser_semantic(p) && has_type && !type_assignable(type, init_type))
    {
        return SEM_ERROR_TYPE;
    }
    return declare_var(p, name, has_type ? type : init_type, kind);
}

/**
 * @brief
 * Assignment: target
 */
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

/**
 * @brief
 * Assignment: type of the value
 */
static int sem_assign_value(parser_t *p, data_type target, data_type type)
{
    if (parser_semantic(p) && !type_assignable(target, type))
    {
        return SEM_ERROR_TYPE;
    }
    return OK;
}

/**
 * @brief
 * The condition of if / while must be of type Boolean
 */
static int sem_condition(parser_t *p, data_type type)
{
    if (parser_semantic(p) && type != BOOL)
    {
        return SEM_ERROR_TYPE;
    }
    return OK;
}

// Context of the argument check of one call
typedef struct
{
    const func_info_t *fn;
    size_t list;
    size_t offset;
    size_t count;
} call_ctx_t;

/**
 * @brief
 * Call: the function must exist
 */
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

/**
 * @brief
 * Call: start of an argument list
 */
static int sem_call_list_begin(call_ctx_t *call)
{
    call->count = 0;
    if (call->fn != NULL && call->list >= vector_size(&call->fn->list_sizes))
    {
        return SEM_ERROR_ARGS;
    }
    return OK;
}

/**
 * @brief
 * Call: one argument against the parameter at the same position
 */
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

/**
 * @brief
 * Call: end of an argument list
 */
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

/**
 * @brief
 * Call: end
 */
static int sem_call_end(const call_ctx_t *call, data_type *type)
{
    if (call->fn != NULL && call->list != vector_size(&call->fn->list_sizes))
    {
        return SEM_ERROR_ARGS; // an argument list is missing
    }
    *type = call->fn != NULL ? call->fn->ret_type : UNKNOWN;
    return OK;
}

/**
 * @brief
 * Returns true if the block result is a plain Unit value.
 */
static bool is_unit(const block_result_t *r)
{
    return !r->returns && !r->if_value && r->type == UNIT;
}

/**
 * @brief
 * Checks the result of the function body against the return type, or infers the return type.
 */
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
            return OK; // Unit: the value is discarded; otherwise all paths return
        }
        if (res->if_value || !type_assignable(fn->ret_type, res->type))
        {
            return SEM_ERROR_TYPE;
        }
        return OK;
    }
    // Without a declared type: infer from the body (return cannot be here, parse_ret_val guards it)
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

/**
 * @brief
 * Parses a type name.
 * 19-22  <type> -> INT_TYPE | DOUBLE_TYPE | STRING_TYPE | UNIT_TYPE | BOOLEAN
 */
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

/**
 * @brief
 * Parses an optional type annotation.
 * 23  <opt_type> -> COLON <type>
 * 24  <opt_type> -> eps
 */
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

/**
 * @brief
 * Parses the program prolog import ifj26.*.
 * 2  <prolog> -> IMPORT IDENTIFIER DOT MULTIPLY EOL
 */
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

/**
 * @brief
 * Parses an optional EOL after the @main annotation.
 * 8  <opt_eol> -> EOL
 * 9  <opt_eol> -> eps
 */
static int parse_opt_eol(parser_t *p)
{
    switch (p->cur->tok.type)
    {
    case TOKEN_EOL: // 8
        return parser_advance(p);
    case TOKEN_DEF: // 9
        return OK;
    default:
        return SYN_ERROR; // e.g. INDENT = def after @main is indented
    }
}

/**
 * @brief
 * Parses the optional @main annotation.
 * 6  <main_annot> -> AT_MAIN <opt_eol>
 * 7  <main_annot> -> eps
 */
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

/**
 * @brief
 * Parses one parameter and registers it.
 * 18  <param> -> IDENTIFIER COLON <type>
 */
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

/**
 * @brief
 * Parses a parameter after a comma, or a trailing comma.
 * 16  <params_tail> -> <param> <params_n>
 * 17  <params_tail> -> eps                 {RPAREN.eol_before}
 */
static int parse_params_tail(parser_t *p, size_t *param_count)
{
    switch (p->cur->tok.type)
    {
    case TOKEN_IDENTIFIER: // 16
        TRY(parse_param(p, param_count));
        return parse_params_n(p, param_count);
    case TOKEN_RPAREN: // 17: trailing comma only before the end of a line
        return p->cur->eol_before ? OK : SYN_ERROR;
    default:
        return SYN_ERROR;
    }
}

/**
 * @brief
 * Parses the continuation of a parameter list after a parameter.
 * 14  <params_n> -> COMMA <params_tail>
 * 15  <params_n> -> eps
 */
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

/**
 * @brief
 * Parses the parameters of one parameter list.
 * 12  <params> -> <param> <params_n>
 * 13  <params> -> eps
 */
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

/**
 * @brief
 * Parses the parameter lists of a function definition.
 * 10  <param_lists> -> LPAREN <params> RPAREN <param_lists>
 * 11  <param_lists> -> eps
 * (without PARAMLISTS exactly one list). Semantics: register_param_list
 */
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
            return OK; // base: exactly one list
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

/**
 * @brief
 * Parses the body of a function: a block or a single expression.
 * 25  <func_body> -> EOL <block>
 * 26  <func_body> -> <expr> EOL
 */
static int parse_func_body(parser_t *p, block_result_t *res)
{
    if (p->cur->tok.type == TOKEN_EOL) // 25
    {
        TRY(parser_advance(p));
        return parse_block(p, res);
    }
    // 26
    *res = (block_result_t){.type = UNKNOWN, .has_value = true}; // CODEGEN: value = result of the function
    TRY(parse_expression(p, &res->type));
    return expect(p, TOKEN_EOL);
}

/**
 * @brief
 * Parses a function definition.
 * 5  <function> -> <main_annot> DEF IDENTIFIER <param_lists> <opt_type> ASSIGN <func_body>
 */
static int parse_function(parser_t *p)
{
    bool is_main;
    const char *name;
    size_t param_count = 0;
    bool has_type;
    data_type ret_type;
    block_result_t res;

    size_t start = p->pos; // start of the definition (for return type inference)
    TRY(parse_main_annot(p, &is_main));
    TRY(expect(p, TOKEN_DEF));
    TRY(take_identifier(p, &name));
    p->cur_fn = parser_semantic(p) ? semantic_find_function(&p->sem, name) : NULL;
    TRY(register_function(p, name));
    if (p->pass == PASS_SIGNATURES && p->reg_func != VECTOR_NPOS)
    {
        semantic_set_body(&p->sem, p->reg_func, start);
    }
    // CODEGEN G3: returns_unit from the function table (signature known from the 1st pass)
    GEN(cg_function_start(name, is_main, p->cur_fn->explicit_ret && p->cur_fn->ret_type == UNIT));
    TRY(scope_push(p)); // scope of parameters (the body block has its own nested one)
    TRY(parse_param_lists(p, &param_count));
    TRY(parse_opt_type(p, &has_type, &ret_type));
    finish_signature(p, is_main, param_count, has_type, ret_type);
    TRY(expect(p, TOKEN_ASSIGN));
    TRY(parse_func_body(p, &res));
    TRY(sem_function_end(p, &res, is_main));

    // CODEGEN G5: result of the body onto the stack (a body not ending with an expression has the result ())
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

/**
 * @brief
 * Infers the return type of a function without a declared type (2nd pass, on demand):
 * goes through its definition again and returns back. Recursion without a type is error 6.
 */
int parser_infer_return(parser_t *p, func_info_t *fn)
{
    if (!parser_semantic(p) || fn->builtin || fn->explicit_ret || fn->ret_type != UNKNOWN)
    {
        return OK; // the type is known
    }
    if (fn->inferring)
    {
        return SEM_ERROR_TYPE; // recursion without a declared return type
    }

    // Save the state and move to the function definition with empty scopes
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

    // Restore the state (even on error)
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

/**
 * @brief
 * Parses the list of function definitions.
 * 3  <func_list> -> <function> <func_list>
 * 4  <func_list> -> eps
 */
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
        return SYN_ERROR; // e.g. INDENT = function indented at the top level
    }
}

/**
 * @brief
 * Parses the whole program.
 * 1  <program> -> <prolog> <func_list> EOF
 * Semantics: in the 1st pass without @main defer SEM_ERROR_UNDEF
 */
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
        defer_error(p, SEM_ERROR_UNDEF); // the entry function is missing
    }
    return OK;
}

static int parse_stmt_line(parser_t *p, block_result_t *res);
/**
 * @brief
 * Parses the remaining lines of a block.
 * 28  <block_n> -> <stmt_line> <block_n>
 * 29  <block_n> -> eps
 */
static int parse_block_n(parser_t *p, block_result_t *res)
{
    if (p->cur->tok.type == TOKEN_DEDENT) // 29: end of the block
    {
        return OK;
    }
    // 28: an invalid start of a statement is rejected by parse_stmt_line (or PSA)
    TRY(parse_stmt_line(p, res));
    return parse_block_n(p, res);
}

/**
 * @brief
 * Parses an indented block of statements in its own scope.
 * 27  <block> -> INDENT <stmt_line> <block_n> DEDENT
 */
static int parse_block(parser_t *p, block_result_t *res)
{
    TRY(expect(p, TOKEN_INDENT)); // if missing, the block is empty -> error 2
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
/**
 * @brief
 * Parses an if statement with an optional else branch.
 * 46  <if> -> IF <expr> THEN EOL <block> [ELSE (EOL <block> | <if>)]
 */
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
/**
 * @brief
 * Parses a while loop.
 * 47  <while> -> WHILE <expr> DO EOL <block>
 */
static int parse_while(parser_t *p, block_result_t *res)
{
    data_type type;
    int id = 0;
    block_result_t body_res;
    TRY(expect(p, TOKEN_WHILE));
    GEN(cg_while_start(&id)); // CODEGEN G14: before the condition (it is evaluated in every iteration)
    TRY(parse_expression(p, &type));
    TRY(sem_condition(p, type));
    GEN(cg_while_body(id)); // CODEGEN G15: the condition is on the stack
    TRY(expect(p, TOKEN_DO));
    TRY(expect(p, TOKEN_EOL));
    TRY(parse_block(p, &body_res));
    GEN(cg_while_end(id)); // CODEGEN G16
    *res = (block_result_t){.type = UNIT};
    return OK;
}

/**
 * @brief
 * Parses the optional value of a return statement and checks it against the return type.
 * 44  <ret_val> -> <expr>
 * 45  <ret_val> -> eps
 */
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

/**
 * @brief
 * Parses a statement starting with an identifier: an assignment or an expression.
 * 42  <stmt_id> -> ASSIGN <expr>
 * 43  <stmt_id> -> <expr_rest>
 */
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
    res->has_value = true; // CODEGEN G8: discarded unless it is the result of the function
    return OK;
}

/**
 * @brief
 * Parses one statement.
 * 37  <stmt> -> VAL IDENTIFIER <opt_type> ASSIGN <expr>
 * 38  <stmt> -> VAR IDENTIFIER <opt_type> ASSIGN <expr>
 * 39  <stmt> -> RETURN <ret_val>
 * 40  <stmt> -> IDENTIFIER <stmt_id>
 * 41  <stmt> -> <expr_nid>
 */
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
        res->has_value = true; // CODEGEN G8: discarded unless it is the result of the function
        return OK;
    }
}

static int parse_stmt_n(parser_t *p, block_result_t *res);

/**
 * @brief
 * Parses a statement after a semicolon, or a trailing semicolon.
 * 35  <stmt_after_semi> -> <stmt> <stmt_n>
 * 36  <stmt_after_semi> -> eps
 */
static int parse_stmt_after_semi(parser_t *p, block_result_t *res)
{
    if (p->cur->tok.type == TOKEN_EOL) // 36: trailing semicolon (res stays from the last statement)
    {
        return OK;
    }
    TRY(parse_stmt(p, res)); // 35
    return parse_stmt_n(p, res);
}

/**
 * @brief
 * Parses the continuation of a line after a statement.
 * 33  <stmt_n> -> SEMICOLON <stmt_after_semi>
 * 34  <stmt_n> -> eps
 */
static int parse_stmt_n(parser_t *p, block_result_t *res)
{
    switch (p->cur->tok.type)
    {
    case TOKEN_SEMICOLON: // 33
        if (res->has_value) // CODEGEN G8: another statement follows the semicolon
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

/**
 * @brief
 * Parses one line of a block: an if, a while or statements ended by EOL.
 * 30  <stmt_line> -> <if>
 * 31  <stmt_line> -> <while>
 * 32  <stmt_line> -> <stmt> <stmt_n> EOL
 */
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
        // CODEGEN G8: the value of the expression stays only as the result of the function body
        // (last statement of the block at level 1), otherwise it is discarded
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

/**
 * @brief
 * CODEGEN G17: Int argument into a Double parameter -> conversion (the argument is on top)
 */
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

/**
 * @brief
 * Parses an argument after a comma, or a trailing comma.
 * 56  <args_tail> -> <expr> <args_n>
 * 57  <args_tail> -> eps                 {RPAREN.eol_before}
 */
static int parse_args_tail(parser_t *p, call_ctx_t *call)
{
    if (p->cur->tok.type == TOKEN_RPAREN) // 57: trailing comma only before the end of a line
    {
        return p->cur->eol_before ? OK : SYN_ERROR;
    }
    data_type type; // 56
    TRY(parse_expression(p, &type));
    TRY(sem_call_argument(call, type));
    TRY(gen_arg_conversion(p, call, type)); // CODEGEN G17
    return parse_args_n(p, call);
}

/**
 * @brief
 * Parses the continuation of an argument list after an argument.
 * 54  <args_n> -> COMMA <args_tail>
 * 55  <args_n> -> eps
 */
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

/**
 * @brief
 * Parses the arguments of one argument list.
 * 52  <args> -> <expr> <args_n>
 * 53  <args> -> eps
 */
static int parse_args(parser_t *p, call_ctx_t *call)
{
    if (p->cur->tok.type == TOKEN_RPAREN) // 53: empty list
    {
        return OK;
    }
    data_type type;
    TRY(parse_expression(p, &type));
    TRY(sem_call_argument(call, type));
    TRY(gen_arg_conversion(p, call, type)); // CODEGEN G17
    return parse_args_n(p, call);
}

/**
 * @brief
 * Parses one or more argument lists of a call.
 * 49  <arg_lists>   -> LPAREN <args> RPAREN <arg_lists_n>
 * 50  <arg_lists_n> -> <arg_lists>                  [PARAMLISTS]
 * 51  <arg_lists_n> -> eps
 */
static int parse_arg_lists(parser_t *p, call_ctx_t *call)
{
    TRY(sem_call_list_begin(call));
    TRY(expect(p, TOKEN_LPAREN));
    TRY(parse_args(p, call));
    TRY(expect(p, TOKEN_RPAREN));
    TRY(sem_call_list_end(call));
    if (EXT_PARAMLISTS && p->cur->tok.type == TOKEN_LPAREN) // 50: another list
    {
        return parse_arg_lists(p, call);
    }
    return OK;
}

/**
 * @brief
 * Parses a function call after its identifier and checks its arguments.
 * 48  <call> -> IDENTIFIER <arg_lists>
 */
int parser_parse_call(parser_t *p, const char *name, data_type *type)
{
    call_ctx_t call;
    TRY(sem_call_begin(p, name, &call));
    TRY(parse_arg_lists(p, &call));
    TRY(sem_call_end(&call, type));
    GEN(cg_call(name)); // CODEGEN G18: the arguments are on the stack
    return OK;
}

/**
 * @brief
 * Goes through the whole token stream from the start in the given pass
 */
static int run_pass(parser_t *p, parser_pass_t pass)
{
    p->pass = pass;
    p->pos = 0;
    p->cur = ptoken_at(p, 0);
    p->reg_func = VECTOR_NPOS;
    return parse_program_body(p);
}

/**
 * @brief
 * Reads all tokens and runs both passes of the analysis, returns a code from error.h.
 */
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

    // On error, unclosed scopes may remain on the stack
    vector_free_with(&p.scopes, scope_free);
    tokens_free(&p);
    semantic_free(&p.sem);
    return res;
}