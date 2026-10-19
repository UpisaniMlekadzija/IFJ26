/* Testovaci nastroj: jen vypise tokeny z lexeru na stderr (puvodni main.c). */
#include "../../src/error.h"
#include "../../src/scanner.h"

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
