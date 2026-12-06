#include <stdio.h>
#include <stdlib.h>
#include "memtrace.h"

int main(void)
{
    int *ptr1 = (int *)malloc(sizeof(int));
    free(ptr1);
    free(ptr1);

    double *ptr2 = (double *)malloc(5 * sizeof(double));
    (void)ptr2;

    return 0;
}


