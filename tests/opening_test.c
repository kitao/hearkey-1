/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * The listener knows all but two notes and hears those two as a single
 * category. Use all the feedback, including corrections and the part count.
 */
#include "check.h"
#include "hearkey/composer.h"

enum Guess { OPPOSITE, LESS_FREQUENT, TIE_BY_LAST, COUNT_PARTS, DIRECTION, BELOW_OR_COUNT,
             BELOW_OR_PART, GUESSES };

static int passes(int lesson, int seed, int low, int high, enum Guess rule, int copy)
{
    struct Attempt attempt = attempt_start(lesson, seed);
    int previous[2] = {low, low}, balance[2] = {0};
    int by_part = rule == COUNT_PARTS || rule == BELOW_OR_PART;
    /* Also try copying the last correction whenever the slot can be identified. */
    int known[QUESTIONS][2] = {0};
    while (!is_finished(&attempt) && !is_failed(&attempt)) {
        struct Deck deck = deck_of(&attempt);
        struct Turn turn = turn_at(&deck, question_number(&attempt));
        struct Question q;
        compose(&q, &attempt);
        attempt_hear(&attempt, q.key);
        int degree = pitch_class(q.notes[0].pitch - q.key.tonic);
        int answer = q.key.tonic + degree;
        int *saved = &known[turn.slot][attempt.round];
        if (degree == low || degree == high) {
            int group = by_part ? attempt.round : 0;
            int opposite = previous[group] == low ? high : low;
            int rarer = balance[group] > 0 ? low : high;
            int guess = rule == OPPOSITE || (rule != LESS_FREQUENT && !balance[group])
                            ? opposite : rarer;
            int below = q.notes[0].pitch < reference_pitch(&q);
            if (rule == DIRECTION) guess = below ? high : low;
            if (below && (rule == BELOW_OR_COUNT || rule == BELOW_OR_PART)) guess = high;
            answer = q.key.tonic + guess;
            /* Given two alternatives, even a wrong verdict identifies the note. */
            previous[group] = degree;
            balance[group] += degree == high ? 1 : -1;
        }
        if (copy && !turn.recent && *saved) answer = *saved;
        answer = nearest_on_keyboard(answer, 0);
        struct Answer keys = {0};
        int right = judge(&keys, &q, answer, 0) == RIGHT;
        if (!turn.recent) *saved = q.key.tonic + degree;
        if (right) attempt_pass(&attempt, q.last_key);
        else {
            remember_comparison(&attempt, &q, answer);
            attempt_miss(&attempt, q.key);
        }
    }
    return is_finished(&attempt);
}

int main(void)
{
    enum { RUNS = 5000 };
    const int degrees[] = {0, MAJOR_THIRD, PERFECT_FIFTH};
    for (int lesson = 1; lesson <= 2; lesson++) {
        for (int i = 0; i < 3; i++) for (int j = i + 1; j < 3; j++) {
            int low = degrees[i], high = degrees[j];
            for (enum Guess rule = OPPOSITE; rule <= TIE_BY_LAST; rule++) {
                for (int copy = 0; copy <= 1; copy++) {
                    int wins = 0;
                    for (int run = 0; run < RUNS; run++)
                        wins += passes(lesson, 4100000 + lesson * RUNS + run, low, high, rule, copy);
                    CHECK(100 * wins < 3 * RUNS, "lesson %d, %d and %d, guess %d copy %d passed %d/%d",
                          lesson, low, high, rule, copy, wins, RUNS);
                }
            }
        }
    }
    /* Try to separate the two new scale degrees by their position alone. */
    for (int lesson = 3; lesson <= 6; lesson++) {
        int low = lesson <= 4 ? 2 : 9, high = lesson <= 4 ? 5 : 11;
        for (enum Guess rule = OPPOSITE; rule < GUESSES; rule++) {
            int wins = 0;
            for (int run = 0; run < RUNS; run++)
                wins += passes(lesson, 5200000 + lesson * RUNS + run, low, high, rule, 0);
            CHECK(100 * wins < 3 * RUNS, "lesson %d, new pitches, guess %d passed %d/%d",
                  lesson, rule, wins, RUNS);
        }
    }
    return report("Opening contrasts with feedback");
}
