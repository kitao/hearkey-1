/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Compare possible shortcuts on the very same starts. Strategies take the
 * same path up to a disagreement, so compose that path just once.
 */
#include <stdio.h>
#include <stdlib.h>

#include "hearkey/composer.h"
#include "hearkey/dice.h"

enum Strategy {
    COIN, COUNT, COUNT_PART, DIRECTION, LOW_OR_PART, LOW_OR_COUNT, OPPOSITE, ALTERNATE,
    FAMILIAR, NEW, FIRST, FIRST_TWO, THIRD, SIXTH, THREE_OLD, LAST_HEART, LOW_OR_FIRST,
    AFTER_TWO, AFTER_THREE_NEW, UNTIL_CONFIRMED, AFTER_FOUR_NEW, AFTER_FIVE_NEW,
    HIGH_AFTER_FIRST, HIGH, BY_REGISTER, REGISTER_PART, LOW_THEN_COUNT, LOW_THEN_PART,
    HIGH_OR_COUNT, LOW_OR_REGISTER, LOW_OR_REGISTER_PART, STRATEGIES
};

struct Record {
    int old, fresh, last, balance[2], previous[2];
    int net[2][3], recent[2][3]; /* Per register, together and then by part. */
    uint32_t coin;
};

struct Pair {
    int familiar, novel;
    int passes[STRATEGIES];
};

static int rarer(int balance, int previous)
{
    return balance ? balance < 0 : previous == 1;
}

static unsigned prefer_new(struct Record *r, int part, int below, int misses)
{
    int n = r->old + r->fresh;
    int fewer = rarer(r->fresh - r->old, r->last);
    int by_part = rarer(r->balance[part], r->previous[part]);
    int height = rarer(r->net[below][0], r->recent[below][0]);
    int local = rarer(r->net[below][part+1], r->recent[below][part+1]);
    r->coin = next_seed(r->coin);
    const int decisions[STRATEGIES] = {
        [COIN] = !(r->coin >> 31), [COUNT] = fewer, [COUNT_PART] = by_part,
        [DIRECTION] = below, [LOW_OR_PART] = below || by_part, [LOW_OR_COUNT] = below || fewer,
        [OPPOSITE] = r->last == 1, [ALTERNATE] = n % 2, [FAMILIAR] = 0, [NEW] = 1,
        [FIRST] = n > 0, [FIRST_TWO] = n > 1, [THIRD] = n != 2, [SIXTH] = n != 5,
        [THREE_OLD] = r->old >= 3, [LAST_HEART] = !(misses == 2 && r->old < 3),
        [LOW_OR_FIRST] = below || n > 0, [AFTER_TWO] = r->old != 2,
        [AFTER_THREE_NEW] = r->fresh < 3 || r->old >= 3, [UNTIL_CONFIRMED] = r->old > 0,
        [AFTER_FOUR_NEW] = r->fresh < 4 || r->old >= 3,
        [AFTER_FIVE_NEW] = r->fresh < 5 || r->old >= 3,
        [HIGH_AFTER_FIRST] = !below && n > 0, [HIGH] = !below,
        [BY_REGISTER] = height, [REGISTER_PART] = local,
        [LOW_THEN_COUNT] = below ? height : fewer, [LOW_THEN_PART] = below ? local : by_part,
        [HIGH_OR_COUNT] = !below || height, [LOW_OR_REGISTER] = below || height,
        [LOW_OR_REGISTER_PART] = below || local
    };
    unsigned choices = 0;
    for (int i = 0; i < STRATEGIES; i++) choices |= (unsigned)decisions[i] << i;
    return choices;
}

static void play(struct Pair *pair, struct Attempt a, struct Record r, unsigned remaining)
{
    while (remaining && !is_finished(&a) && !is_failed(&a)) {
        struct Question q;
        compose(&q, &a);
        attempt_hear(&a, q.key);
        int degree = pitch_class(q.notes[0].pitch - q.key.tonic);
        if (degree == pair->familiar || degree == pair->novel) {
            int fresh = degree == pair->novel;
            int below = q.notes[0].pitch < reference_pitch(&q);
            unsigned choose = prefer_new(&r, a.round, below, a.misses);
            unsigned wrong = remaining & (fresh ? ~choose : choose);
            /* The verdict discloses the member of this two-note pair. */
            r.old += !fresh;
            r.fresh += fresh;
            r.last = r.previous[a.round] = fresh ? 2 : 1;
            r.balance[a.round] += fresh ? 1 : -1;
            r.recent[below][0] = r.recent[below][a.round+1] = r.last;
            r.net[below][0] += fresh ? 1 : -1;
            r.net[below][a.round+1] += fresh ? 1 : -1;
            if (wrong) {
                int key = 60 + (fresh ? pair->familiar : pair->novel);
                struct Answer answer = {0};
                if (judge(&answer, &q, key, 0) != WRONG_NOTE) abort();
                struct Attempt missed = a;
                remember_comparison(&missed, &q, key);
                attempt_miss(&missed, q.key);
                play(pair, missed, r, wrong);
                remaining &= ~wrong;
            }
        }
        if (remaining) {
            struct Answer answer = {0};
            if (judge(&answer, &q, 60 + degree, 0) != RIGHT) abort();
            attempt_pass(&a, q.last_key);
        }
    }
    if (is_finished(&a))
        for (int i = 0; i < STRATEGIES; i++) pair->passes[i] += (remaining >> i) & 1;
}

