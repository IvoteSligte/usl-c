#include "lexer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct yy_buffer_state* YY_BUFFER_STATE;

// declared by bison
int yyparse(yyscan_t scanner); // entry-point

void yyset_in(FILE* file, yyscan_t scanner);

char* readFile(const char* name)
{
    const int CHUNK = 128;

    FILE* fptr = fopen("test.us", "r");

    if (fptr == NULL) {
        fprintf(stderr, "Failed to open file.\n");
        return NULL;
    }
    char* buf = malloc(CHUNK);
    size_t size = CHUNK;

    while (fgets(buf, size, fptr)) {
        size *= 2;
        buf = realloc(buf, size);
    }
    fclose(fptr);
    return realloc(buf, strlen(buf));
}

long fileSize(FILE* fptr)
{
    long pos = ftell(fptr);
    fseek(fptr, 0L, SEEK_END);
    long size = ftell(fptr);
    fseek(fptr, pos, SEEK_SET);
    return size;
}

int main()
{
    yyscan_t scanner;
    if (yylex_init(&scanner) != 0) {
        fprintf(stderr, "Failed to init lexer.\n");
        return 1;
    }
    ScannerExtra extra = {
        .invalidChar = '\0',
    };
    yylex_init_extra(extra, &scanner);
    FILE* fptr = fopen("test.us", "r");

    if (fptr == NULL) {
        fprintf(stderr, "Failed to open file.\n");
        return 1;
    }
    yyset_in(fptr, scanner);
    if (yyparse(scanner) == 0) {
        printf("Parse succeeded.\n");
    } else {
        printf("Parse failed.\n");
    }
    yylex_destroy(scanner);
    return 0;
}
