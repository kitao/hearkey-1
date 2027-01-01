/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Measure first attempts with incomplete recognition, without rendering any sound. */
#include <stdio.h>
#include <string.h>
#include "check.h"
#include "hearkey/composer.h"
#include "hearkey/dice.h"

enum { STARTS = 25000 };
enum Strategy { RANDOM_TRIAD, KNOW_DO, PREFER_MI, DIATONIC_ONLY };

static int recognizes(struct Attempt *a, const struct Question *q, enum Strategy strategy, uint32_t draw)
{
    if (strategy == DIATONIC_ONLY) {
        for (int i = 0; i < q->note_count; i++)
            if (!is_in_scale(q->notes[i].pitch - q->key.tonic, key_scale(q->key))) return 0;
        return 1;
    }
    int note = pitch_class(q->notes[0].pitch - q->key.tonic);
    const int choices[] = {0, MAJOR_THIRD, PERFECT_FIFTH};
    int guess = strategy == RANDOM_TRIAD ? choices[(draw * 3ULL) >> 32] :
                !note ? 0 : strategy == PREFER_MI || draw >> 31 ? MAJOR_THIRD : PERFECT_FIFTH;
    int pitch = 60 + guess;
    struct Answer answer = {0};
    if (judge(&answer, q, pitch, 0) == RIGHT) return 1;
    remember_comparison(a, q, pitch);
    return 0;
}

static int passes(int lesson, uint32_t seed, enum Strategy strategy)
{
    struct Attempt a = attempt_start(lesson, seed);
    for (int i = 0; i < MAX_QUESTIONS && !is_finished(&a) && !is_failed(&a); i++) {
        struct Question q;
        compose(&q, &a);
        attempt_hear(&a, q.key);
        seed = next_seed(seed);
        if (recognizes(&a, &q, strategy, seed)) attempt_pass(&a, q.last_key);
        else attempt_miss(&a, q.key);
    }
    CHECK(is_finished(&a) || is_failed(&a), "%d: incomplete attempt", lesson);
    return is_finished(&a);
}

static void compare(int first, int second, enum Strategy strategy, const char *label)
{
    int one = 0, two = 0, both = 0;
    for (uint32_t i = 1; i <= STARTS; i++) {
        int a = passes(first, i * 1327217885u, strategy);
        int b = passes(second, i * 375431599u, strategy);
        one += a;
        two += b;
        both += a && b;
    }
    if (strategy == DIATONIC_ONLY)
        CHECK(one < STARTS / 50 && two < STARTS / 50, "too many passes without an alteration");
    printf("%s in %d starts: L%d %d, L%d %d, both %d\n", label, STARTS, first, one,
           second, two, both);
}

static void check_new_notes(int lesson)
{
    /* The expected pitch sets come from the lesson progression, independently
     * of the composer's choice of words or distribution. */
    const char *added = lesson <= 2 || lesson == 7 || lesson == 8 ? "047" :
                        lesson == 5 || lesson == 6 ? "9B" : "25";
    const char *pitches = "0123456789AB";
    const char *all = *added == '0' ? "047" : *added == '9' ? "024579B" : "02457";
    unsigned extra[OCTAVE] = {0};
    int inferred = 0, counts = 0, matches = 0;
    unsigned endings[OCTAVE] = {0};
    for (int i = 1; i <= 2000; i++) {
        for (int miss = -1; miss < (int)strlen(added); miss++) {
            struct Attempt a = attempt_start(lesson, i * 1327217885u);
            int heard[OCTAVE] = {0};
            while (!is_finished(&a) && !is_failed(&a)) {
                struct Question q;
                compose(&q, &a);
                if (miss < 0) {
                    int first = pitch_class(q.notes[0].pitch - q.key.tonic);
                    int missing = 0, guess = -1, old_missing = 0;
                    for (int j = 0; j < OCTAVE; j++) {
                        if (!strchr(all, pitches[j])) continue;
                        int novel = strchr(added, pitches[j]) != NULL;
                        if (novel && !heard[j]) missing++;
                        if (heard[j] < (novel ? HEARTS : 1)) {
                            guess = j;
                            old_missing++;
                        }
                    }
                    if (missing == 1 && a.passed == QUESTIONS - HEARTS) inferred++;
                    if (a.passed == QUESTIONS - 1) {
                        CHECK(!missing, "%d: last answer required for coverage", lesson);
                        endings[first]++;
                        if (old_missing == 1) {
                            counts++;
                            matches += first == guess;
                        }
                    }
                }
                int wrong = 0;
                for (int j = 0; j < q.note_count; j++) {
                    int pitch = pitch_class(q.notes[j].pitch - q.key.tonic);
                    wrong |= miss >= 0 && pitches[pitch] == added[miss];
                    if (!j) heard[pitch]++;
                }
                attempt_hear(&a, q.key);
                if (wrong) attempt_miss(&a, q.key);
                else attempt_pass(&a, q.last_key);
            }
            if (miss >= 0) CHECK(is_failed(&a), "%d: passed without %c", lesson, added[miss]);
            else for (int j = 0; j < OCTAVE; j++) {
                if (!strchr(all, pitches[j])) continue;
                int least = strchr(added, pitches[j]) != NULL;
                CHECK(heard[j] >= least, "%d: missed pitch %d", lesson, j);
                extra[j] += heard[j] > least;
            }
        }
    }
    printf("L%d early forced draws %d/2000, old last-pitch guess right %d/%d\n",
           lesson, inferred, matches, counts);
    CHECK(matches < counts, "%d: counting still predicts the last pitch", lesson);
    for (int j = 0; j < OCTAVE; j++)
        if (strchr(all, pitches[j])) CHECK(extra[j] && endings[j], "%d: no variation or no final %d", lesson, j);
}

/* Omit a skill throughout an attempt while answering everything else
 * correctly. Score the actual slots and parts, including returns. */
static void check_omissions(void)
{
    int attempts = 0;
    for (int n = 1; n <= LESSONS; n++) {
        const struct Lesson *lesson = &lessons[n];
        int count = subject_count(lesson);
        int duet = lesson->kind == DUET;
        for (int i = 1; i <= 24; i++) {
            for (int gap = 0; gap < (count ? count : 1); gap++) {
                int rounds = duet ? 2 : rounds_in(lesson, gap);
                for (int part = 0; part < rounds; part++) {
                    struct Attempt a = attempt_start(n, i * 1327217885u);
                    while (!is_finished(&a) && !is_failed(&a)) {
                        struct Question q;
                        compose(&q, &a);
                        int slot = slot_due(&a);
                        int focus = !count || subject_in(lesson, slot) == &subjects[lesson->subjects[gap]];
                        int missing = focus && (duet ? slot % 2 : a.round) == part;
                        attempt_hear(&a, q.key);
                        if (missing) attempt_miss(&a, q.key);
                        else attempt_pass(&a, q.last_key);
                    }
                    CHECK(is_failed(&a), "%d: passed without subject %d part %d", n, gap, part);
                    attempts++;
                }
            }
        }
    }
    printf("%d attempts omitting a subject or part across %d lessons\n", attempts, LESSONS);
}

int main(void)
{
    for (int n = 1; n <= 10; n++) check_new_notes(n);
    check_omissions();
    compare(1, 2, RANDOM_TRIAD, "Guess");
    compare(1, 2, KNOW_DO, "Know Do");
    compare(1, 2, PREFER_MI, "Know Do, otherwise Mi");
    compare(33, 36, DIATONIC_ONLY, "Diatonic only");
    compare(40, 45, DIATONIC_ONLY, "Diatonic only");
    return report("short course measurements");
}
