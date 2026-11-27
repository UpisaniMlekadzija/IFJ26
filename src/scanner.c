/**
 * Project : IFJ26 language compiler
 *
 * @brief Implementation of lexical analysis
 * @author Sava Rakic (xrakic00), Matej Stefan (xstefam00)
 */

#include "scanner.h"
#include "dynamic_string.h"
#include "error.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int indent = 0;
static bool tab_in_indent = false;
static bool first_on_line = true;
static bool line_empty = true;
static bool dot_after_number = false;
static bool line_must_end = false;

/**
 * @brief
 * Taken from previous version (IFJ25), modified: keywords of IFJ26
 */
static const struct {
    const char *word;
    token_type tok_type;
} keywords[] = {
    {"def", TOKEN_DEF},
    {"do", TOKEN_DO},
    {"Double", TOKEN_DOUBLE_TYPE},
    {"else", TOKEN_ELSE},
    {"if", TOKEN_IF},
    {"import", TOKEN_IMPORT},
    {"Int", TOKEN_INT_TYPE},
    {"return", TOKEN_RETURN},
    {"String", TOKEN_STRING_TYPE},
    {"then", TOKEN_THEN},
    {"Unit", TOKEN_UNIT_TYPE},
    {"val", TOKEN_VAL},
    {"var", TOKEN_VAR},
    {"while", TOKEN_WHILE},
    {"Boolean", TOKEN_BOOLEAN},
    {"true", TOKEN_TRUE},
    {"false", TOKEN_FALSE},
    {NULL, TOKEN_IDENTIFIER}
};

/**
 * @brief
 * Reads the indentation at the start of a line and remembers whether it contains a tab.
 */
static void read_line_indent(void) {
    int c = getchar();
    indent = 0;
    tab_in_indent = false;
    first_on_line = true;
    while (c == ' ' || c == '\t') {
        if (c == ' ')
            indent++;
        else
            tab_in_indent = true;
        c = getchar();
    }
    ungetc(c, stdin);
}

/**
 * @brief
 * Initializes the scanner by reading the indentation of the first line.
 * Taken from previous version (IFJ25), modified: no parameter
 */
void init_scanner(void) {
    read_line_indent();
}

/**
 * @brief
 * Returns the keyword token type of the string, otherwise TOKEN_IDENTIFIER.
 * Taken from previous version (IFJ25) without changes
 */
static token_type is_keyword(const char *str) {
    for (int i = 0; keywords[i].word != NULL; i++) {
        if (strcmp(str, keywords[i].word) == 0) {
            return keywords[i].tok_type;
        }
    }
    return TOKEN_IDENTIFIER;
}

/**
 * @brief
 * Skips a nested block comment and reports whether it contained a newline.
 * Taken from previous version (IFJ25), modified: fixed nesting of comments, reports newline
 */
static int skip_block_comment(bool *has_newline) {
    int nesting_level = 1;
    int c = getchar();
    *has_newline = false;
    while (nesting_level > 0) {
        if (c == EOF)
            return LEX_ERROR;
        if (c == '\n')
            *has_newline = true;
        if (c == '/') {
            c = getchar();
            if (c == '*') {
                nesting_level++;
                c = getchar();
            }
        } else if (c == '*') {
            c = getchar();
            if (c == '/') {
                nesting_level--;
                if (nesting_level > 0)
                    c = getchar();
            }
        } else {
            c = getchar();
        }
    }
    return OK;
}

/**
 * @brief
 * Reads a multiline string literal terminated by three quotes.
 * Taken from previous version (IFJ25), modified:fixed skipping of characters, closing quotes etc.
 */
static int read_multiline_string(token *tok){
    dynamic_string ds;
    if (!ds_init(&ds))
        return INT_ERROR;
    int c= getchar();
    while(true) {
        int cnt =0;
        while(c =='"'){
            cnt++;
            c = getchar();
        }
        if(cnt >= 3){
            for (int i = 0; i < cnt-3; i++){
                if (!ds_append_char(&ds,'"')) {
                    ds_free(&ds);
                    return INT_ERROR;
                }
            }
            ungetc(c, stdin);
            tok->type = TOKEN_STRING_LITERAL;
            tok->value.str_val =ds.str;
            return OK;
        }
        for(int i= 0;i< cnt;i++){
            if(!ds_append_char(&ds, '"')){
                ds_free(&ds);
                return INT_ERROR;
            }
        }
        if(c== EOF) {
            ds_free(&ds);
            return LEX_ERROR;
        }
        if(!ds_append_char(&ds,c)){
            ds_free(&ds);
            return INT_ERROR;
        }
        c = getchar();
    }
}

