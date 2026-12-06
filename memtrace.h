#ifndef MEMTRACE
#define MEMTRACE

#include <stddef.h> //->size_t

// due to struct padding moved errlin(4 bytes to down cause all are ptr's (8 byte)) just for convention lol
// cpu reads 16 bytes a time
typedef struct LinkNode
{
    void *addres;          // address of the ptr for user intended use
    void *canary_address;  // address to the starting ptr with canary ->
    size_t size;           // requested size
    char *file;            // Error file
    struct LinkNode *next; // ptr of the sturct not the ptr to allocated memory
    int errlin;            // error line
} LinkNode;

void *mymalloc(size_t mem_size, char *file, int erlin);
void *mycalloc(size_t num, size_t size, char *file, int erlin);
void *myrealloc(void *ptr, size_t size, char *file, int erlin);
void myfree(void *ptr);
void *canary_alloc(void *ptr, size_t mem_size);
void summ(); // short for summarize

#define malloc(ptr) mymalloc(ptr, __FILE__, __LINE__)
#define calloc(num, size) mycalloc(num, size, __FILE__, __LINE__)
#define realloc(ptr, size) myrealloc(ptr, size, __FILE__, __LINE__)
#define free(ptr) myfree(ptr)

#endif
