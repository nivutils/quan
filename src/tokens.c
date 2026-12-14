#define _GNU_SOURCE

#include "tokens.h"
#include <stdio.h>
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
    while ((c = *haystack++)) {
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
        printf("(str, \"%.*s\", %d:%d)\n", (int)t.string_og_len, t.string_og, t.line, t.column);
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

TokenizeResult tokenize(char* file_path, char* string) {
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
        else if (string[i] == '"') {
            Token t;
            t.type = TT_STRING;
            t.line = line;
            t.column = column;
            t.string_value = 0;

            size_t len = 0;
            char* start = string + i;

            t.string_og = start + 1;
            t.string_og_len = 0;

            int esc = 0;
            int valid = 0;

            while (advance(string, &i, length, &line, &column)) {
                t.string_og_len++;
                
                if (esc) {
                    // todo: add handling
                    if (is_char_eitherof("abfnrtv'\"\\?e", string[i]))
                        len++;
                    else if (string[i] == 'x') {
                        len++;
                        if (!advance(string, &i, length, &line, &column) || !is_char_eitherof("0123456789abcdefABCDEF", string[i])) {
                            TokenError e;
                            if (!asprintf(&e.error, 
                                "(Error in %s at %d:%d) invalid string escape sequence usage, expected '\\xHH' but got '\\x'.\n",
                                file_path, line, column))
                                ramdie();

                            TokenErrorArray_append(&result.errors, e);
                            esc = 0;
                            continue;
                        }
                        t.string_og_len++;
                        if (!advance(string, &i, length, &line, &column) || !is_char_eitherof("0123456789abcdefABCDEF", string[i])) {
                            TokenError e;
                            if (!asprintf(&e.error, 
                                "(Error in %s at %d:%d) invalid string escape sequence usage, expected '\\xHH' but got '\\xH'.\n",
                                file_path, line, column))
                                ramdie();

                            TokenErrorArray_append(&result.errors, e);
                            esc = 0;
                            continue;
                        }
                        t.string_og_len++;
                    }
                    else {
                        TokenError e;
                        if (!asprintf(&e.error, 
                            "(Error in %s at %d:%d) invalid string escape sequence '\\%c'.\n",
                            file_path, line, column, string[i]))
                            ramdie();

                        TokenErrorArray_append(&result.errors, e);
                    }
                    esc = 0;
                } else {
                    if (string[i] == '\\')
                        esc = 1;
                    else if (string[i] == '"') {
                        valid = 1;
                        t.string_og_len--;
                        break;
                    }
                    else
                        len++;
                }
            }

            if (!valid) {
                TokenError e;
                if (!asprintf(&e.error, 
                    "(Error in %s at %d:%d) string began at %d:%d was not closed.\n",
                    file_path, line, column, t.line, t.column))
                    ramdie();

                TokenErrorArray_append(&result.errors, e);
                return result;
            }

            if (!(t.string_value = (char*)malloc(len + 1)))
                ramdie();

            size_t k = 0;
            for (size_t j = 1; start + j < string + i; j++) {
                if (esc) {
                    if (start[j] == 'a')
                        t.string_value[k++] = '\a';
                    else if (start[j] == 'b')
                        t.string_value[k++] = '\b';
                    else if (start[j] == 'f')
                        t.string_value[k++] = '\f';
                    else if (start[j] == 'n')
                        t.string_value[k++] = '\n';
                    else if (start[j] == 'r')
                        t.string_value[k++] = '\r';
                    else if (start[j] == 't')
                        t.string_value[k++] = '\t';
                    else if (start[j] == '\'')
                        t.string_value[k++] = '\'';
                    else if (start[j] == '"')
                        t.string_value[k++] = '"';
                    else if (start[j] == '\\')
                        t.string_value[k++] = '\\';
                    else if (start[j] == '?')
                        t.string_value[k++] = '?';
                    else if (start[j] == 'e')
                        t.string_value[k++] = '\033';
                    else if (start[j] == 'x') {
                        j++;
                        char higher = toupper(start[j++]);
                        char lower  = toupper(start[j]);

                        higher = higher <= '9' ? higher - '0' : higher - 'A' + 10;
                        lower  = lower  <= '9' ? lower  - '0' : lower  - 'A' + 10;

                        char value = (higher << 4) + lower;

                        t.string_value[k++] = value;
                    } 
                    else
                        t.string_value[k++] = start[j];
                    esc = 0;
                } else {
                    if (start[j] == '\\')
                        esc = 1;
                    else
                        t.string_value[k++] = start[j];
                }
            }

            t.string_value[len] = 0;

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

            if ((string[i + 1] && (isalpha(string[i + 1]) || string[i + 1] == '_' || isdigit(string[i + 1]))) &&
                advance(string, &i, length, &line, &column))
                while (isalpha(string[i]) || string[i] == '_' || isdigit(string[i])) {
                    len++;
                    if (string[i + 1] && (isalpha(string[i + 1]) || string[i + 1] == '_' || isdigit(string[i + 1])))
                        advance(string, &i, length, &line, &column);
                    else 
                        break;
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

    return tokenize(file_path, string);
}