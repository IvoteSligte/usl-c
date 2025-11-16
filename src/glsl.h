#pragma once

#include "ast.h"

// Preprocesses the file for GLSL emission.
void glslPPFile(File* file);

// Generates the GLSL code, assuming preprocessing has been done.
// Takes a file and an array of auxiliary structs, which is the result
// of the preprocessing pass.
char* glslGenFile(const File file);

// Does both GLSL preprocessing and code generation.
char* fileToGLSL(File* file);
