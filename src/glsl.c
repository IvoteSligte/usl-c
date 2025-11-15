#include "glsl.h"

void freeAuxStruct(Struct* struc) {
    // aux structs do not have any owned data except the arrays
    free(struc->fields.data);
}

char* fileToGLSL(File file) {
    Array auxStructs = glslPPFile(&file);
    char* output = glslGenFile(auxStructs, file);
    arr_free(Struct, auxStructs, freeAuxStruct);
    return output;
}
