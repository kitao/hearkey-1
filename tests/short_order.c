/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Listeners with no pitch recognition. Only COUNT gets the previous
 * first pitches from the corrections and successful guesses. */
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "hearkey/composer.h"
#include "hearkey/dice.h"

enum Player { CORRECT, COUNT, CYCLE, FIXED, UNIFORM, PLAYERS };
enum { STARTS = 10000 };

struct Outcome {
    int passes, latest, forced, last;
};

static int choose(enum Player player, const char *choices, const int *history, int turn, uint32_t draw)
{
    static const int scale[] = {0, 2, 4, 5, 7, 9, 11};
    int count = strlen(choices);
    int index = (draw * (uint64_t)count) >> 32;
    if (player == COUNT) {
        for (int i = 0; i < count; i++)
            if (history[choices[i] - '1'] < history[choices[index] - '1']) index = i;
    } else if (player == CYCLE) index = turn % count;
    else if (player == FIXED) index = 0;
    return 60 + scale[choices[index] - '1'];
}

static void play(struct Outcome *out, int lesson, enum Player player, uint32_t seed)
{
    const char *choices = degree_choices(&lessons[lesson]);
    const char *focus = subject_in(&lessons[lesson], 0)->focus.line;
    int history[STEPS_PER_OCTAVE] = {0}, unseen = strlen(focus);
    struct Attempt a = attempt_start(lesson, seed);
    while (!is_finished(&a) && !is_failed(&a)) {
        struct Question q;
        compose(&q, &a);
        attempt_hear(&a, q.key);
        if (player == CORRECT && unseen == 1) {
            if (a.passed == QUESTIONS - 1) out->last++;
            if (a.passed == QUESTIONS - HEARTS) out->forced++;
        }
        struct Answer answer = {0};
        int wrong = 0;
        for (int k = 0; k < q.note_count; k++) {
            seed = next_seed(seed);
            int key = player == CORRECT ? key_to_show(&q, k, 0) :
                      choose(player, choices, history, question_number(&a) + k, seed);
            if (judge(&answer, &q, key, 0) == WRONG_NOTE) {
                remember_comparison(&a, &q, key);
                attempt_miss(&a, q.key);
                wrong = 1;
                break;
            }
        }
        if (!wrong) {
            CHECK(is_complete(&answer, &q), "%d: incomplete answer", lesson);
            attempt_pass(&a, q.last_key);
        }
        /* Only after the player has submitted an answer. */
        int actual = step_in_key(q.notes[0].pitch, q.key);
        if (!history[actual] && strchr(focus, '1' + actual)) {
            unseen--;
            if (player == CORRECT && out->latest < a.passed) out->latest = a.passed;
        }
        history[actual]++;
    }
    out->passes += is_finished(&a);
}

int main(void)
{
    puts("lesson player starts passes lastRequired earlierRequired latestFirst");
    for (int n = 1; n <= 10; n++) {
        for (int p = 0; p < PLAYERS; p++) {
            struct Outcome out = {0};
            for (uint32_t i = 1; i <= STARTS; i++)
                play(&out, n, p, 0xa62d3b9u + i * 0x9e3779b9u);
            printf("%d %d %d %d %d %d %d\n", n, p, STARTS, out.passes, out.last,
                   out.forced, out.latest);
            if (p == CORRECT) {
                CHECK(out.passes == STARTS, "%d: correct answers failed", n);
                CHECK(!out.last && out.latest <= QUESTIONS - 2, "%d: late pitch due", n);
            } else if (p == FIXED) CHECK(!out.passes, "%d: passed on a fixed key", n);
        }
    }
    return report("order and guessing");
}
