#pragma once

#include "array.h"
#include "ast.h"

typedef struct {
    Span span;
    char* msg;
} DeclError;

Array checkDeclarations(File file);
