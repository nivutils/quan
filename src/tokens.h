#pragma once
#include <stddef.h>

#include "dynamic_array.h"

typedef enum TT {
    TT_INT,
    TT_FLOAT,
    TT_STRING,
    TT_CHAR,
    TT_IDENT,
    TT_OP,
    TT_HASHTAG,
    TT_QUESTION,
    TT_LPAREN,
    TT_RPAREN,
    TT_LBRACKET,
    TT_RBRACKET,
    TT_LCURLY,
    TT_RCURLY
} TT;

typedef struct Token {
    TT type;
    union {
        struct {
            int int_value;
        };
        struct {
            int float_value;
        };
        struct {
            char* string_value;
        };
        struct {
            char char_value;
        };
        struct {
            char* ident_value;
        };
        struct {
            char* op_value;
        };
    };
    int line;
    int column;
} Token;

typedef struct TokenError {
    const char* error;
    int is_fatal;
} TokenError;

DA_DECLARE(Token, TokenArray);
DA_DECLARE(TokenError, TokenErrorArray);

typedef struct TokenizeResult {
    TokenArray tokens;
    TokenErrorArray errors;
} TokenizeResult;

void print_token(Token t);
TokenizeResult tokenize(char* string);
TokenizeResult tokenize_file(char* file_path);