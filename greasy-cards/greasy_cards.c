#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <pthread.h>

/* tunables */
#define MAX_PLAYERS 20
#define DECK_BUF    256   
/* circular-buffer capacity (≥ 52 is plenty) */

/* program arguments */
static int n_players;
static int chips_per_bag;

/* deck  (circular buffer, protected by game_mtx) */
static int deck_buf[DECK_BUF];
static int deck_head;   /* index of next card to draw */
static int deck_cnt;    /* cards currently in the deck */

/* game state  (protected by game_mtx)*/
static int greasy_card;
static int player_hand[MAX_PLAYERS];
static int setup_done   = 0;   /* dealer finished setup for this round */
static int round_over   = 0;
static int round_winner = -1;  /* 0-indexed */
static int current_turn = 0;   /* 0-indexed player whose turn it is */

/* chip bag  (protected by chips_mtx) */
static int chips_left = 0;

/* synchronisation */
static pthread_mutex_t   game_mtx  = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t    setup_cv  = PTHREAD_COND_INITIALIZER;
static pthread_cond_t    turn_cv   = PTHREAD_COND_INITIALIZER;
static pthread_barrier_t bar_start;   /* sync at round start */
static pthread_barrier_t bar_end;     /* sync before printing results */

static pthread_mutex_t   chips_mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t   log_mtx   = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t   rng_mtx   = PTHREAD_MUTEX_INITIALIZER;

static FILE *log_fp;

/* RNG */
static unsigned int rng_state;

/* Thread-safe wrapper around rand_r; returns [0, max) */
static int rng(int max)
{
    pthread_mutex_lock(&rng_mtx);
    int r = (int)(rand_r(&rng_state) % (unsigned)max);
    pthread_mutex_unlock(&rng_mtx);
    return r;
}

/* card -> display string */
/* out must be at least 4 bytes */
static void cstr(int v, char out[4])
{
    if      (v ==  1) { out[0] = 'A'; out[1] = '\0'; }
    else if (v == 11) { out[0] = 'J'; out[1] = '\0'; }
    else if (v == 12) { out[0] = 'Q'; out[1] = '\0'; }
    else if (v == 13) { out[0] = 'K'; out[1] = '\0'; }
    else sprintf(out, "%d", v);
}

/* deck helpers  (must be called with game_mtx held) */
static int ddraw(void)
{
    if (deck_cnt == 0) { fprintf(stderr, "FATAL: deck empty\n"); exit(1); }
    int c   = deck_buf[deck_head];
    deck_head = (deck_head + 1) % DECK_BUF;
    deck_cnt--;
    return c;
}

static void dback(int c)
{
    deck_buf[(deck_head + deck_cnt) % DECK_BUF] = c;
    deck_cnt++;
}

/* Fisher-Yates shuffle of a fresh 52-card deck */
static void dshuffle(void)
{
    deck_head = 0;
    deck_cnt  = 52;
    for (int i = 0; i < 52; i++) deck_buf[i] = i % 13 + 1;  /* values 1-13 × 4 */
    for (int i = 51; i > 0; i--) {
        int j = rng(i + 1);
        int t = deck_buf[i]; deck_buf[i] = deck_buf[j]; deck_buf[j] = t;
    }
}

/* logging  (game_mtx → log_mtx order is safe) */
static void wlog(const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt); vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
    pthread_mutex_lock(&log_mtx);
    fprintf(log_fp, "%s\n", buf);
    fflush(log_fp);
    pthread_mutex_unlock(&log_mtx);
}

/* Log deck contents – call while holding game_mtx */
static void wlog_deck(void)
{
    pthread_mutex_lock(&log_mtx);
    fprintf(log_fp, "DECK:");
    for (int i = 0; i < deck_cnt; i++) {
        char b[4];
        cstr(deck_buf[(deck_head + i) % DECK_BUF], b);
        fprintf(log_fp, " %s", b);
    }
    fprintf(log_fp, "\n");
    fflush(log_fp);
    pthread_mutex_unlock(&log_mtx);
}

/* chip eating */
/*
 * op serialised by chips_mtx so three log lines 
 * (before-state, eat, after-state) are always contiguous and
 * consistent
 * lock order: chips_mtx -> log_mtx
 */
static void eat_chips(int pid)
{
    int n = rng(5) + 1;   /* eat 1-5 chips */

    pthread_mutex_lock(&chips_mtx);

    if (chips_left == 0) {
        chips_left = chips_per_bag;
        wlog("PLAYER %d: opens a new bag", pid + 1);
        wlog("BAG: %d chips left", chips_left);
    }

    if (n > chips_left) n = chips_left;
    wlog("BAG: %d chips left", chips_left);   /* state BEFORE eating */
    chips_left -= n;
    int after = chips_left;

    pthread_mutex_unlock(&chips_mtx);

    wlog("PLAYER %d: eats %d chips", pid + 1, n);
    wlog("BAG: %d chips left", after);
}

