/*
 * Lab 3 - Part (a)
 * Two threads (A and B) each print 5 lines of their own letter
 * per "round", looping about 10 rounds, WITHOUT any mutual
 * exclusion. Because there is no locking around each 5-line block,
 * the OS scheduler can switch between Thread A and Thread B in the
 * middle of a block of 5 lines, so you should see the 5-line groups
 * get interrupted / mixed together in the output.
 *
 * Compile: gcc -pthread -o part_a part_a_no_mutex.c
 * Run:     ./part_a
 */

#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>

#define LOOPS 10   /* number of rounds each thread runs */
#define LINES 5    /* number of lines printed per round */

void *threadA(void *arg);
void *threadB(void *arg);

int main()
{
    pthread_t tidA, tidB;

    srand(time(NULL));

    pthread_create(&tidA, NULL, threadA, NULL);
    pthread_create(&tidB, NULL, threadB, NULL);

    pthread_join(tidA, NULL);
    pthread_join(tidB, NULL);

    return 0;
}

void *threadA(void *arg)
{
    int i, j;

    for (i = 1; i <= LOOPS; i++)
    {
        for (j = 0; j < LINES; j++)
        {
            printf("%d: AAAAAAAAA\n", i);
            /* small RANDOM delay (0-2 ms) so the two threads drift in
               and out of step with each other instead of settling into
               a fixed alternating pattern -- this makes the lack of
               mutual exclusion easy to see in the printout */
            usleep(rand() % 2000);
        }
    }
    return NULL;
}

void *threadB(void *arg)
{
    int i, j;

    for (i = 1; i <= LOOPS; i++)
    {
        for (j = 0; j < LINES; j++)
        {
            printf("%d: BBBBBBBBB\n", i);
            usleep(rand() % 2000);
        }
    }
    return NULL;
}
