/**
 * Project : IFJ26 language compiler
 *
 * @brief Syntax analysis (recursive descent)
 * @author Michal Suchanek
 *
 * Gramatika (zakladni zadani):
 *
 *   program     -> prolog EOL { function }  EOF
 *   prolog      -> 'import' 'ifj26' '.' '*'
 *   function    -> [ '@main' [EOL] ] 'def' id '(' params ')' [ ':' type ] '='
 *                  ( EOL block | expr_or_call line_end )
 *   params      -> [ param { ',' param } [ ',' ] ]
 *   param       -> id ':' type
 *   type        -> 'Int' | 'Double' | 'String' | 'Unit'
 *   block       -> stmt_line { stmt_line }          (vsechny se stejnym odsazenim)
 *   stmt_line   -> stmt { ';' stmt } [ ';' ] line_end | if | while
 *   stmt        -> ('val' | 'var') id [ ':' type ] '=' expr_or_call
 *                | id '=' expr_or_call
 *                | 'return' [ expr_or_call ]
 *                | call
 *                | expr
 *   if          -> 'if' expr 'then' EOL block 'else' EOL block
 *   while       -> 'while' expr 'do' EOL block
 *   expr_or_call-> call | expr
 *   call        -> id '(' [ expr { ',' expr } [ ',' ] ] ')'
 *   line_end    -> EOL | EOF
 *
 * Vyrazy (expr) zpracovava precedencni analyza v psa.c.
 *
 * Koncova carka v seznamu je povolena jen tehdy, kdyz mezi ni a ')' je
 * konec radku (spec. 1.2).
 *
 * Prekladac je jednopruchodovy: semanticke kontroly se provadi hned pri
 * cteni, promenne se deklaruji do zasobniku rozsahu platnosti.
 */

#include "parser.h"
#include "psa.h"
#include "error.h"
#include <stdlib.h>
#include <string.h>

// Provede volani a pri chybe vrati jeji kod
#define TRY(call)                \
    do                           \
    {                            \
        int res_ = (call);       \
        if (res_ != OK)          \
            return res_;         \
    } while (0)

/* ---------------------------------------------------------------------------
 * Prace s tokeny
 * ------------------------------------------------------------------------- */

int parser_advance(parser_t *p)
{
    p->eol_skipped = false;
    while (true)
    {
        token_free(&p->cur);
        if (p->has_next)
        {
            p->cur = p->next;
            p->has_next = false;
        }
        else
        {
            int res = get_next_token(&p->cur);
            if (res != OK)
            {
                p->cur.type = TOKEN_EOF;
                p->cur.value.str_val = NULL;
                return res;
            }
        }

        // Konec radku uvnitr zavorek je bily znak (spec. 1.2)
        if (p->cur.type == TOKEN_EOL && p->paren_depth > 0)
        {
            p->eol_skipped = true;
            continue;
        }
        break;
    }

    if (p->cur.indent >= 0)
    {
        if (p->paren_depth == 0)
        {
            p->line_indent = p->cur.indent;
        }
        // Pokracovaci radek v zavorkach musi byt odsazen vic nez logicky
        // radek. Uzaviraci ')' na urovni hlavicky tolerujeme (styl Scaly).
        else if (p->cur.indent <= p->line_indent && p->cur.type != TOKEN_RPAREN)
        {
            return SYN_ERROR;
        }
    }
    return OK;
}

int parser_peek(parser_t *p, const token **out)
{
    if (!p->has_next)
    {
        TRY(get_next_token(&p->next));
        p->has_next = true;
    }
    *out = &p->next;
    return OK;
}

// Overi typ aktualniho tokenu a posune se za nej
static int expect(parser_t *p, token_type type)
{
    if (p->cur.type != type)
    {
        return SYN_ERROR;
    }
    return parser_advance(p);
}

// Overi, ze aktualni token je identifikator, prevezme jeho jmeno (uvolni
// volajici) a posune se za nej
static int take_identifier(parser_t *p, char **name)
{
    if (p->cur.type != TOKEN_IDENTIFIER)
    {
        return SYN_ERROR;
    }
    *name = p->cur.value.str_val;
    p->cur.value.str_val = NULL;
    return parser_advance(p);
}

