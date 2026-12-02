#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX_REF_LEN   20   /* maximum of ref string */
#define NUM_PAGES      5   /* pages are numbered 1-5 */
#define MAX_FRAMES     5   /* no more frames than pages */

#define EMPTY         -1   /* marker empty frame */


/* gen random ref string of given length */
static void generate_reference_string(int ref[], int len)
{
    int i;
    for (i = 0; i < len; i++)
        ref[i] = (rand() % NUM_PAGES) + 1;   /* 1-5 */
}

/* Return i ref[i] in frame array, -1 if not res */
static int find_frame(const int frames[], int nframes, int page)
{
    int i;
    for (i = 0; i < nframes; i++)
        if (frames[i] == page)
            return i;
    return -1;
}

/* Print 1 line of trace table */
static void print_step(int step, int page, const int frames[], int nframes,
                       int fault, int victim)
{
    int i;

    printf(" %3d  |  %2d   | ", step + 1, page);

    for (i = 0; i < nframes; i++) {
        if (frames[i] == EMPTY)
            printf("  -");
        else
            printf(" %2d", frames[i]);
    }

    printf("   |  %s", fault ? "FAULT" : " hit " );

    if (fault && victim != EMPTY)
        printf("  (evicted page %d)", victim);
    else if (fault)
        printf("  (loaded into a free frame)");

    printf("\n");
}

/* table header. */
static void print_header(const char *title, int nframes)
{
    int i;

    printf(" %s\n", title);
    printf("Step  | Page  | ");
    for (i = 0; i < nframes; i++)
        printf(" F%d", i);
    printf("   | Result\n");
}


/*
 * OPT
 * On fault w all frames full, evict the res page whose next
 * use is furthest in the future. page that is never referenced again
 * is the best possible victim
 */
static int simulate_optimal(const int ref[], int len, int nframes)
{
    int frames[MAX_FRAMES];
    int faults = 0;
    int i, j, k;

    for (i = 0; i < nframes; i++)
        frames[i] = EMPTY;

    print_header("OPTIMAL page replacement", nframes);

    for (i = 0; i < len; i++) {
        int page   = ref[i];
        int victim = EMPTY;
        int fault  = 0;

        if (find_frame(frames, nframes, page) != -1) {
            /* hit nothing change */
            print_step(i, page, frames, nframes, 0, EMPTY);
            continue;
        }

        fault = 1;
        faults++;

        /* free frame? */
        int free_slot = find_frame(frames, nframes, EMPTY);

        if (free_slot != -1) {
            frames[free_slot] = page;
        } else {
            /* victim: furthest next use */
            int victim_slot = 0;
            int farthest    = -1;

            for (j = 0; j < nframes; j++) {
                int next_use = -1;              /* nah */
                for (k = i + 1; k < len; k++) {
                    if (ref[k] == frames[j]) {
                        next_use = k;
                        break;
                    }
                }

                if (next_use == -1) {           /* never used again ideal */
                    victim_slot = j;
                    break;
                }
                if (next_use > farthest) {
                    farthest    = next_use;
                    victim_slot = j;
                }
            }

            victim              = frames[victim_slot];
            frames[victim_slot] = page;
        }

        print_step(i, page, frames, nframes, fault, victim);
    }

    printf("OPTIMAL total page faults: %d\n", faults);
    return faults;
}

/*
 * LRU
 * Each frame carries timestamp of most recent ref.
 * On a fault w frames full, evict smallest timestamp.
 */
static int simulate_lru(const int ref[], int len, int nframes)
{
    int frames[MAX_FRAMES];
    int last_used[MAX_FRAMES];
    int faults = 0;
    int i, j;

    for (i = 0; i < nframes; i++) {
        frames[i]    = EMPTY;
        last_used[i] = -1;
    }

    print_header("LRU page replacement", nframes);

    for (i = 0; i < len; i++) {
        int page   = ref[i];
        int victim = EMPTY;
        int slot   = find_frame(frames, nframes, page);

        if (slot != -1) {
            last_used[slot] = i;                /* refresh recent */
            print_step(i, page, frames, nframes, 0, EMPTY);
            continue;
        }

        faults++;

        int free_slot = find_frame(frames, nframes, EMPTY);

        if (free_slot != -1) {
            frames[free_slot]    = page;
            last_used[free_slot] = i;
        } else {
            int victim_slot = 0;
            for (j = 1; j < nframes; j++)
                if (last_used[j] < last_used[victim_slot])
                    victim_slot = j;

            victim               = frames[victim_slot];
            frames[victim_slot]  = page;
            last_used[victim_slot] = i;
        }

        print_step(i, page, frames, nframes, 1, victim);
    }

    printf("---------------------------------------------------------------\n");
    printf("LRU total page faults: %d\n", faults);
    return faults;
}


int main(void)
{
    int ref[MAX_REF_LEN];
    int len = MAX_REF_LEN;
    int nframes = 0;
    int opt_faults, lru_faults;
    int i;

    srand((unsigned int) time(NULL));

    printf("Page Replacement Simulator: OPTIMAL vs LRU\n");
    printf("Reference string length = %d, pages 1..%d\n\n", MAX_REF_LEN, NUM_PAGES);

    /* Read # frames from the keyboard, w val */
    while (1) {
        printf("Enter the number of frames (1-%d): ", MAX_FRAMES);
        if (scanf("%d", &nframes) != 1) {
            printf("Invalid input. Please enter an integer.\n");
            while (getchar() != '\n')            /* flush bad in */
                ;
            continue;
        }
        if (nframes < 1 || nframes > MAX_FRAMES) {
            printf("Please enter a value between 1 and %d.\n", MAX_FRAMES);
            continue;
        }
        break;
    }

    generate_reference_string(ref, len);

    printf("\nGenerated reference string (%d references):\n  ", len);
    for (i = 0; i < len; i++)
        printf("%d ", ref[i]);
    printf("\n");
    printf("Number of frames: %d\n", nframes);

    opt_faults = simulate_optimal(ref, len, nframes);
    lru_faults = simulate_lru(ref, len, nframes);

    printf(" SUMMARY\n");
    printf("Reference string : ");
    for (i = 0; i < len; i++)
        printf("%d ", ref[i]);
    printf("\nFrames           : %d\n", nframes);
    printf("OPTIMAL faults   : %d  (fault rate %.1f%%)\n",
           opt_faults, 100.0 * opt_faults / len);
    printf("LRU faults       : %d  (fault rate %.1f%%)\n",
           lru_faults, 100.0 * lru_faults / len);

    if (lru_faults > opt_faults)
        printf("LRU generated %d more fault(s) than OPTIMAL.\n",
               lru_faults - opt_faults);
    else if (lru_faults == opt_faults)
        printf("LRU matched OPTIMAL on this reference string.\n");
    else
        printf("ERROR: LRU beat OPTIMAL - this should never happen???? What hell!?\n");

    return 0;
}