/**
 * @brief
 * Reads a string literal with escape sequences, or passes a multiline string on.
 * Taken from previous version (IFJ25), modified: escape sequences of IFJ26, no length limit
 */
static int read_string(token *tok) {
    int c = getchar();
    if (c == '"') {
        c = getchar();
        if (c == '"')
            return read_multiline_string(tok);
        ungetc(c, stdin);
        c = '"';
    }

    dynamic_string ds;
    if (!ds_init(&ds))
        return INT_ERROR;

    while (c != '"') {
        if (c == EOF || c == '\n') {
            ds_free(&ds);
            return LEX_ERROR;
        }
        if (c == '\\') {
            c = getchar();
            switch (c) {
            case 'n':
                c = '\n';
                break;
            case 'r':
                c = '\r';
                break;
            case 't':
                c = '\t';
                break;
            case '"':
            case '\\':
                break;
            default:
                ds_free(&ds);
                return LEX_ERROR;
            }
        }
        if (!ds_append_char(&ds, c)) {
            ds_free(&ds);
            return INT_ERROR;
        }
        c = getchar();
    }

    tok->type = TOKEN_STRING_LITERAL;
    tok->value.str_val = ds.str;
    return OK;
}

/**
 * @brief
 * Reads an identifier or a keyword.
 * Taken from previous version (IFJ25), modified: no joining of "Ifj . name", no global identifiers, no length limit
 */
static int read_identifier(token *tok, int c) {
    dynamic_string ds;
    if (!ds_init(&ds))
        return INT_ERROR;

    while (isalnum(c) || c == '_') {
        if (!ds_append_char(&ds, c)) {
            ds_free(&ds);
            return INT_ERROR;
        }
        c = getchar();
    }
    ungetc(c, stdin);

    if (strcmp(ds.str, "_") == 0) {
        ds_free(&ds);
        return LEX_ERROR;
    }

    tok->type = is_keyword(ds.str);
    if (tok->type == TOKEN_IDENTIFIER)
        tok->value.str_val = ds.str;
    else
        ds_free(&ds);
    return OK;
}

/**
 * @brief
 * Reads a sequence of digits that may be separated by underscores.
 */
static int read_digits(dynamic_string *ds, int *c) {
    if (!isdigit(*c))
        return LEX_ERROR;
    while (isdigit(*c)) {
        if (!ds_append_char(ds, *c))
            return INT_ERROR;
        *c = getchar();
        while (*c == '_') {
            *c = getchar();
            if (*c != '_' && !isdigit(*c))
                return LEX_ERROR;
        }
    }
    return OK;
}

/**
 * @brief
 * Reads an integer or floating point literal.
 * Taken from previous version (IFJ25), modified: no hexadecimal literals, no length limit
 */
static int read_number(token *tok, int c) {
    dynamic_string ds;
    if (!ds_init(&ds))
        return INT_ERROR;
    bool is_float = false;
    int res = OK;

    if (c != '.')
        res = read_digits(&ds, &c);
    if (res == OK && c == '.') {
        int next = getchar();
        ungetc(next, stdin);
        if (isdigit(next)) {
            is_float = true;
            if (!ds_append_char(&ds, c))
                res = INT_ERROR;
            c = getchar();
            if (res == OK)
                res = read_digits(&ds, &c);
        } else {
            dot_after_number = true;
        }
    }
    if (res == OK && (c == 'e' || c == 'E')) {
        is_float = true;
        if (!ds_append_char(&ds, c))
            res = INT_ERROR;
        c = getchar();
        if (res == OK && (c == '+' || c == '-')) {
            if (!ds_append_char(&ds, c))
                res = INT_ERROR;
            c = getchar();
        }
        if (res == OK)
            res = read_digits(&ds, &c);
    }
    if (res == OK && is_float && (c == 'd' || c == 'D'))
        c = getchar();
    if (res == OK && (isalnum(c) || c == '_'))
        res = LEX_ERROR;
    if (res == OK && !is_float && ds.str[0] == '0' && ds.length > 1)
        res = LEX_ERROR;
    if (res != OK) {
        ds_free(&ds);
        return res;
    }
    if (!dot_after_number)
        ungetc(c, stdin);

    if (is_float) {
        tok->type = TOKEN_FLOAT_LITERAL;
        tok->value.float_val = strtod(ds.str, NULL);
    } else {
        tok->type = TOKEN_INT_LITERAL;
        tok->value.int_val = strtoll(ds.str, NULL, 10);
    }
    ds_free(&ds);
    return OK;
}