/* player thread */
static void *player_fn(void *arg)
{
    int id = *(int *)arg;   /* 0 */

    for (int rnd = 1; rnd <= n_players; rnd++) {

        int dealer = (rnd - 1) % n_players;   /* 0-indexed dealer for this round */

        /* BARRIER: all threads enter the round together */
        pthread_barrier_wait(&bar_start);

         /* DEALER SETUP */
        if (id == dealer) {

            pthread_mutex_lock(&game_mtx);

            dshuffle();
            greasy_card = ddraw();
            {
                char gc[4]; cstr(greasy_card, gc);
                wlog("PLAYER %d: shuffles the deck", id + 1);
                wlog("PLAYER %d: Greasy Card is %s", id + 1, gc);
            }

            for (int p = 0; p < n_players; p++) {
                player_hand[p] = ddraw();
                char hc[4]; cstr(player_hand[p], hc);
                wlog("PLAYER %d: dealt %s to Player %d", id + 1, hc, p + 1);
            }

            /* open first chip bag for this round */
            pthread_mutex_lock(&chips_mtx);
            chips_left = chips_per_bag;
            pthread_mutex_unlock(&chips_mtx);
            wlog("BAG: %d chips in new bag", chips_per_bag);

            round_over   = 0;
            round_winner = -1;
            current_turn = rnd % n_players;   /* first player AFTER dealer */
            setup_done   = 1;

            wlog("PLAYER %d: signals round %d begins", id + 1, rnd);

            pthread_cond_broadcast(&setup_cv);
            pthread_mutex_unlock(&game_mtx);

            /* dealer eats chips while waiting for the round to end */
            eat_chips(id);

            pthread_mutex_lock(&game_mtx);
            while (!round_over)
                pthread_cond_wait(&turn_cv, &game_mtx);
            pthread_mutex_unlock(&game_mtx);

        /* NON-DEALER: wait for setup, then play turns  */
        } else {

            /* wait for dealer to finish setup */
            pthread_mutex_lock(&game_mtx);
            while (!setup_done)
                pthread_cond_wait(&setup_cv, &game_mtx);
            pthread_mutex_unlock(&game_mtx);

            /* play loop */
            while (1) {

                pthread_mutex_lock(&game_mtx);

                /* wait for my turn OR for the round to end */
                while (!round_over && current_turn != id)
                    pthread_cond_wait(&turn_cv, &game_mtx);

                if (round_over) {
                    pthread_mutex_unlock(&game_mtx);
                    break;
                }

                /* MY TURN */
                char hc[4], dc[4], gc[4];
                cstr(player_hand[id], hc);
                cstr(greasy_card,     gc);
                wlog("PLAYER %d: hand %s", id + 1, hc);

                int drawn = ddraw();
                cstr(drawn, dc);
                wlog("PLAYER %d: draws %s", id + 1, dc);

                /* win condition: either card in hand matches the greasy card value */
                if (drawn == greasy_card || player_hand[id] == greasy_card) {
                    char h2[4]; cstr(player_hand[id], h2);
                    wlog("PLAYER %d: hand (%s,%s) <> Greasy card is %s",
                         id + 1, h2, dc, gc);
                    player_hand[id] = drawn;
                    round_winner    = id;
                    round_over      = 1;
                    pthread_cond_broadcast(&turn_cv);
                    pthread_mutex_unlock(&game_mtx);
                    break;
                }

                /* No match means discard one card at random, put it at back of deck */
                int choice    = rng(2);   /* 0 = discard held card, 1 = discard drawn */
                int discarded = (choice == 0) ? player_hand[id] : drawn;
                int kept      = (choice == 0) ? drawn            : player_hand[id];
                player_hand[id] = kept;
                dback(discarded);

                char disc[4], kc[4];
                cstr(discarded, disc);
                cstr(kept,      kc);
                wlog("PLAYER %d: discards %s at random", id + 1, disc);
                wlog("PLAYER %d: hand %s",               id + 1, kc);
                wlog_deck();

                /* Advance turn pointer, skipping the dealer */
                do {
                    current_turn = (current_turn + 1) % n_players;
                } while (current_turn == dealer);

                pthread_cond_broadcast(&turn_cv);
                pthread_mutex_unlock(&game_mtx);

                /* Eat chips after releasing game_mtx so others can proceed */
                eat_chips(id);
            }
        }

        /* all threads sync before printing results */
        pthread_barrier_wait(&bar_end);

        /* print round result (console + log) */
        char res[128];
        if      (id == round_winner) snprintf(res, sizeof res, "Player %d won round %d",  id + 1, rnd);
        else if (id == dealer)       snprintf(res, sizeof res, "Player %d: Round ends",   id + 1);
        else                         snprintf(res, sizeof res, "Player %d lost round %d", id + 1, rnd);

        printf("%s\n", res);
        fflush(stdout);
        wlog("%s", res);

        /* Dealer resets setup_done so the next round's wait works correctly.
         * happens before bar_start of the next iteration, so non-dealers
         * are blocked at the barrier until the reset is complete. */
        if (id == dealer) {
            pthread_mutex_lock(&game_mtx);
            setup_done = 0;
            pthread_mutex_unlock(&game_mtx);
        }
    }

    return NULL;
}

/* main */
int main(int argc, char *argv[])
{
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <seed> <n_players> <chips_per_bag>\n", argv[0]);
        return 1;
    }

    rng_state     = (unsigned)atoi(argv[1]);
    n_players     = atoi(argv[2]);
    chips_per_bag = atoi(argv[3]);

    if (n_players < 2 || n_players > MAX_PLAYERS) {
        fprintf(stderr, "n_players must be between 2 and %d\n", MAX_PLAYERS);
        return 1;
    }

    log_fp = fopen("greasy_cards.log", "w");
    if (!log_fp) { perror("fopen"); return 1; }

    pthread_barrier_init(&bar_start, NULL, (unsigned)n_players);
    pthread_barrier_init(&bar_end,   NULL, (unsigned)n_players);

    pthread_t threads[MAX_PLAYERS];
    int       ids    [MAX_PLAYERS];
    for (int i = 0; i < n_players; i++) {
        ids[i] = i;
        pthread_create(&threads[i], NULL, player_fn, &ids[i]);
    }
    for (int i = 0; i < n_players; i++)
        pthread_join(threads[i], NULL);

    pthread_barrier_destroy(&bar_start);
    pthread_barrier_destroy(&bar_end);
    fclose(log_fp);

    printf("\nGame over. Log written to greasy_cards.log\n");
    return 0;
}
