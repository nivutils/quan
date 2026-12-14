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
    if (t.type == TT_IDENT)
        printf("(id, %s, %i:%i)\n", t.ident_value, t.line, t.column);

    if (t.type == TT_CHAR)
        printf("(char, '%c', %i:%i)\n", t.char_value, t.line, t.column);

    if (t.type == TT_HASHTAG)
        printf("(#, %i:%i)\n", t.line, t.column);

    if (t.type == TT_LPAREN)
        printf("((, %i:%i)\n", t.line, t.column);

    if (t.type == TT_RPAREN)
        printf("(), %i:%i)\n", t.line, t.column);

    if (t.type == TT_LBRACKET)
        printf("([, %i:%i)\n", t.line, t.column);

    if (t.type == TT_RBRACKET)
        printf("(], %i:%i)\n", t.line, t.column);

    if (t.type == TT_LCURLY)
        printf("({, %i:%i)\n", t.line, t.column);

    if (t.type == TT_RCURLY)
        printf("(}, %i:%i)\n", t.line, t.column);

    if (t.type == TT_QUESTION)
        printf("(?, %i:%i)\n", t.line, t.column);

    if (t.type == TT_STRING)
        printf("(str, \"%.*s\", %d:%d)\n", (int)t.string_og_len, t.string_og, t.line, t.column);

    if (t.type == TT_INT)
        printf("(int, %d, %i:%i)\n", t.int_value, t.line, t.column);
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

unsigned char hex_to_byte(char c1, char c2) {
    char higher = toupper(c1);
    char lower  = toupper(c2);

    higher = higher <= '9' ? higher - '0' : higher - 'A' + 10;
    lower  = lower  <= '9' ? lower  - '0' : lower  - 'A' + 10;

    unsigned char value = (higher << 4) + lower;
    return value;
}

int validate_escaped_string(
    char* file_path, char* string, size_t* i, size_t length, int* line, int* column,
    TokenErrorArray* errors,
    size_t* out_svlen, size_t* out_len
) {
    int esc = 0;
    int valid = 0;

    while (advance(string, i, length, line, column)) {
        (*out_svlen)++;
                
        if (esc) {
            if (string[*i] == 'x') {
                (*out_len)++;
                if (!advance(string, i, length, line, column) || !isxdigit(string[*i])) {
                    TokenError e;
                    if (!asprintf(&e.error, 
                        "(Error in %s at %d:%d) invalid string escape sequence usage, expected '\\xHH' but got '\\x'.\n",
                        file_path, *line, *column))
                        ramdie();

                    TokenErrorArray_append(errors, e);
                    esc = 0;
                    continue;
                }

                (*out_svlen)++;
                if (!advance(string, i, length, line, column) || !is_char_eitherof("0123456789abcdefABCDEF", string[*i])) {
                    TokenError e;
                    if (!asprintf(&e.error, 
                        "(Error in %s at %d:%d) invalid string escape sequence usage, expected '\\xHH' but got '\\xH'.\n",
                        file_path, *line, *column))
                        ramdie();

                    TokenErrorArray_append(errors, e);
                    esc = 0;
                    continue;
                }

                (*out_svlen)++;
            }

            else if (is_char_eitherof("abfnrtv'\"\\?e", string[*i]))
                (*out_len)++;

            else {
                TokenError e;
                if (!asprintf(&e.error, 
                    "(Error in %s at %d:%d) invalid string escape sequence '\\%c'.\n",
                    file_path, *line, *column, string[*i]))
                    ramdie();

                TokenErrorArray_append(errors, e);
            }

            esc = 0;
        } else {
            if (string[*i] == '\\')
                esc = 1;
            else if (string[*i] == '"') {
                valid = 1;
                (*out_svlen)--;
                break;
            }
            else
                (*out_len)++;
        }
    }

    return valid;
}

