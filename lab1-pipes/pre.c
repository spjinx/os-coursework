/*
 * pre.c
 *
 * Reads pairs of (name, GPA) from standard input until EOF.
 * Prints the name of every student whose GPA is strictly greater than 3.0.
 *
 * Input format (whitespace-separated):
 *     <name> <gpa>
 *     <name> <gpa>
 *     ...
 *     <Ctrl-D>
 *
 * Build:  gcc -Wall -o pre pre.c
 * Run:    ./pre
 */

#include <stdio.h>

#define NAME_MAX_LEN 64

int main(void) {
    char  name[NAME_MAX_LEN];
    float gpa;

    /* scanf returns the number of successfully matched items.
     * When EOF is reached (or the input no longer matches),
     * the return value will be less than 2 and we stop reading. */
    while (scanf("%63s %f", name, &gpa) == 2) {
        if (gpa > 3.0f) {
            printf("%s\n", name);
        }
    }

    return 0;
}
