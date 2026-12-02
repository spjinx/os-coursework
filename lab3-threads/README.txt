Lab 3 - Thread Synchronization (Producer/Consumer style demo, but with
two "printer" threads A and B)
===========================================================================

FILES
-----
part_a_no_mutex.c    - Part (a): two threads print A's and B's with NO
                       mutual exclusion.
part_b_with_mutex.c  - Part (b): same idea, but WITH mutual exclusion
                       (pthread mutex) so 5-line blocks are never split.
README.txt           - this file.

WHAT THE PROGRAMS DO
---------------------
Thread A loops 10 times. In each loop iteration ("round") it prints 5
lines that look like:
    <round>: AAAAAAAAA
Thread B does the same thing but prints 5 lines of B's instead:
    <round>: BBBBBBBBB

Both threads run at the same time (concurrently), so the two streams of
output can get mixed together on the screen -- that's exactly what we're
demonstrating.

PART (a): NO MUTUAL EXCLUSION
------------------------------
In part_a_no_mutex.c there is no lock around the block of 5 printf
statements. Each thread sleeps a small, random amount of time
(0-2 milliseconds, via usleep(rand() % 2000)) after every line it
prints. This random delay lets the operating system scheduler switch
back and forth between Thread A and Thread B at unpredictable points,
so when you run the program you should see the 5-line blocks of A's or
B's get interrupted/broken up by the other thread partway through
(e.g. 2 lines of A, then 3 lines of B, then more A's, etc).

Because the interleaving depends on OS scheduling and the random
delay, the exact output is different every time you run it -- that is
expected and fine. As long as you see at least one block of 5 A's or
B's get interrupted somewhere in the output, the demo is working
correctly (this is basically guaranteed to happen almost every run).

PART (b): WITH MUTUAL EXCLUSION
---------------------------------
In part_b_with_mutex.c a single global pthread_mutex_t is locked right
before a thread starts printing its 5 lines for the current round, and
is only unlocked after all 5 lines have been printed. This makes each
5-line block an atomic (uninterruptible) unit: while Thread A holds
the mutex and is printing its 5 A lines, Thread B cannot acquire the
mutex and therefore cannot print any B's in the middle of that block
(and vice versa).

After releasing the mutex, each thread sleeps briefly (usleep(2000))
so that the other thread gets a fair chance to grab the mutex next,
which produces a clean, alternating A-block / B-block pattern like the
sample output in the assignment. You can run this program several
times in a row and you should never see a 5-line block of A's or B's
split up by the other letter.

HOW TO COMPILE AND RUN
-----------------------
These programs use POSIX threads, so link with -pthread.

    Part (a):
        gcc -pthread -o part_a part_a_no_mutex.c
        ./part_a

    Part (b):
        gcc -pthread -o part_b part_b_with_mutex.c
        ./part_b

Both programs were written and tested on Linux (Ubuntu) with gcc.  If
you want to save the output to a file to look through it more easily,
you can redirect it, e.g.:

        ./part_a > part_a_output.txt
        ./part_b > part_b_output.txt

Run part_a (and part_b) a few times to see the difference: part_a's
output pattern changes every run and shows broken-up blocks of letters,
while part_b's output always shows clean, complete blocks of 5 A's
followed by 5 B's, round after round.
