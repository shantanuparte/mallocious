#include <stdio.h>


#include "memtrace.h"

int main()
{
    

    int n = 5;
    int *arr;

    arr = malloc(n * sizeof(int));

    if (arr == NULL) {
        perror("Memory allocation failed");
        return 1;
    }

    for (int i = 0; i < n; i++)
    {
        arr[i] = (i + 1) * 10;
    }

    printf("The elements are: ");
    for (int i = 0; i < n; i++)
    {
        printf("%d ", arr[i]);
    }
    printf("\n");

    //i know not freed the memory lol

    summ(); 
    return 0;
}