static int open_paren(parser_t *p)
{
    if (p->cur.type != TOKEN_LPAREN)
    {
        return SYN_ERROR;
    }
    p->paren_depth++;
    return parser_advance(p);
}

static int close_paren(parser_t *p)
{
    if (p->cur.type != TOKEN_RPAREN)
    {
        return SYN_ERROR;
    }
    p->paren_depth--;
    return parser_advance(p);
}

// Konec prikazu: EOL nebo konec souboru
static int parse_line_end(parser_t *p)
{
    if (p->cur.type == TOKEN_EOF)
    {
        return OK;
    }
    return expect(p, TOKEN_EOL);
}

/* ---------------------------------------------------------------------------
 * Rozsahy platnosti a typy
 * ------------------------------------------------------------------------- */

static int scope_push(parser_t *p)
{
    struct symtbl *scope = init_symtable();
    if (scope == NULL)
    {
        return INT_ERROR;
    }
    if (!vector_push(&p->scopes, &scope))
    {
        kill_symtable(scope);
        return INT_ERROR;
    }
    return OK;
}

static void scope_free(void *item)
{
    kill_symtable(*(struct symtbl **)item);
}

static void scope_pop(parser_t *p)
{
    struct symtbl *scope;
    if (vector_pop(&p->scopes, &scope))
    {
        kill_symtable(scope);
    }
}

// Deklaruje promennou v aktualnim rozsahu; v nadrazenem ji smi prekryt
static int declare_var(parser_t *p, const char *name, data_type type, id_type kind)
{
    struct symtbl *scope = *VECTOR_TOP_AS(&p->scopes, struct symtbl *);
    if (search_symbol(scope, name) != NULL)
    {
        return SEM_ERROR_REDEF;
    }
    symbol sym = {(char *)name, type, kind};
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

// Lze hodnotu typu value ulozit do mista typu target? (jedina implicitni
// konverze je Int -> Double, Boolean bez BOOLTHEN ulozit nelze)
static bool type_assignable(data_type target, data_type value)
{
    if (value == BOOL)
    {
        return false;
    }
    // TODO: neznamy typ (volani pozdeji definovane funkce) - odlozena kontrola
    if (target == UNKNOWN || value == UNKNOWN)
    {
        return true;
    }
    return target == value || (target == DOUBLE && value == INT);
}

/* ---------------------------------------------------------------------------
 * Seznamy, typy, volani
 * ------------------------------------------------------------------------- */

// Zpracuje '(' [ item { ',' item } [ ',' ] ] ')' a vrati pocet polozek
static int parse_list(parser_t *p, int (*item)(parser_t *p), int *count)
{
    *count = 0;
    TRY(open_paren(p));
    while (p->cur.type != TOKEN_RPAREN)
    {
        TRY(item(p));
        (*count)++;
        if (p->cur.type != TOKEN_COMMA)
        {
            break;
        }
        TRY(parser_advance(p));
        // Koncova carka jen pred koncem radku a ')'
        if (p->cur.type == TOKEN_RPAREN && !p->eol_skipped)
        {
            return SYN_ERROR;
        }
    }
    return close_paren(p);
}

static int parse_type(parser_t *p, data_type *type)
{
    switch (p->cur.type)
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
    default:
        return SYN_ERROR;
    }
    return parser_advance(p);
}

// param -> id ':' type; parametr je nemodifikovatelna lokalni promenna
static int parse_param_rest(parser_t *p, char **name)
{
    data_type type;
    TRY(take_identifier(p, name));
    TRY(expect(p, TOKEN_COLON));
    TRY(parse_type(p, &type));
    return declare_var(p, *name, type, VAL);
}

static int parse_param(parser_t *p)
{
    char *name = NULL;
    int res = parse_param_rest(p, &name);
    free(name);
    return res;
}

