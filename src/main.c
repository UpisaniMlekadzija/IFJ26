/**
 * Project : IFJ26 language compiler
 *
 * @brief Compiler entry point
 * @author Sava Rakic (xrakic00)
 *
 * Based on ifj25_compiler.c from previous version (IFJ25).
 */

#include "error.h"
#include "scanner.h"

#ifdef PRINT_TOKENS

/**
 * @brief
 * Debug entry point that prints all tokens from stdin to stderr.
 */
int main(void) {
    init_scanner();
    token tok;
    int res;
    do {
        res = get_next_token(&tok);
        if (res == OK) {
            print_token(&tok);
            token_free(&tok);
        }
    } while (res == OK && tok.type != TOKEN_EOF);
    return res;
}

#else

#include "codegen.h"
#include "parser.h"
#include <stdio.h>

/**
 * @brief
 * Compiles the program from stdin and prints IFJcode26 to stdout, returns the error code.
 */
int main(void) {
    int res = cg_init();
    if (res == OK)
        res = parse_program();
    // Code is printed only after successful compilation
    if (res == OK)
        res = cg_output(stdout);
    cg_free();
    return res;
}

#endif