char* allocate_escaped_string(char* string, char* start, size_t i, size_t len) {
    char* result;
    
    if (!(result = (char*)malloc(len + 1)))
        ramdie();

    int esc = 0;
    size_t k = 0;

    for (size_t j = 1; start + j < string + i; j++) {
        if (esc) {
            #define set(c1) result[k++] = c1
            #define match(c1, c2) (start[j] == c1) set(c2)

            if (start[j] == 'x') {
                j++;
                result[k++] = hex_to_byte(start[j++], start[j]);
            } 
            else if match('a', '\a');
            else if match('b', '\b');
            else if match('f', '\f');
            else if match('n', '\n');
            else if match('r', '\r');
            else if match('t', '\t');
            else if match('\'', '\'');
            else if match('"', '"');
            else if match('\\', '\\');
            else if match('?', '?');
            else if match('e', '\033');
            else set(start[j]);

            #undef match
            #undef set

            esc = 0;
        } else {
            if (start[j] == '\\')
                esc = 1;
            else
                result[k++] = start[j];
        }
    }

    result[len] = 0;
    return result;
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

            #define match(c, _t) if (string[i] == c) t.type = _t

            match('#', TT_HASHTAG);
            match('(', TT_LPAREN);
            match(')', TT_RPAREN);
            match('{', TT_LCURLY);
            match('}', TT_RCURLY);
            match('[', TT_LBRACKET);
            match(']', TT_RBRACKET);
            match('?', TT_QUESTION);

            #undef match

            if (!TokenArray_append(&result.tokens, t)) 
                ramdie();
        }
        else if (string[i] == '"') {
            size_t len = 0;
            char* start = string + i;

            Token t;
            t.type = TT_STRING;
            t.line = line;
            t.column = column;
            t.string_value = 0;
            t.string_og = start + 1;
            t.string_og_len = 0;


            if (!validate_escaped_string(file_path, string, &i, length, &line, &column, &result.errors, &t.string_og_len, &len)) {
                TokenError e;
                if (!asprintf(&e.error, 
                    "(Error in %s at %d:%d) string began at %d:%d was not closed.\n",
                    file_path, line, column, t.line, t.column))
                    ramdie();

                TokenErrorArray_append(&result.errors, e);
                return result;
            }

            t.string_value = allocate_escaped_string(string, start, i, len);

            if (!TokenArray_append(&result.tokens, t)) 
                ramdie();
        }
        else if (isalpha(string[i]) || string[i] == '_') {
            Token t;
            t.type = TT_IDENT;
            t.ident_value = 0;
            t.line = line;
            t.column = column;

            size_t len = 0;
            char* start = string + i;

            do {
                len++;
            } while (string[i + 1] && 
                    (isalpha(string[i + 1]) || string[i + 1] == '_' || isdigit(string[i + 1])) &&
                    (advance(string, &i, length, &line, &column)));

            t.ident_value = (char*)malloc(len + 1);
            memcpy(t.ident_value, start, len);
            t.ident_value[len] = '\0';

            if (!TokenArray_append(&result.tokens, t)) 
                ramdie();
        }
        else if (isdigit(string[i]) || string[i] == '.') {
            char next = string[i + 1];

            if (string[i] == '0') {
                if (next && next == '.') {
                    // 0.DDDD...
                }
                else if (next && next == 'x') {
                    // 0xHHHH...

                    Token t;
                    t.type = TT_INT;
                    t.line = line;
                    t.column = column;
                    t.int_value = 0;

                    advance(string, &i, length, &line, &column);
                    advance(string, &i, length, &line, &column);
                    if (!isxdigit(string[i])) {
                        TokenError e;
                        if (!asprintf(&e.error, 
                            "(Error in %s at %d:%d) hex int expected to match pattern '0x[0-9A-Fa-f]+' but got '0x'.\n",
                            file_path, t.line, t.column)) 
                            ramdie();

                        if (!TokenErrorArray_append(&result.errors, e))
                            ramdie();
                    }

                    char* start = string + i;

                    int len = 0;

                    do {
                        len++;
                    } while (string[i + 1] && 
                            (isxdigit(string[i + 1])) &&
                            (advance(string, &i, length, &line, &column)));

                    if (!len) {
                        TokenError e;
                        if (!asprintf(&e.error, 
                            "(Error in %s at %d:%d) hex int expected to match pattern '0x[0-9A-Fa-f]+' but got '0x'.\n",
                            file_path, t.line, t.column)) 
                            ramdie();

                        if (!TokenErrorArray_append(&result.errors, e))
                            ramdie();
                    }

                    if (len > sizeof(t.int_value) * 2) {
                        TokenError e;
                        if (!asprintf(&e.error, 
                            "(Error in %s at %d:%d) inner compiler error: int to small to hold token value '0x%.*s'.\n",
                            file_path, t.line, t.column, len, start)) 
                            ramdie();

                        if (!TokenErrorArray_append(&result.errors, e))
                            ramdie();
                    }

                    for (int j = 0; j < len; j++) {
                        unsigned char byte;

                        if (j + 1 < len) {
                            if (j == 0 && (len % 2 != 0)) {
                                byte = hex_to_byte('0', start[j]);
                            } else {
                                byte = hex_to_byte(start[j], start[j + 1]);
                                j++;                                
                            }
                        } else {
                            byte = hex_to_byte('0', start[j]);
                        }
                        
                        t.int_value = (t.int_value << 8) + byte;
                    }

                    if (!TokenArray_append(&result.tokens, t)) 
                        ramdie();
                }
                else if (next && next == 'b') {
                    // 0bBBBB...
                } 
                else if (next >= '0' && next <= '7') {
                    // 0OOOO...

                    Token t;
                    t.type = TT_INT;
                    t.line = line;
                    t.column = column;
                    t.int_value = 0;

                    advance(string, &i, length, &line, &column);
                    if (!(next >= '0' && next <= '7')) {
                        TokenError e;
                        if (!asprintf(&e.error, 
                            "(Error in %s at %d:%d) octal int expected to match pattern '0[0-7]+' but got '0'.\n",
                            file_path, t.line, t.column)) 
                            ramdie();

                        if (!TokenErrorArray_append(&result.errors, e))
                            ramdie();
                    }

                    char* start = string + i;

                    int len = 0;

                    do {
                        len++;
                    } while (string[i + 1] && 
                            (string[i + 1] >= '0' && string[i + 1] <= '7') &&
                            (advance(string, &i, length, &line, &column)));

                    if (!len) {
                        TokenError e;
                        if (!asprintf(&e.error, 
                            "(Error in %s at %d:%d) octal int expected to match pattern '0[0-7]+' but got '0'.\n",
                            file_path, t.line, t.column)) 
                            ramdie();

                        if (!TokenErrorArray_append(&result.errors, e))
                            ramdie();
                    }

                    if (len > sizeof(t.int_value) * 4) {
                        TokenError e;
                        if (!asprintf(&e.error, 
                            "(Error in %s at %d:%d) inner compiler error: int to small to hold token value '0%.*s'.\n",
                            file_path, t.line, t.column, len, start)) 
                            ramdie();

                        if (!TokenErrorArray_append(&result.errors, e))
                            ramdie();
                    }

                    for (int j = 0; j < len; j++) {
                        t.int_value = (t.int_value << 3) + (start[j] - '0');
                    }

                    if (!TokenArray_append(&result.tokens, t)) 
                        ramdie();
                }
                else {
                    // 0
                    Token t;
                    t.type = TT_INT;
                    t.line = line;
                    t.column = column;
                    t.int_value = 0;

                    if (!TokenArray_append(&result.tokens, t)) 
                        ramdie();
                }
            }
            else if (isdigit(string[i])) {

            }
            else if (string[i] == '.') {
                if (next && next == '.') {
                    // .. operator
                }
                else if (next && isdigit(next)) {
                    // .DD..f?
                }
                else {
                    // . operator
                }
            }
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