/**
 * @brief
 * Reads the @main annotation after the '@' character.
 */
static int read_annotation(token *tok) {
    const char *main_word = "main";
    for (int i = 0; main_word[i] != '\0'; i++) {
        if (getchar() != main_word[i])
            return LEX_ERROR;
    }
    int c = getchar();
    if (isalnum(c) || c == '_')
        return LEX_ERROR;
    ungetc(c, stdin);
    tok->type = TOKEN_AT_MAIN;
    return OK;
}

/**
 * @brief
 * Reads an operator or a punctuation character.
 * Taken from previous version (IFJ25), modified: operators of IFJ26
 */
static int read_operator(token *tok, int c) {
    int next;
    switch (c) {
    case '+':
        tok->type = TOKEN_PLUS;
        break;
    case '-':
        tok->type = TOKEN_MINUS;
        break;
    case '*':
        tok->type = TOKEN_MULTIPLY;
        break;
    case '/':
        tok->type = TOKEN_DIVIDE;
        break;
    case ':':
        tok->type = TOKEN_COLON;
        break;
    case '(':
        tok->type = TOKEN_LPAREN;
        break;
    case ')':
        tok->type = TOKEN_RPAREN;
        break;
    case ',':
        tok->type = TOKEN_COMMA;
        break;
    case '.':
        tok->type = TOKEN_DOT;
        break;
    case ';':
        tok->type = TOKEN_SEMICOLON;
        break;
    case '&':
        next = getchar();
        if (next != '&')
            return LEX_ERROR;
        else {
            tok->type = TOKEN_AND;
        }
        break;
    case '|':
        next = getchar();
        if (next != '|')
            return LEX_ERROR;
        else {
            tok->type = TOKEN_OR;
        }
        break;
    case '=':
        next = getchar();
        if (next == '=') {
            tok->type = TOKEN_EQ;
        } else {
            tok->type = TOKEN_ASSIGN;
            ungetc(next, stdin);
        }
        break;
    case '!':
        next = getchar();
        if (next == '=') {
            tok->type = TOKEN_NEQ;
        } else {
            tok->type = TOKEN_NEG;
            ungetc(next, stdin);
        }
        break;
    case '<':
        next = getchar();
        if (next == '=') {
            tok->type = TOKEN_LTE;
        } else {
            tok->type = TOKEN_LT;
            ungetc(next, stdin);
        }
        break;
    case '>':
        next = getchar();
        if (next == '=') {
            tok->type = TOKEN_GTE;
        } else {
            tok->type = TOKEN_GT;
            ungetc(next, stdin);
        }
        break;
    default:
        return LEX_ERROR;
    }
    return OK;
}

/**
 * @brief
 * Reads the next token from stdin, returns a code from error.h.
 * Taken from previous version (IFJ25), modified: EOL after non-empty lines, indentation, tab check
 */
