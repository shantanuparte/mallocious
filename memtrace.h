#ifndef MEMTRACE
#define MEMTRACE

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <errno.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#define malloc(ptr) mymalloc(ptr, __FILE__, __LINE__)
#define calloc(num, size) mycalloc(num, size, __FILE__, __LINE__)
#define realloc(ptr, size) myrealloc(ptr, size, __FILE__, __LINE__)
#define free(ptr) myfree(ptr)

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

#ifdef MEMTRACE_IMPLEMENTATION

// we'll use actual 'malloc'
#undef malloc
#undef free
#undef calloc
#undef realloc

// size of base 2 cause modulo us slow and base 2 provides bitsiwer AND which is a lot faster
#define SIZE 1024
#define CANARY 0xDD    // 16bytes front and end
#define CANARY_BUFF 16 // both sides 16 bytes

typedef struct Node
{
    void *ptr;
    struct Node *next; // collision linked list
} Node;

typedef struct
{
    Node *bucket[SIZE];
} PtrHashSet;

LinkNode *head_node = NULL;
PtrHashSet freed_pointerz = {{0}}; // gives memory

// static mean value persists across callz
static int atexit_initialized = 0;
static size_t total_allocation = 0;
static size_t total_frees = 0;
static size_t current_bytes = 0;
static size_t peak_bytes = 0;

// start of hash

// first implemented thomas wang's then to splitmix
size_t hash_func(void *ptr, size_t capacity)
{
    // Splitmix64 implementation

    // we removed += cause hash function wouldn't be determinishtec(same ptr wouldn't do same result)
    uint64_t z = (uintptr_t)ptr + 0x9e3779b97f4a7c15; // used uintptr instead of uint64
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9;
    z = (z ^ (z >> 27)) * 0x94d049bb133111eb;
    z = z ^ (z >> 31);

    // size shouldn't off the capacity
    return z % capacity;
}

bool hash_add(PtrHashSet *set, void *ptr)
{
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

void hash_remove(PtrHashSet *set, void *ptr)
{
    size_t idx = hash_func(ptr, SIZE);
    Node **curr = &(set->bucket[idx]);

    while (*curr != NULL)
    {
        if ((*curr)->ptr == ptr)
        {
            Node *target = *curr;
            *curr = target->next;
            free(target);
            return;
        }
        curr = &((*curr)->next);
    }
}

bool hash_contains(PtrHashSet *set, void *ptr)
{
    for (Node *c = set->bucket[hash_func(ptr, SIZE)]; c; c = c->next)
        if (c->ptr == ptr)
            return true;
    return false;
}
// end of hash

// define this first cause mmmyalloc should know this
static void ensure_atexit_registered(void)
{
    if (!atexit_initialized)
    {
        atexit(summ);
        atexit_initialized = 1;
    }
}

void *canary_alloc(void *ptr, size_t mem_size)
{

    // void *memset(void *ptr, int x, size_t n); -> n= no. of bytes to fill from ptr

    memset(ptr, CANARY, CANARY_BUFF);                            // start of the ptr
    memset(ptr + (mem_size - CANARY_BUFF), CANARY, CANARY_BUFF); // end of the ptr

    return ptr + CANARY_BUFF; // user ptr return
}

void *mymalloc(size_t mem_size, char *file, int erlin)
{
    // changed all the ptr to canary_ptr as that is intended to use for free
    // user will user the ptr
    ensure_atexit_registered();

    if (mem_size == 0)
    {
        errno = EINVAL;
        fprintf(stderr, "[MEMTRACE ERROR] %s:%d -> mymalloc() called with 0 bytes. Allocation rejected.\n", file, erlin);
        return NULL;
    }

    size_t total_size = CANARY_BUFF + mem_size + CANARY_BUFF;

    void *canary_ptr = malloc(total_size);

    if (canary_ptr == NULL)
    {
        perror("mymalloc");
        return NULL;
    }

    // remove from the hash set if present
    void *ptr = canary_alloc(canary_ptr, total_size);
    hash_remove(&freed_pointerz, ptr); //

    LinkNode *node = (LinkNode *)malloc(sizeof(LinkNode));
    if (node == NULL)
    {
        free(canary_ptr);
        fprintf(stderr, "Error in giving memory to list\n");
        return NULL;
    }

    node->canary_address = canary_ptr;
    node->addres = ptr;
    node->errlin = erlin;
    node->size = mem_size;
    node->file = file;
    node->next = head_node; // first time head is NULL
    head_node = node;       // node is alread a ptr so no &node

    // stats
    total_allocation++;
    current_bytes += mem_size; // (or num * mem_size for calloc)
    if (current_bytes > peak_bytes)
    {
        peak_bytes = current_bytes;
    }

    printf("Memory Aloocation: %zu bytes at %p, on line %d from file: %s\n", mem_size, ptr, erlin, file);

    return ptr;
}

void myfree(void *ptr)
{

    if (ptr == NULL)
    {
        fprintf(stderr, "[MEMTRACE WARNING] myfree() received a NULL pointer.\n");
        return;
    }

    if (hash_contains(&freed_pointerz, ptr))
    {
        fprintf(stderr, "[MEMTRACE FATAL] Double-Free detected! Pointer %p was already freed.\n", ptr);
        abort();
    }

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

            // canary stuff
            // do ops on canary ptr in linked list lol i forgot
            // 0XDD is unsigned char

            // start canary check
            unsigned char *start_ptr = (unsigned char *)node->canary_address;
            for (int i = 0; i < CANARY_BUFF; i++)
            {
                if (start_ptr[i] != CANARY)
                {
                    fprintf(stderr, "[MEMTRACE FATAL] Buffer Underflow / Heap Corruption!\n");
                    fprintf(stderr, "  -> Address %p (allocated at %s:%d)\n", ptr, node->file, node->errlin);
                    fprintf(stderr, "  -> Start canary corrupted at byte offset %d (expected 0x%X, found 0x%X)\n", i, CANARY, start_ptr[i]);
                    abort();
                }
            }

            // end canary check
            unsigned char *end_ptr = (unsigned char *)((char *)node->addres + node->size);
            for (int i = 0; i < CANARY_BUFF; i++)
            {
                if (end_ptr[i] != CANARY)
                {
                    fprintf(stderr, "[MEMTRACE FATAL] Buffer Overflow / Heap Corruption!\n");
                    fprintf(stderr, "  -> Address %p (allocated at %s:%d, size: %zu bytes)\n", ptr, node->file, node->errlin, node->size);
                    fprintf(stderr, "  -> End canary corrupted at byte offset %d (expected 0x%X, found 0x%X)\n",
                            i, CANARY, end_ptr[i]);
                    abort();
                }
            }

            // updating stats
            current_bytes -= node->size;
            total_frees++;

            hash_add(&freed_pointerz, ptr);
            free(node->canary_address);
            free(node);
            return;
        }

        curr_ptr = &node->next;
    }

    fprintf(stderr, "[MEMTRACE ERROR] Invalid Free: Pointer %p was never allocated by mymalloc/mycalloc.\n", ptr);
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

    printf("\n\n=== Memory Stats Report ===\n");
    printf("Total Allocations : %zu\n", total_allocation);
    printf("Total Frees       : %zu\n", total_frees);
    printf("Current Bytes     : %zu\n", current_bytes);
    printf("Peak Bytes        : %zu\n", peak_bytes);

    if (total_allocation != total_frees)
    {
        printf("\n[WARNING] Mismatch between allocations and frees!\n");
    }
}

