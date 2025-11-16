#include "glsl.h"

void freeAuxStruct(Struct* struc) {
    // aux structs do not have any owned data except the arrays
    free(arr_first(Field, struc->fields)->type.dimensions.data);
    free(struc->fields.data);
}

char* fileToGLSL(File* file) {
    glslPPFile(file);
    return glslGenFile(*file);
}
