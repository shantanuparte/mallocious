#ifndef HASH
#define HASH

//I'll just directly do it in .h file cause i don't wanna add more .c file to make it large

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

#define SIZE 1024

typedef struct Node
{
    void *ptr;
    struct Node *next; //collision linked list
} Node;

typedef struct
{
    Node *bucket[SIZE];
} PtrHashSet;

size_t hash_func(void *ptr, size_t capacity){
    //to turn ptr into int todo operations
    uintptr_t address = (uintptr_t) ptr;

    //most of the hashes end with 0000 so we bit shift 4 bytes
    return (address >> 4) % capacity;
}

bool hash_add(PtrHashSet *set, void *ptr){
    size_t idx = hash_func(ptr, SIZE);

    Node *curr = set->bucket[idx];

    while (curr != NULL)
    {
        if (curr->ptr == ptr)
        {
            return false;
        }
        
        curr = curr->next;
    }
    
    Node *new_node = malloc(sizeof(Node));
    if (!new_node)
    {
        fprintf(stderr, "memory allocation failed for tracker\n");
        exit(1);
    }
    
    

    new_node->ptr = ptr;
    new_node->next = set->bucket[idx];
    set->bucket[idx] = new_node;

    return true;

}


#endif