// num*size
void *mycalloc(size_t num, size_t mem_size, char *file, int erlin)
{
    ensure_atexit_registered();

    if (num <= 0 || mem_size == 0)
    {
        fprintf(stderr, "[MEMTRACE ERROR] %s:%zu -> mycalloc() invalid arguments: count = %d, size = %zu\n", file, erlin, num, mem_size);
        return NULL;
    }

    if (num > SIZE_MAX / mem_size)
    {
        fprintf(stderr, "[MEMTRACE ERROR] %s:%d -> mycalloc() size overflow.\n", file, erlin);
        return NULL;
    }

    size_t total_size = mem_size * num;
    // removed calloc cause i can't add custom 16 bytes directly
    void *ptr = mymalloc(total_size, file, erlin); // automatically allocated canary so don't add in totol

    if (ptr == NULL)
    {
        fprintf(stderr, "[MEMTRACE ERROR] %s:%d -> mycalloc() failed to allocate %zu total bytes.\n", file, erlin, total_size);
        return NULL;
    }

    memset(ptr, 0, (mem_size * num)); // zero the memory as calloc does

    return ptr;
}

void *myrealloc(void *ptr, size_t mem_size, char *file, int line)
{
    if (mem_size == 0)
    {
        fprintf(stderr, "[MEMTRACE WARNING] %s:%d -> myrealloc() requested 0 bytes. Freeing pointer %p.\n", file, line, ptr);
        myfree(ptr);
        return NULL;
    }

    // gives size back if not given rememver to add this somewhere
    if (ptr == NULL)
        return mymalloc(mem_size, file, line);

    if (hash_contains(&freed_pointerz, ptr))
    {
        fprintf(stderr, "[MEMTRACE FATAL] Use-After-Free detected in realloc() on %p\n", ptr);
        abort();
    }

    LinkNode **curr_ptr = &head_node;
    while (*curr_ptr)
    {
        LinkNode *node = *curr_ptr;

        if (node->addres == ptr)
        {
            size_t good_oll_size = node->size;

            void *new_ptr = mymalloc(mem_size, file, line);
            if (new_ptr == NULL)
            {
                fprintf(stderr, "[MEMTRACE ERROR] %s:%d -> myrealloc() failed to allocate new block of %zu bytes.\n", file, line, mem_size);
                return NULL;
            }

            // if new memory is less then copy less
            memcpy(new_ptr, ptr, good_oll_size > mem_size ? mem_size : good_oll_size);

            printf("[MEMTRACE INFO] Reallocated %zu bytes -> %p (old address: %p) at %s:%d\n", mem_size, new_ptr, ptr, file, line);

            myfree(ptr);
            return new_ptr;
        }
        curr_ptr = &node->next;
    }

    fprintf(stderr, "[MEMTRACE ERROR] %s:%d -> myrealloc() failed: Pointer %p was not found in active allocations list.\n", file, line, ptr);
    return NULL;
}

#define malloc(ptr) mymalloc(ptr, __FILE__, __LINE__)
#define calloc(num, size) mycalloc(num, size, __FILE__, __LINE__)
#define realloc(ptr, size) myrealloc(ptr, size, __FILE__, __LINE__)
#define free(ptr) myfree(ptr)

#endif

#endif
