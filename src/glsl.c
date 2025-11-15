#include "glsl.h"

void freeAuxStruct(Struct* struc) {
    // aux structs do not have any owned data except the arrays
    free(arr_get(Field, struc->fields, 0)->type.dimensions.data);
    free(struc->fields.data);
}

char* fileToGLSL(File file) {
    Array auxStructs = glslPPFile(&file);
    char* output = glslGenFile(auxStructs, file);
    arr_free(Struct, auxStructs, freeAuxStruct);
    return output;
}
