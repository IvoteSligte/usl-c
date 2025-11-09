#include "glsl.h"
#include "free_ast.h"

char* fileToGLSL(File file) {
    Array auxStructs = glslPPFile(&file);
    char* output = glslGenFile(auxStructs, file);
    arr_free(Struct, auxStructs, freeStruct);
    return output;
}