// V zakladnim zadani smi byt argumentem jen term; omezeni zkontroluje
// semantika, aby slo snadno doplnit rozsireni FUNEXP.
static int parse_argument(parser_t *p)
{
    data_type type;
    // TODO: kontrola poctu a typu argumentu proti signature funkce
    return parse_expression(p, &type);
}

// call -> id '(' args ')'
static int parse_call(parser_t *p, data_type *type)
{
    int argc;
    // Funkce smi byt definovana az pozdeji, pak typ zatim nezname
    symbol *fn = search_symbol(p->functions, p->cur.value.str_val);
    *type = fn != NULL ? fn->Dtype : UNKNOWN;
    // TODO: navratove typy vestavenych funkci (readInt -> Int, ...)

    TRY(expect(p, TOKEN_IDENTIFIER));
    return parse_list(p, parse_argument, &argc);
}

// Je aktualni token zacatkem volani funkce (id nasledovany '(')?
static int is_call(parser_t *p, bool *result)
{
    *result = false;
    if (p->cur.type == TOKEN_IDENTIFIER)
    {
        const token *next;
        TRY(parser_peek(p, &next));
        *result = next->type == TOKEN_LPAREN;
    }
    return OK;
}

static int parse_expr_or_call(parser_t *p, data_type *type)
{
    bool call;
    TRY(is_call(p, &call));
    return call ? parse_call(p, type) : parse_expression(p, type);
}

// Podminka if / while musi byt relacni vyraz
static int parse_condition(parser_t *p)
{
    data_type type;
    TRY(parse_expression(p, &type));
    return type == BOOL ? OK : SEM_ERROR_TYPE;
}

/* ---------------------------------------------------------------------------
 * Prikazy a bloky
 * ------------------------------------------------------------------------- */

static int parse_block(parser_t *p, int header_indent);

// if -> 'if' expr 'then' EOL block 'else' EOL block
static int parse_if(parser_t *p)
{
    int header_indent = p->line_indent;
    TRY(expect(p, TOKEN_IF));
    TRY(parse_condition(p));
    TRY(expect(p, TOKEN_THEN));
    TRY(expect(p, TOKEN_EOL));
    TRY(parse_block(p, header_indent));

    // else musi byt na samostatnem radku zarovnanem s if
    if (p->cur.type != TOKEN_ELSE || p->cur.indent != header_indent)
    {
        return SYN_ERROR;
    }
    TRY(parser_advance(p));
    TRY(expect(p, TOKEN_EOL));
    return parse_block(p, header_indent);
}

// while -> 'while' expr 'do' EOL block
static int parse_while(parser_t *p)
{
    int header_indent = p->line_indent;
    TRY(expect(p, TOKEN_WHILE));
    TRY(parse_condition(p));
    TRY(expect(p, TOKEN_DO));
    TRY(expect(p, TOKEN_EOL));
    return parse_block(p, header_indent);
}

static int parse_var_def_rest(parser_t *p, char **name)
{
    id_type kind = p->cur.type == TOKEN_VAL ? VAL : VAR;
    TRY(parser_advance(p)); // val / var
    TRY(take_identifier(p, name));

    bool has_type = false;
    data_type type = UNKNOWN;
    if (p->cur.type == TOKEN_COLON)
    {
        TRY(parser_advance(p));
        TRY(parse_type(p, &type));
        has_type = true;
    }
    TRY(expect(p, TOKEN_ASSIGN));

    data_type init_type;
    TRY(parse_expr_or_call(p, &init_type));
    if (has_type ? !type_assignable(type, init_type) : init_type == BOOL)
    {
        return SEM_ERROR_TYPE;
    }
    // Promenna je viditelna az od mista definice (za inicializaci)
    return declare_var(p, *name, has_type ? type : init_type, kind);
}

// ('val' | 'var') id [ ':' type ] '=' expr_or_call
static int parse_var_def(parser_t *p)
{
    char *name = NULL;
    int res = parse_var_def_rest(p, &name);
    free(name);
    return res;
}

