/*
 * sort.c
 *
 * Reads a list of names from standard input (one whitespace-separated
 * token per name) until EOF, then prints them to standard output in
 * ascending alphabetical order.
 *
 * Build:  gcc -Wall -o sort sort.c
 * Run:    ./sort
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NAMES 1024
#define NAME_LEN   64

/* Comparator used by qsort: each "element" is a fixed-size char array
 * of length NAME_LEN, so we just strcmp the two pointers. */
static int name_cmp(const void *a, const void *b) {
    return strcmp((const char *)a, (const char *)b);
}

int main(void) {
    static char names[MAX_NAMES][NAME_LEN];
    int count = 0;

    while (count < MAX_NAMES && scanf("%63s", names[count]) == 1) {
        count++;
    }

    qsort(names, (size_t)count, NAME_LEN, name_cmp);

    for (int i = 0; i < count; i++) {
        printf("%s\n", names[i]);
    }

    return 0;
}
