#pragma once

#include <stdlib.h>

#define alloc(value) ({                          \
    typeof(value)* data = malloc(sizeof(value)); \
    if (data == NULL)                            \
        abort();                                 \
    *data = value;                               \
    data;                                        \
})