// id '=' expr_or_call
static int parse_assignment(parser_t *p)
{
    symbol *var = parser_find_var(p, p->cur.value.str_val);
    if (var == NULL)
    {
        return SEM_ERROR_UNDEF;
    }
    if (var->IDtype != VAR)
    {
        return SEM_ERROR_IMMUTABLE;
    }
    data_type target = var->Dtype; // var muze po dalsich deklaracich zmizet

    TRY(parser_advance(p)); // id
    TRY(parser_advance(p)); // =
    data_type type;
    TRY(parse_expr_or_call(p, &type));
    return type_assignable(target, type) ? OK : SEM_ERROR_TYPE;
}

// Zpracuje jeden prikaz. Slozene prikazy (if, while) konci vlastnim blokem,
// coz se signalizuje pres has_block.
static int parse_statement(parser_t *p, bool *has_block)
{
    data_type type;
    *has_block = false;
    switch (p->cur.type)
    {
    case TOKEN_VAL:
    case TOKEN_VAR:
        return parse_var_def(p);

    case TOKEN_IF:
        *has_block = true;
        return parse_if(p);

    case TOKEN_WHILE:
        *has_block = true;
        return parse_while(p);

    case TOKEN_RETURN:
        TRY(parser_advance(p));
        if (p->cur.type == TOKEN_EOL || p->cur.type == TOKEN_EOF ||
            p->cur.type == TOKEN_SEMICOLON)
        {
            return OK;
        }
        // TODO: kontrola proti navratovemu typu funkce
        return parse_expr_or_call(p, &type);

    case TOKEN_IDENTIFIER:
    {
        const token *next;
        TRY(parser_peek(p, &next));
        if (next->type == TOKEN_ASSIGN)
        {
            return parse_assignment(p);
        }
        if (next->type == TOKEN_LPAREN)
        {
            return parse_call(p, &type);
        }
        return parse_expression(p, &type);
    }

    default:
        return parse_expression(p, &type);
    }
}

// stmt_line -> stmt { ';' stmt } [ ';' ] line_end | if | while
static int parse_statement_line(parser_t *p)
{
    while (true)
    {
        bool has_block;
        TRY(parse_statement(p, &has_block));
        if (has_block)
        {
            return OK; // blok uz spotreboval konce radku
        }
        if (p->cur.type != TOKEN_SEMICOLON)
        {
            break;
        }
        TRY(parser_advance(p));
        if (p->cur.type == TOKEN_EOL || p->cur.type == TOKEN_EOF)
        {
            break;
        }
    }
    return parse_line_end(p);
}

// Blok zacina na radku za hlavickou a musi byt odsazen vic nez hlavicka.
// Konci prvnim radkem s mensim odsazenim nebo koncem souboru.
// Kazdy blok tvori vlastni rozsah platnosti.
static int parse_block(parser_t *p, int header_indent)
{
    if (p->cur.type == TOKEN_EOF || p->cur.indent <= header_indent)
    {
        return SYN_ERROR; // blok nesmi byt prazdny
    }
    int block_indent = p->cur.indent;
    TRY(scope_push(p));

    do
    {
        TRY(parse_statement_line(p));
    } while (p->cur.type != TOKEN_EOF && p->cur.indent == block_indent);

    // Radek odsazeny vic nez blok, ktery neotevira zadna hlavicka
    if (p->cur.type != TOKEN_EOF && p->cur.indent > block_indent)
    {
        return SYN_ERROR;
    }
    scope_pop(p);
    return OK;
}

/* ---------------------------------------------------------------------------
 * Funkce a program
 * ------------------------------------------------------------------------- */

// Zaregistruje funkci do globalni tabulky a provede kontroly vstupni funkce
static int declare_function(parser_t *p, const char *name, bool is_main,
                            int param_count, bool has_type, data_type ret_type)
{
    if (search_symbol(p->functions, name) != NULL)
    {
        return SEM_ERROR_REDEF;
    }
    // TODO: symbol zatim neuchovava parametry
    symbol sym = {(char *)name, has_type ? ret_type : UNKNOWN, FUNCTION};
    if (!insert_symbol(p->functions, &sym))
    {
        return INT_ERROR;
    }

    if (is_main)
    {
        if (++p->main_count > 1)
        {
            return SEM_ERROR_REDEF;
        }
        if (param_count > 0)
        {
            return SEM_ERROR_ARGS;
        }
        if (has_type && ret_type != UNIT)
        {
            return SEM_ERROR_TYPE;
        }
    }
    return OK;
}

