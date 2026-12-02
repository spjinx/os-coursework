/*
 * Lab 3 - Part (b)
 * Two threads (A and B) each print 5 lines of their own letter
 * per "round", looping about 10 rounds, WITH mutual exclusion this
 * time. A mutex is locked before a thread starts printing its block
 * of 5 lines and unlocked only after all 5 lines have been printed,
 * so a whole 5-line block is always printed atomically. No 5-line
 * block of A's or B's should ever be interrupted by the other thread.
 *
 * Compile: gcc -pthread -o part_b part_b_with_mutex.c
 * Run:     ./part_b
 */

#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

#define LOOPS 10   /* number of rounds each thread runs */
#define LINES 5    /* number of lines printed per round */

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

void *threadA(void *arg);
void *threadB(void *arg);

int main()
{
    pthread_t tidA, tidB;

    pthread_create(&tidA, NULL, threadA, NULL);
    pthread_create(&tidB, NULL, threadB, NULL);

    pthread_join(tidA, NULL);
    pthread_join(tidB, NULL);

    pthread_mutex_destroy(&mutex);

    return 0;
}

void *threadA(void *arg)
{
    int i, j;

    for (i = 1; i <= LOOPS; i++)
    {
        pthread_mutex_lock(&mutex);
        for (j = 0; j < LINES; j++)
        {
            printf("%d: AAAAAAAAA\n", i);
            usleep(1000);   /* delay while holding the lock, to make it
                                 easy to see that B cannot cut in here */
        }
        pthread_mutex_unlock(&mutex);
        usleep(2000);       /* give the other thread a fair chance to run */
    }
    return NULL;
}

void *threadB(void *arg)
{
    int i, j;

    for (i = 1; i <= LOOPS; i++)
    {
        pthread_mutex_lock(&mutex);
        for (j = 0; j < LINES; j++)
        {
            printf("%d: BBBBBBBBB\n", i);
            usleep(1000);
        }
        pthread_mutex_unlock(&mutex);
        usleep(2000);
    }
    return NULL;
}
