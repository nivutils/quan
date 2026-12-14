#pragma once
#include <stdlib.h>

#define DA_DECLARE(T, name) typedef struct name { \
    T* data; \
    size_t length; \
    size_t capacity; \
} name;

#define DA_IMPLEMENT(T, name) \
void name##_init(name* da) { \
    da->data = 0; \
    da->length = 0; \
    da->capacity = 0;\
}\
\
int name##_append(name* da, T val) { \
    if (!da->data) { \
        T* new = (T*)malloc(16 * sizeof(T)); \
        if (!new) \
            return 0; \
        \
        da->capacity = 16; \
        da->data = new;\
        da->data[0] = val; \
        da->length = 1; \
        return 1; \
    } \
    \
    if (da->length < da->capacity) { \
        da->data[da->length++] = val; \
        return 1; \
    } else { \
        size_t new_capacity = da->capacity * 2; \
        T* new = (T*)realloc(da->data, new_capacity * sizeof(T)); \
        if (!new) \
            return 0; \
        \
        da->data = new; \
        da->capacity = new_capacity; \
        da->data[da->length++] = val; \
        return 1; \
    } \
    \
    return 0; \
}
