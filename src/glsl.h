#pragma once

#include "ast.h"
#include "glsl/ast.h"

// Processes the file into a GLSL AST (GLFile).
GLFile glslTranslateFile(const File* file);

// Generates the GLSL code, assuming preprocessing has been done.
// Takes a file and an array of auxiliary structs, which is the result
// of the preprocessing pass.
char* glslGenFile(const GLFile file);

// Frees the GLSL AST.
void glslFreeFile(GLFile file);

// Does both GLSL preprocessing and code generation.
char* fileToGLSL(File* file);
