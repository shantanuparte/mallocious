#include <stdio.h>
#include <stdlib.h>
#include "memtrace.h"


int main(void) {
    int *arr = (int *)malloc(5 * sizeof(int));
    free(arr);

    char *str = (char *)calloc(10, sizeof(char));
    free(str);

    int *dyn = (int *)malloc(2 * sizeof(int));
    dyn = (int *)realloc(dyn, 4 * sizeof(int));
    free(dyn);

    int x = 10;
    free(&x);

    void *leaked = malloc(64);
    (void)leaked;

    summ();
    return 0;
}