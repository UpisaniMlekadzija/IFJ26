/*
 * Testovaci nastroj: spusti syntaktickou analyzu a na stderr vypise kazdy
 * token, ktery parser PREVZAL (stal se jeho aktualnim tokenem p->cur).
 * Konec radku uvnitr zavorek, ktery parser preskoci, je oznacen '~'.
 *
 * Kod parseru se NEMENI. Tento soubor si src/parser.c vlozi pres #include
 * a jen v nem nahradi dve volani lexeru vlastnimi obaly:
 *   get_next_token -> trace_get_next_token   (token primo do p->cur = prevzat)
 *   token_free     -> trace_token_free       (p->cur se meni, pripadne na
 *                                             drive nahlednuty p->next)
 * Scanner a PSA se prekladaji normalne ze src/.
 *
 * Predpoklady o parseru (kdyby se zmenily, je potreba upravit jen tento soubor):
 *   - parser_t ma polozky cur, next, has_next, paren_depth
 *   - parser_advance zacina volanim token_free(&p->cur)
 *   - konec radku se preskakuje, kdyz cur je EOL a paren_depth > 0
 */
#define _GNU_SOURCE
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "../../src/scanner.h"

static int trace_get_next_token(token *tok);
static void trace_token_free(token *tok);

#define get_next_token trace_get_next_token
#define token_free trace_token_free
#include "../../src/parser.c"
#undef get_next_token
#undef token_free

static parser_t *P = NULL;   // parser (zjisti se z prvniho token_free(&p->cur))
static char *pending = NULL; // prevzaty nahlednuty token, ktery se teprve vypise

// Text tokenu presne ve formatu print_token (pripadne s '~' pred nim)
static char *format_token(const token *tok, bool skipped)
{
    char *buf = NULL;
    size_t len = 0;
    FILE *mem = open_memstream(&buf, &len);
    if (mem == NULL)
        exit(99);
    if (skipped)
        fputc('~', mem);
    FILE *saved = stderr;
    stderr = mem;
    print_token(tok);
    stderr = saved;
    fclose(mem);
    return buf;
}

static bool skipped_eol(const token *tok)
{
    return tok->type == TOKEN_EOL && P->paren_depth > 0;
}

static void flush_pending(void)
{
    if (pending != NULL)
    {
        fputs(pending, stderr);
        free(pending);
        pending = NULL;
    }
}

static void trace_token_free(token *tok)
{
    if (P == NULL)
        P = (parser_t *)((char *)tok - offsetof(parser_t, cur));

    if (tok == &P->next)
    {
        // uklid na konci: nahlednuty token, ktery uz parser neprevzal
        free(pending);
        pending = NULL;
    }
    else
    {
        flush_pending();
        // p->cur se nahradi drive nahlednutym tokenem; vypise se az pri
        // dalsi udalosti (pri uklidu na konci programu se zahodi)
        if (tok == &P->cur && P->has_next)
            pending = format_token(&P->next, skipped_eol(&P->next));
    }
    token_free(tok);
}

static int trace_get_next_token(token *tok)
{
    static bool eof_seen = false;
    flush_pending();
    // Po TOKEN_EOF uz parser nema lexer volat (cetl by za koncem vstupu)
    if (eof_seen)
        fputs("\n#! parser zavolal lexer znovu po TOKEN_EOF\n", stderr);
    int res = get_next_token(tok);
    if (res == OK && tok->type == TOKEN_EOF)
        eof_seen = true;
    if (res == OK && P != NULL && tok == &P->cur)
    {
        char *text = format_token(tok, skipped_eol(tok));
        fputs(text, stderr);
        free(text);
    }
    return res;
}

int main(void)
{
    int res = parse_program();
    flush_pending();
    return res;
}
