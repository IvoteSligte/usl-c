#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct yy_buffer_state* YY_BUFFER_STATE;

// declared by bison
int yyparse();

int YY_BUF_SIZE(FILE* file);
YY_BUFFER_STATE yy_create_buffer(FILE* file, int size);
void yy_switch_to_buffer(YY_BUFFER_STATE buffer);
void yy_delete_buffer(YY_BUFFER_STATE buffer);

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
    FILE* fptr = fopen("test.us", "r");

    if (fptr == NULL) {
        fprintf(stderr, "Failed to open file.\n");
        return 1;
    }
    YY_BUFFER_STATE buffer = yy_create_buffer(fptr, fileSize(fptr));

    yy_switch_to_buffer(buffer);
    if (yyparse() == 0) {
        printf("Parse succeeded.\n");
    } else {
        printf("Parse failed.\n");
    }
    yy_delete_buffer(buffer);

    return 0;
}
