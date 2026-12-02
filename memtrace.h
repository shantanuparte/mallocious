#ifndef MEMTRACE
#define MEMTRACE

#include <stddef.h> //->size_t

void *mymalloc(size_t mem_size, char *file, int erlin);
void myfree(void *ptr);
void summ(); //short for summarize

#define malloc(ptr) mymalloc(ptr,__FILE__,__LINE__)
#define free(ptr) myfree(ptr)

#endif