#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

#include "memtrace.h"

// we'll use actual 'malloc'
#undef malloc
#undef free
#undef calloc
#undef realloc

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
    if (node == NULL)
    {
        free(ptr);
        fprintf(stderr, "Error in giving memory to list\n");
        return NULL;
    }

    node->addres = ptr;
    node->errlin = erlin;
    node->size = mem_size;
    node->file = file;
    node->next = head_node; // first time head is NULL
    head_node = node;       // node is alread a ptr so no &node

    printf("Memory Aloocation: %zu bytes at %p, on line %d from file: %s\n", mem_size, ptr, erlin, file);

    return ptr;
}

void myfree(void *ptr)
{

    if (ptr == NULL)
        return;

    // ptr to ptr cause we need to store head as it's a ptr so we need ptr to ptr to store the ptr
    // we can also traverse through that though deferencing the curr_ptr
    // also cover curr_ptr with () lol
    LinkNode **curr_ptr = &head_node;

    while (*curr_ptr)
    {
        LinkNode *node = *curr_ptr;

        if (node->addres == ptr)
        {
            *curr_ptr = node->next; // curr_ptr still in like previous node we increment at the last of the fucntion

            free(ptr);
            free(node);
            return;
        }

        curr_ptr = &node->next;
    }

    fprintf(stderr, "myfree: %p was not allocated by mymalloc\n", ptr);
}

void summ()
{

    printf("\n\n Memory Leak Report \n\n");

    if (!head_node)
    {
        printf("No memory leaks detected. All good!\n");
    }
    else
    {
        LinkNode *temp = head_node;

        while (temp)
        {
            printf("Leaked %zu bytes at address %p (allocated at %s:%d)\n",
                   temp->size, temp->addres, temp->file, temp->errlin);

            temp = temp->next;
        }
    }
}

// num*size
void *mycalloc(int num, size_t mem_size, char *file, int erlin)
{

    if (mem_size <= 0)
    {
        errno = EINVAL;
        perror("Size cannot be 0 or negative");
        return NULL;
    }

    void *ptr = calloc(num, mem_size);

    if (ptr == NULL)
    {
        perror("mycalloc");
        return NULL;
    }

    LinkNode *node = (LinkNode *)malloc(sizeof(LinkNode));
    if (node == NULL)
    {
        free(ptr);
        fprintf(stderr, "Error in giving memory to list\n");
        return NULL;
    }

    node->addres = ptr;
    node->errlin = erlin;
    node->size = mem_size;
    node->file = file;
    node->next = head_node; 
    head_node = node;       
    printf("Memory Aloocation(calloc): %zu bytes at %p, on line %d from file: %s\n", mem_size, ptr, erlin, file);

    return ptr;
}

void *myrealloc(void *ptr, size_t mem_size, char *file, int erlin){

    if (mem_size == 0)
    {
        
    }
    

}
