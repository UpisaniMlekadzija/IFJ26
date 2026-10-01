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
