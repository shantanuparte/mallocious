// main.c - test driver for memtrace.h
//
// Build:  gcc -Wall -Wextra -g -o test main.c
// Run:    ./test <test number>     (run without args to see the list)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// must be defined in exactly ONE .c file, and the header must come AFTER
// the standard headers so the malloc/free macros don't mangle them
#define MEMTRACE_IMPLEMENTATION
#include "memtrace.h"

// 1. Clean run: everything freed, report should say no leaks
static void test_clean(void)
{
    int *a = malloc(sizeof(int) * 10);
    char *b = malloc(64);
    for (int i = 0; i < 10; i++)
        a[i] = i;
    strcpy(b, "hello memtrace");
    printf("b = %s\n", b);
    free(a);
    free(b);
}

// 2. Leak: only one of three allocations is freed
static void test_leak(void)
{
    char *a = malloc(100);
    char *b = malloc(200);
    char *c = malloc(300);
    (void)a;
    (void)c;
    free(b);
    // report should list the 100 and 300 byte leaks
}

// 3. Buffer overflow: write 1 byte past the end -> abort on free
static void test_overflow(void)
{
    char *p = malloc(10);
    volatile int idx = 10; // volatile so the compiler doesn't warn/optimize
    p[idx] = 'X';
    free(p); // end canary check should fire
}

// 4. Buffer underflow: write 1 byte before the start -> abort on free
static void test_underflow(void)
{
    char *p = malloc(10);
    volatile int idx = -1;
    p[idx] = 'X';
    free(p); // start canary check should fire
}

// 5. Double free -> abort
static void test_double_free(void)
{
    int *p = malloc(sizeof(int));
    free(p);
    free(p); // should be detected
}

// 6. Realloc: grow and shrink, data must survive
static void test_realloc(void)
{
    int *p = malloc(sizeof(int) * 4);
    for (int i = 0; i < 4; i++)
        p[i] = i + 1;

    p = realloc(p, sizeof(int) * 100); // grow
    for (int i = 0; i < 4; i++)
        printf("grown p[%d] = %d (expected %d)\n", i, p[i], i + 1);

    p = realloc(p, sizeof(int) * 2); // shrink
    printf("shrunk p[0] = %d, p[1] = %d (expected 1, 2)\n", p[0], p[1]);

    free(p);
}

// 7. Calloc: memory must be zeroed
static void test_calloc(void)
{
    int *p = calloc(8, sizeof(int));
    int all_zero = 1;
    for (int i = 0; i < 8; i++)
        if (p[i] != 0)
            all_zero = 0;
    printf("calloc zeroed: %s\n", all_zero ? "YES" : "NO (bug!)");
    free(p);
}

// 8. Invalid free: pointer never came from malloc (should print error, not crash)
static void test_invalid_free(void)
{
    static int not_heap = 5;
    free(&not_heap);
    free(NULL); // should just warn
}

// 9. Edge cases: zero-size alloc and calloc overflow (both should return NULL)
static void test_edge_cases(void)
{
    void *p = malloc(0);
    printf("malloc(0)  -> %p (expected NULL)\n", p);

    void *q = calloc((size_t)-1, 16);
    printf("calloc overflow -> %p (expected NULL)\n", q);

    void *r = calloc(0, 4);
    printf("calloc(0,4) -> %p (expected NULL)\n", r);
}

// 10. Stress: many allocations, free in shuffled order
static void test_stress(void)
{
    enum { N = 2000 };
    void *ptrs[N];
    for (int i = 0; i < N; i++)
        ptrs[i] = malloc((size_t)(i % 97) + 1);

    // free evens first, then odds
    for (int i = 0; i < N; i += 2)
        free(ptrs[i]);
    for (int i = 1; i < N; i += 2)
        free(ptrs[i]);
}

typedef struct
{
    const char *name;
    void (*fn)(void);
} Test;

int main(int argc, char **argv)
{
    Test tests[] = {
        {"clean run (no leaks)", test_clean},
        {"leak detection", test_leak},
        {"buffer overflow (aborts)", test_overflow},
        {"buffer underflow (aborts)", test_underflow},
        {"double free (aborts)", test_double_free},
        {"realloc grow/shrink", test_realloc},
        {"calloc zeroing", test_calloc},
        {"invalid free / NULL free", test_invalid_free},
        {"edge cases (0 size, overflow)", test_edge_cases},
        {"stress (2000 allocs)", test_stress},
    };
    int count = (int)(sizeof(tests) / sizeof(tests[0]));

    if (argc < 2)
    {
        printf("Usage: %s <test number>\n\n", argv[0]);
        for (int i = 0; i < count; i++)
            printf("  %d: %s\n", i + 1, tests[i].name);
        return 0;
    }

    int n = atoi(argv[1]);
    if (n < 1 || n > count)
    {
        fprintf(stderr, "Invalid test number\n");
        return 1;
    }

    printf("=== Running test %d: %s ===\n", n, tests[n - 1].name);
    tests[n - 1].fn();
    printf("=== Test %d finished ===\n", n);
    return 0; // atexit(summ) prints the leak report after this
}