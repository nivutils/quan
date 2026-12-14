#include <stdio.h>

#include "tokens.h"

int usage() {
    return printf("usage: quan file.quan") & 0x1;
}

int main(int argc, char** argv) {
    if (argc != 2) {
        return usage();
    }

    TokenizeResult tokens = tokenize_file(argv[1]);
    
    if (tokens.errors.data) {
        for (size_t i = 0; i < tokens.errors.length; i++) {
            printf("%s", tokens.errors.data[i].error);
        }

        return 1;
    }

    if (tokens.tokens.data) {
        for (size_t i = 0; i < tokens.tokens.length; i++) {
            print_token(tokens.tokens.data[i]);
        }
    }

    return 0;
}