int get_next_token(token *tok) {
    tok->value.str_val = NULL;
    tok->indent = -1;

    if (dot_after_number) {
        dot_after_number = false;
        tok->type = TOKEN_DOT;
        return OK;
    }

    int c = getchar();
    while (true) {
        if (c == ' ' || c == '\t') {
            c = getchar();
            continue;
        }

        if (c == '/') {
            int next = getchar();
            if (next == '/') {
                while (c != '\n' && c != EOF)
                    c = getchar();
                continue;
            }
            if (next == '*') {
                bool has_newline;
                if (skip_block_comment(&has_newline) != OK)
                    return LEX_ERROR;
                if (has_newline) {
                    line_must_end = true;
                    if (!line_empty) {
                        line_empty = true;
                        tok->type = TOKEN_EOL;
                        return OK;
                    }
                }
                c = getchar();
                continue;
            }
            ungetc(next, stdin);
        }

        if (c == '\n') {
            line_must_end = false;
            read_line_indent();
            if (!line_empty) {
                line_empty = true;
                tok->type = TOKEN_EOL;
                return OK;
            }
            c = getchar();
            continue;
        }

        if (c == EOF) {
            line_must_end = false;
            if (!line_empty) {
                line_empty = true;
                tok->type = TOKEN_EOL;
            } else {
                tok->type = TOKEN_EOF;
            }
            return OK;
        }

        break;
    }

    if (line_must_end)
        return LEX_ERROR;
    if (first_on_line) {
        if (tab_in_indent)
            return LEX_ERROR;
        tok->indent = indent;
        first_on_line = false;
    }
    line_empty = false;

    if (c == '"')
        return read_string(tok);
    if (isalpha(c) || c == '_')
        return read_identifier(tok, c);
    if (isdigit(c))
        return read_number(tok, c);
    if (c == '.') {
        int next = getchar();
        ungetc(next, stdin);
        if (isdigit(next))
            return read_number(tok, c);
    }
    if (c == '@')
        return read_annotation(tok);
    return read_operator(tok, c);
}

/**
 * @brief
 * Frees the string value of the token, if it has one.
 * Taken from previous version (IFJ25), modified: value is a union
 */
void token_free(token *tok) {
    if (tok->type == TOKEN_IDENTIFIER || tok->type == TOKEN_STRING_LITERAL) {
        free(tok->value.str_val);
        tok->value.str_val = NULL;
    }
}

static const char *token_names[] = {
    "TOKEN_DEF",
    "TOKEN_DO",
    "TOKEN_DOUBLE_TYPE",
    "TOKEN_ELSE",
    "TOKEN_IF",
    "TOKEN_IMPORT",
    "TOKEN_INT_TYPE",
    "TOKEN_BOOLEAN",
    "TOKEN_TRUE",
    "TOKEN_FALSE",
    "TOKEN_NEG",
    "TOKEN_AND",
    "TOKEN_OR",
    "TOKEN_RETURN",
    "TOKEN_STRING_TYPE",
    "TOKEN_THEN",
    "TOKEN_UNIT_TYPE",
    "TOKEN_VAL",
    "TOKEN_VAR",
    "TOKEN_WHILE",
    "TOKEN_AT_MAIN",
    "TOKEN_IDENTIFIER",
    "TOKEN_INT_LITERAL",
    "TOKEN_FLOAT_LITERAL",
    "TOKEN_STRING_LITERAL",
    "TOKEN_PLUS",
    "TOKEN_MINUS",
    "TOKEN_MULTIPLY",
    "TOKEN_DIVIDE",
    "TOKEN_ASSIGN",
    "TOKEN_EQ",
    "TOKEN_NEQ",
    "TOKEN_LT",
    "TOKEN_GT",
    "TOKEN_LTE",
    "TOKEN_GTE",
    "TOKEN_COLON",
    "TOKEN_LPAREN",
    "TOKEN_RPAREN",
    "TOKEN_COMMA",
    "TOKEN_DOT",
    "TOKEN_SEMICOLON",
    "TOKEN_EOL",
    "TOKEN_EOF",
    "TOKEN_INDENT",
    "TOKEN_DEDENT"
};

/**
 * @brief
 * Prints the token with its indentation and value to stderr (debugging).
 */
void print_token(const token *tok) {
    if (tok->indent >= 0)
        fprintf(stderr, "[%d] ", tok->indent);
    fprintf(stderr, "%s", token_names[tok->type]);
    if (tok->type == TOKEN_IDENTIFIER)
        fprintf(stderr, "(%s)", tok->value.str_val);
    else if (tok->type == TOKEN_INT_LITERAL)
        fprintf(stderr, "(%lld)", tok->value.int_val);
    else if (tok->type == TOKEN_FLOAT_LITERAL)
        fprintf(stderr, "(%g)", tok->value.float_val);
    else if (tok->type == TOKEN_STRING_LITERAL)
        fprintf(stderr, "(\"%s\")", tok->value.str_val);
    if (tok->type == TOKEN_EOL || tok->type == TOKEN_EOF)
        fprintf(stderr, "\n");
    else
        fprintf(stderr, " ");
}
