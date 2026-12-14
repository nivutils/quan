#include "tokens.h"
#include <string.h>
#include <ctype.h>
#define WFREAD_IMPLEMENTATION
#include "wfread.h"

DA_IMPLEMENT(Token, TokenArray);
DA_IMPLEMENT(TokenError, TokenErrorArray);

void ramdie() {
    printf("Your computer is dying, this error should be the least of your worries.\nReboot it and hope for the best.\n");
    exit(1);
}

int is_char_eitherof(char* haystack, char needle) {
    char c;
    while (c = *haystack++) {
        if (needle == c)
            return 1;
    }

    return 0;
}

void print_token(Token t) {
    if (t.type == TT_IDENT) {
        printf("(id, %s, %i:%i)\n", t.ident_value, t.line, t.column);
    } 
    if (t.type == TT_CHAR) {
        printf("(char, '%c', %i:%i)\n", t.char_value, t.line, t.column);
    }
    if (t.type == TT_HASHTAG) {
        printf("(#, %i:%i)\n", t.line, t.column);
    }
    if (t.type == TT_LPAREN) {
        printf("((, %i:%i)\n", t.line, t.column);
    }
    if (t.type == TT_RPAREN) {
        printf("(), %i:%i)\n", t.line, t.column);
    }
    if (t.type == TT_LBRACKET) {
        printf("([, %i:%i)\n", t.line, t.column);
    }
    if (t.type == TT_RBRACKET) {
        printf("(], %i:%i)\n", t.line, t.column);
    }
    if (t.type == TT_LCURLY) {
        printf("({, %i:%i)\n", t.line, t.column);
    }
    if (t.type == TT_RCURLY) {
        printf("(}, %i:%i)\n", t.line, t.column);
    }
    if (t.type == TT_QUESTION) {
        printf("(?, %i:%i)\n", t.line, t.column);
    }
    if (t.type == TT_STRING) {
        printf("(str, \"%s\", %d:%d)\n", t.string_value, t.line, t.column);
    }
}

int advance(char* string, size_t* i, size_t len, int* line, int* column) {
    if (*i + 1 >= len)
        return 0;

    *column = *column + 1;
    if (string[*i] == '\n') {
        *line = *line + 1;
        *column = 1;
    }

    *i = *i + 1;
    return 1;
}

TokenizeResult tokenize(char* string) {
    TokenizeResult result;
    TokenArray_init(&result.tokens);
    TokenErrorArray_init(&result.errors);

    if (!string)
        return result;

    size_t i = 0;
    size_t length = strlen(string);

    int line = 1;
    int column = 1;
    
    do {
        printf("%c\n", string[i]);
        if (is_char_eitherof("#{([])}?", string[i])) {
            Token t;
            t.line = line;
            t.column = column;

            if (string[i] == '#') 
                t.type = TT_HASHTAG;
            if (string[i] == '(') 
                t.type = TT_LPAREN;
            if (string[i] == ')') 
                t.type = TT_RPAREN;
            if (string[i] == '{') 
                t.type = TT_LCURLY;
            if (string[i] == '}') 
                t.type = TT_RCURLY;
            if (string[i] == '[') 
                t.type = TT_LBRACKET;
            if (string[i] == ']') 
                t.type = TT_RBRACKET;
            if (string[i] == '?') 
                t.type = TT_QUESTION;

            if (!TokenArray_append(&result.tokens, t)) 
                ramdie();
        }
        else if (string[i] = '"') {
            Token t;
            t.type = TT_STRING;
            t.line = line;
            t.column = column;
            t.string_value = 0;

            size_t len = 0;
            char* start = string + i;

            int esc = 0;
            while (advance(string, &i, length, &line, &column)) {
                
            }

            if (!TokenArray_append(&result.tokens, t)) 
                ramdie();
        }
        else if (isalpha(string[i]) || string[i] == '_') {
            Token t;
            t.type = TT_IDENT;
            t.ident_value = 0;
            t.line = line;
            t.column = column;

            size_t len = 1;
            char* start = string + i;

            while (advance(string, &i, length, &line, &column) &&
                  (isalpha(string[i]) || string[i] == '_')) {
                len++;
            }

            t.ident_value = (char*)malloc(len + 1);
            memcpy(t.ident_value, start, len);
            t.ident_value[len] = '\0';

            if (!TokenArray_append(&result.tokens, t)) 
                ramdie();
        }
    } while (advance(string, &i, length, &line, &column));

    return result;
}

TokenizeResult tokenize_file(char* file_path) {
    TokenizeResult result;
    TokenArray_init(&result.tokens);
    TokenErrorArray_init(&result.errors);

    char* string;
    if (!(string = wfread(file_path))) {
        return result;
    }

    return tokenize(string);
}