// Zbytek definice funkce od jmena dal; name vlastni volajici
static int parse_function_rest(parser_t *p, char **name, bool is_main)
{
    int header_indent = p->line_indent;
    TRY(take_identifier(p, name));

    // Parametry lezi v rozsahu funkce, telo (blok) ma vlastni vnoreny
    TRY(scope_push(p));
    int param_count;
    TRY(parse_list(p, parse_param, &param_count));

    bool has_type = false;
    data_type ret_type = UNIT;
    if (p->cur.type == TOKEN_COLON)
    {
        TRY(parser_advance(p));
        TRY(parse_type(p, &ret_type));
        has_type = true;
    }
    TRY(declare_function(p, *name, is_main, param_count, has_type, ret_type));

    TRY(expect(p, TOKEN_ASSIGN));
    if (p->cur.type == TOKEN_EOL)
    {
        TRY(parser_advance(p));
        TRY(parse_block(p, header_indent));
    }
    else
    {
        // Jednoradkove telo
        data_type type;
        TRY(parse_expr_or_call(p, &type));
        TRY(parse_line_end(p));
    }
    scope_pop(p);
    return OK;
}

// function -> [ '@main' [EOL] ] 'def' id '(' params ')' [ ':' type ] '=' body
static int parse_function(parser_t *p, int top_indent)
{
    bool is_main = false;
    if (p->cur.type == TOKEN_AT_MAIN)
    {
        is_main = true;
        TRY(parser_advance(p));
        if (p->cur.type == TOKEN_EOL)
        {
            TRY(parser_advance(p));
            if (p->cur.indent != top_indent)
            {
                return SYN_ERROR;
            }
        }
    }
    TRY(expect(p, TOKEN_DEF));

    char *name = NULL;
    int res = parse_function_rest(p, &name, is_main);
    free(name);
    return res;
}

// prolog -> 'import' 'ifj26' '.' '*' line_end
static int parse_prolog(parser_t *p)
{
    TRY(expect(p, TOKEN_IMPORT));
    if (p->cur.type != TOKEN_IDENTIFIER || strcmp(p->cur.value.str_val, "ifj26") != 0)
    {
        return SYN_ERROR;
    }
    TRY(parser_advance(p));
    TRY(expect(p, TOKEN_DOT));
    TRY(expect(p, TOKEN_MULTIPLY));
    return parse_line_end(p);
}

static int parse_program_body(parser_t *p)
{
    TRY(parser_advance(p)); // prvni token
    int top_indent = p->cur.indent;
    TRY(parse_prolog(p));

    // Na nejvyssi urovni jsou pouze definice funkce zarovnane s prologem
    while (p->cur.type != TOKEN_EOF)
    {
        if (p->cur.indent != top_indent)
        {
            return SYN_ERROR;
        }
        TRY(parse_function(p, top_indent));
    }

    if (p->main_count == 0)
    {
        return SEM_ERROR_UNDEF; // chybi vstupni funkce
    }
    return OK;
}

int parse_program(void)
{
    parser_t p;
    memset(&p, 0, sizeof(p));
    p.cur.type = TOKEN_EOF;
    p.functions = init_symtable();
    if (p.functions == NULL || !vector_init(&p.scopes, sizeof(struct symtbl *)))
    {
        kill_symtable(p.functions);
        return INT_ERROR;
    }

    init_scanner();
    int res = parse_program_body(&p);

    token_free(&p.cur);
    if (p.has_next)
    {
        token_free(&p.next);
    }
    // Pri chybe mohou na zasobniku zustat neuzavrene rozsahy
    vector_free_with(&p.scopes, scope_free);
    kill_symtable(p.functions);
    return res;
}
