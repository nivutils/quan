/* https://github.com/nivutils/wfread/blob/main/wfread.h */

#pragma once

#include <stdio.h>
#include <stdlib.h>

char* wfread(char* file_path);

#ifdef WFREAD_IMPLEMENTATION

char* wfread(char* file_path) {
    if (!file_path)
        return 0;
    
    FILE *f = fopen(file_path, "rb");
    if (!f)
        return 0;

    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);

    char *string = (char*)malloc(fsize + 1);
    if (!string)
        return 0;

    fread(string, fsize, 1, f);
    fclose(f);

    string[fsize] = 0;   
    return string; 
}

#undef WFREAD_IMPLEMENTATION
#endif