#ifdef HEARKEY_SHORT_COURSE
/* Run the same guesses against the single-note lessons. Include every pair,
 * since a player can confuse a new pitch with a returning neighbor too. */
int main(void)
{
    enum { RUNS = 2500 };
    const int triad[] = {0, 4, 7}, scale[] = {0, 2, 4, 5, 7, 9, 11};
    int over = 0, regressions = 0;
    for (int lesson = 1; lesson <= 6; lesson++) {
        const int *notes = lesson <= 2 ? triad : scale;
        int count = 3 + 2 * ((lesson - 1) / 2);
        for (int i = 0; i < count; i++) for (int j = i + 1; j < count; j++) {
            struct Pair pair = {notes[i], notes[j]}, original = pair;
            int new_i = count == 3 || (count == 5 ? i == 1 || i == 3 : i >= 5);
            int new_j = count == 3 || (count == 5 ? j == 1 || j == 3 : j >= 5);
            for (uint32_t k = 1; k <= RUNS; k++) {
                struct Attempt a = attempt_start(lesson, k * 1327217885u);
                struct Record r = {.coin = a.seed ^ 0x192081u};
                play(&pair, a, r, (1u << STRATEGIES) - 1);
                if (new_i && new_j) {
                    /* Same starts and guesses with comparison feedback disabled. */
                    a.note_plan &= ~COMPARE_MISSES;
                    play(&original, a, r, (1u << COIN) | (1u << COUNT));
                }
            }
            if ((new_i && pair.passes[NEW]) || (new_j && pair.passes[FAMILIAR]) ||
                (new_i && new_j && (pair.passes[COUNT] >= original.passes[COUNT] ||
                                    pair.passes[COIN] >= original.passes[COIN]))) {
                fprintf(stderr, "L%d %d/%d missed a new pitch or lost the comparison benefit\n",
                        lesson, notes[i], notes[j]);
                regressions++;
            }
            int worst = 0;
            for (int k = 0; k < STRATEGIES; k++)
                if (pair.passes[k] > pair.passes[worst]) worst = k;
            printf("L%d %d/%d in %d: coin %d, count %d, fixed %d/%d, max %d (strategy %d)\n",
                   lesson, notes[i], notes[j], RUNS, pair.passes[COIN], pair.passes[COUNT],
                   pair.passes[FAMILIAR], pair.passes[NEW], pair.passes[worst], worst);
            /* Report the earlier benchmark separately from program errors.
             * It tested two calls per question after the opening four. */
            if (100 * pair.passes[worst] >= 3 * RUNS) over++;
        }
    }
    printf("Opening pairs with a strategy passing at least 3 percent: %d (review separately)\n", over);
    return regressions != 0;
}
#else
int main(int argc, char **argv)
{
    if (argc != 5) return 2;
    int lesson = atoi(argv[1]), first = atoi(argv[2]), runs = atoi(argv[3]), version = atoi(argv[4]);
    if (lesson < 3 || lesson > 6 || first < 1 || runs < 1 || version < 0 || version > 4) return 2;
    struct Pair five[] = {{0, 2}, {4, 2}, {4, 5}, {7, 5}, {2, 5}};
    struct Pair seven[] = {{7, 9}, {0, 11}, {9, 11}};
    struct Pair *pairs = lesson <= 4 ? five : seven;
    int count = lesson <= 4 ? 5 : 3;
    int coverage = 0;
    for (int i = 0; i < runs; i++) {
        struct Attempt a = attempt_start(lesson, first + i);
        if (version == 3 && lesson >= 5)
            a.note_plan = FRESH_RETURNS | COMPARE_MISSES | BOTH_REGISTERS;
        if (version < 3 && lesson >= 5)
            a.note_plan = FRESH_RETURNS | COMPARE_MISSES | SEVEN_WITH_NEIGHBORS;
        if (version == 0) a.note_plan = FRESH_RETURNS | (lesson <= 4 ? FIVE_DEGREES : SEVEN_DEGREES);
        if (version == 1) a.note_plan &= ~COMPARE_MISSES;
        struct Record r = {.coin = a.seed ^ 0x192081u};
        for (int j = 0; j < count; j++) play(&pairs[j], a, r, (1u << STRATEGIES) - 1);
        if (lesson >= 5 && version >= 2) {
            int seen[OCTAVE] = {0};
            while (!is_finished(&a)) {
                struct Question q;
                compose(&q, &a);
                attempt_hear(&a, q.key);
                int delta = q.notes[0].pitch - reference_pitch(&q);
                seen[pitch_class(delta)] |= delta < 0 ? 1 : 2;
                attempt_pass(&a, q.last_key);
            }
            coverage += seen[MAJOR_SIXTH] == 3 && seen[MAJOR_SEVENTH] == 3;
        }
    }
    for (int j = 0; j < count; j++) {
        printf("%d %d %d %d %d %d", lesson, first, runs, version, pairs[j].familiar, pairs[j].novel);
        for (int k = 0; k < STRATEGIES; k++) printf(" %d", pairs[j].passes[k]);
        printf(" %d\n", coverage);
    }
}
#endif
