#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

#include "memtrace.h"

// we'll use actual 'malloc'
#undef malloc
#undef free

// due to struct padding moved errlin(4 bytes to down cause all are ptr's (8 byte)) just for convention lol
// cpu reads 16 bytes a time
typedef struct LinkNode
{
    void *addres;          // address of the ptr to struct
    size_t size;           // requested size
    char *file;            // Error file
    struct LinkNode *next; // ptr of the sturct not the ptr to allocated memory
    int errlin;            // error line
} LinkNode;

LinkNode *head_node = NULL;

void *mymalloc(size_t mem_size, char *file, int erlin)
{

    if (mem_size <= 0)
    {
        errno = EINVAL;
        perror("Size cannot be 0 or negative");
        return NULL;
    }

    void *ptr = malloc(mem_size);
    if (ptr == NULL)
    {
        perror("mymalloc");
        return NULL;
    }

    LinkNode *node = (LinkNode *)malloc(sizeof(LinkNode));
    node->addres = ptr;
    node->errlin = erlin;
    node->size = mem_size;
    node->file = file;
    node->next = head_node; // first time head is NULL
    head_node = node;       // node is alread a ptr so no &node

    printf("Memory Aloocation: %zu bytes at %p, on line %d from file: %s\n", mem_size, ptr, erlin, file);

    return ptr;
}
