/**
 * Project : IFJ26 language compiler
 *
 * @brief Lexical analysis interface
 * @author Sava Rakic (xrakic00)
 */

#ifndef SCANNER_H
#define SCANNER_H

/* Taken from previous version (IFJ25), modified: tokens of IFJ26 */
typedef enum
{
    TOKEN_DEF,
    TOKEN_DO,
    TOKEN_DOUBLE_TYPE,
    TOKEN_ELSE,
    TOKEN_IF,
    TOKEN_IMPORT,
    TOKEN_INT_TYPE,
    TOKEN_BOOLEAN,
    TOKEN_TRUE,
    TOKEN_FALSE,
    TOKEN_NEG,
    TOKEN_AND,
    TOKEN_OR,
    TOKEN_RETURN,
    TOKEN_STRING_TYPE,
    TOKEN_THEN,
    TOKEN_UNIT_TYPE,
    TOKEN_VAL,
    TOKEN_VAR,
    TOKEN_WHILE,
    TOKEN_AT_MAIN,
    TOKEN_IDENTIFIER,
    TOKEN_INT_LITERAL,
    TOKEN_FLOAT_LITERAL,
    TOKEN_STRING_LITERAL,
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_MULTIPLY,
    TOKEN_DIVIDE,
    TOKEN_ASSIGN,
    TOKEN_EQ,
    TOKEN_NEQ,
    TOKEN_LT,
    TOKEN_GT,
    TOKEN_LTE,
    TOKEN_GTE,
    TOKEN_COLON,
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_COMMA,
    TOKEN_DOT,
    TOKEN_SEMICOLON,
    TOKEN_EOL,
    TOKEN_EOF,
    TOKEN_INDENT,
    TOKEN_DEDENT,
} token_type;

typedef union
{
    long long int_val;
    double float_val;
    char *str_val;
} token_value;

/* Taken from previous version (IFJ25), modified: value is a union, added indent */
typedef struct
{
    token_type type;
    token_value value;
    int indent;
} token;

/**
 * @brief
 * Initializes the scanner by reading the indentation of the first line.
 * Taken from previous version (IFJ25), modified: no parameter, no return value
 */
void init_scanner(void);

/**
 * @brief
 * Reads the next token from stdin, returns a code from error.h.
 * Taken from previous version (IFJ25), modified: EOL after non-empty lines, indentation, tab check
 */
int get_next_token(token *tok);

/**
 * @brief
 * Frees the string value of the token, if it has one.
 * Taken from previous version (IFJ25), modified: value is a union
 */
void token_free(token *tok);

/**
 * @brief
 * Prints the token with its indentation and value to stderr (debugging).
 */
void print_token(const token *tok);

#endif
