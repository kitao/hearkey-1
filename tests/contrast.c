/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * How often can a player who hears two pitches as one still pass?
 * Run with tests/run.py contrast. No synthesis and no time limit.
 */
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "hearkey/composer.h"
#include "hearkey/judge.h"

enum { STARTS = 5000, STAGES = 4 };
static const int lessons_to_try[STAGES] = {70, 79, 87, 94};
enum Choice { SWITCH, PARITY, ALTERNATE, OPPOSITE, LESS_COMMON, COIN, PARTNER };

/* Try all strategies on the same start together. They share the music only
 * until their actual records differ. The first miss helps locate a record.
 * A later miss or a different seed still needs a full comparison. */
static const struct Question *music_for(int stage, const struct Attempt *attempt)
{
    struct Sample {
        struct Attempt attempt;
        struct Question question;
    };
    static struct Sample samples[STAGES][MAX_QUESTIONS][MAX_QUESTIONS + 1];
    int first = attempt->misses ? attempt->missed[0] + 1 : 0;
    struct Sample *sample = &samples[stage][question_number(attempt)][first];
    if (memcmp(attempt, &sample->attempt, sizeof *attempt)) {
        sample->attempt = *attempt;
        compose(&sample->question, attempt);
    }
    return &sample->question;
}

/* The learner hears everything else correctly, even in the four-note lines.
 * They can use the visible number or remember the preceding verdicts.
 * A mistake ends the question. Its return can change the following draws. */
static int try_start(int lesson, int seed, int stage, int altered, int natural, enum Choice rule,
                     int change)
{
    struct Attempt attempt = attempt_start(lesson, seed);
    int encounters = 0, previous = natural, balance = 0;
    uint32_t coin = seed * 0x87a332adU;
    while (!is_finished(&attempt) && !is_failed(&attempt)) {
        const struct Question *q = music_for(stage, &attempt);
        CHECK(q->parts == 1 && q->note_count == format_in(&lessons[lesson], 0).melody,
              "lesson %d asks for %d notes", lesson, q->note_count);
        int number = question_number(&attempt);
        struct Answer answer = {0};
        attempt_hear(&attempt, q->key);
        for (int i = 0; i < q->note_count; i++) {
            int pitch = q->notes[i].pitch;
            int degree = pitch_class(pitch - q->key.tonic);
            int choice = degree;
            if (degree == altered || degree == natural) {
                switch (rule) {
                case SWITCH: choice = number < change ? altered : natural; break;
                case PARITY: choice = number % 2 ? natural : altered; break;
                case ALTERNATE: choice = encounters++ % 2 ? natural : altered; break;
                case OPPOSITE: choice = previous == altered ? natural : altered; break;
                case LESS_COMMON: choice = balance > 0 ? natural : altered; break;
                case PARTNER: {
                    int other = q->notes[1 - i].pitch;
                    int partner = pitch_class(other - q->key.tonic);
                    int seventh = partner == MINOR_SEVENTH || partner == MAJOR_SEVENTH;
                    choice = seventh ? natural : altered;
                    if (change && (partner == natural || partner == altered))
                        choice = pitch < other ? natural : altered;
                    break;
                }
                case COIN:
                    coin = 1664525u * coin + 1013904223u;
                    choice = coin >> 31 ? natural : altered;
                    break;
                }
                previous = degree;
                balance += degree == altered ? 1 : -1;
            }
            /* A four-note line moves by at most a third. In a pair keep
             * the heard direction. A guessed key must also be reachable. */
            if (q->note_count == 4)
                pitch = within_octave(pitch + choice - degree, i ? answer.last_key - OCTAVE / 2 : 60);
            else
                pitch = key_to_show(q, i, 0) + choice - degree;
            pitch = nearest_on_keyboard(pitch, 0);
            CHECK(is_on_keyboard(pitch, 0), "off the keyboard in lesson %d", lesson);
            if (is_mistake(judge(&answer, q, pitch, 0))) break;
        }
        if (is_complete(&answer, q)) attempt_pass(&attempt, q->last_key);
        else attempt_miss(&attempt, q->key);
    }
    return is_finished(&attempt);
}

static int passes(int stage, int run, int altered, int natural, enum Choice rule, int change)
{
    return try_start(lessons_to_try[stage], run + stage * STARTS, stage, altered, natural, rule, change);
}

/* Hearing the tonic and every other note need not mean hearing the
 * difference between the two sevenths. Include feedback and counting. */
static void try_sevenths(int lesson, int offset)
{
    int passed[COIN + 1] = {0};
    for (int run = 1; run <= STARTS; run++)
        for (enum Choice rule = SWITCH; rule <= COIN; rule++)
            passed[rule] += try_start(lesson, offset + run, 0, MAJOR_SEVENTH, MINOR_SEVENTH, rule, 0);
    printf("Sevenths L%d natural %d parity %d alternate %d opposite %d less common %d coin %d\n",
           lesson, passed[SWITCH], passed[PARITY], passed[ALTERNATE], passed[OPPOSITE],
           passed[LESS_COMMON], passed[COIN]);
    for (enum Choice rule = SWITCH; rule <= COIN; rule++)
        CHECK(passed[rule] < STARTS / 50, "%d: strategy %d passed %d times", lesson, rule, passed[rule]);
}

/* A learner might also give back the new sixth for both forms. */
static void try_sixths(int lesson)
{
    int natural = 0, raised = 0, companion = 0, direction = 0;
    const int lower = MAJOR_SIXTH - 1;
    for (int seed = 1; seed <= STARTS; seed++) {
        natural += try_start(lesson, seed, 0, MAJOR_SIXTH, lower, SWITCH, 0);
        raised += try_start(lesson, seed, 0, MAJOR_SIXTH, lower, SWITCH, MAX_QUESTIONS);
        companion += try_start(lesson, seed, 0, MAJOR_SIXTH, lower, PARTNER, 0);
        direction += try_start(lesson, seed, 0, MAJOR_SIXTH, lower, PARTNER, 1);
    }
    printf("Sixths L%d natural %d raised %d partner %d direction %d\n",
           lesson, natural, raised, companion, direction);
    CHECK(!companion && !direction, "the other note reveals the sixth in %d", lesson);
    CHECK(!natural && !raised, "only one sixth in %d", lesson);
}

/* Full credit for every other note. In one direction the player
 * misses the altered note, in the other a natural line is misheard as
 * altered. Both are real losses, with normal returns and feedback. */
static void try_chord_colors(int lesson)
{
    int passed[2] = {0};
    for (int seed = 1; seed <= STARTS; seed++)
        for (int expects = 0; expects <= 1; expects++) {
            struct Attempt a = attempt_start(lesson, seed);
            while (!is_failed(&a) && !is_finished(&a)) {
                const struct Question *q = music_for(0, &a);
                attempt_hear(&a, q->key);
                struct Answer answer = {0};
                int altered = 0;
                for (int i = 0; i < q->note_count; i++) {
                    int pitch = q->notes[i].pitch;
                    int outside = !is_in_scale(pitch - q->key.tonic, key_scale(q->key));
                    altered |= outside;
                    if (outside && !expects) pitch--;
                    if (expects && !altered && i == q->note_count - 1) pitch++;
                    if (is_mistake(judge(&answer, q, pitch, 0))) break;
                }
                if (is_complete(&answer, q)) attempt_pass(&a, q->last_key);
                else attempt_miss(&a, q->key);
            }
            passed[expects] += is_finished(&a);
        }
    printf("L%d always natural %d always assumes an alteration %d\n", lesson, passed[0], passed[1]);
    CHECK(!passed[0] && passed[1] < STARTS / 50, "one-sided guessing in %d", lesson);
}

static const int changes[] = {MAX_QUESTIONS, 0, QUESTIONS / 2, 10};
enum { SWITCHES = sizeof changes / sizeof *changes, PAIRS = 6 };
struct Results {
    int counts[SWITCHES][STAGES], all[SWITCHES];
    int history[STAGES][COIN + 1], through[COIN + 1];
};

static void try_pair(struct Results *result, int run, int altered, int natural)
{
    for (int j = 0; j < SWITCHES; j++) {
        int every = 1;
        for (int i = 0; i < STAGES; i++) {
            int success = passes(i, run, altered, natural, SWITCH, changes[j]);
            result->counts[j][i] += success;
            every &= success;
        }
        result->all[j] += every;
    }
    for (enum Choice rule = PARITY; rule <= COIN; rule++) {
        int every = 1;
        for (int i = 0; i < STAGES; i++) {
            int success = passes(i, run, altered, natural, rule, 0);
            result->history[i][rule] += success;
            every &= success;
        }
        result->through[rule] += every;
    }
}

static void show_pair(const struct Results *result, int altered, int natural)
{
    static const char *const rules[] = {
        "always altered", "always natural", "altered through Q6", "altered through Q10"
    };
    static const char *const names[] = {"", "odd question", "alternate", "opposite",
                                        "less common", "coin"};
    for (int j = 0; j < SWITCHES; j++) {
        const int *counts = result->counts[j];
        printf("%2d vs %2d  %-20s", altered, natural, rules[j]);
        for (int i = 0; i < STAGES; i++) printf("  L%d %4d", lessons_to_try[i], counts[i]);
        printf("  all %4d\n", result->all[j]);
        for (int i = 0; i < STAGES; i++)
            CHECK(counts[i] < STARTS / 50, "lesson %d: %d pass with %d vs %d, %s",
                  lessons_to_try[i], counts[i], altered, natural, rules[j]);
    }
    for (int i = 0; i < STAGES; i++) {
        printf("%2d vs %2d  L%d", altered, natural, lessons_to_try[i]);
        for (enum Choice rule = PARITY; rule <= COIN; rule++) {
            int count = result->history[i][rule];
            printf("  %s %d", names[rule], count);
            /* A listener can hear all but a single pair. On the former
             * three-note line an opposite guess passed over one in six. */
            CHECK(count < STARTS / 20, "lesson %d: %d pass with %d vs %d, %s",
                  lessons_to_try[i], count, altered, natural, names[rule]);
        }
        putchar('\n');
    }
    printf("%2d vs %2d  all", altered, natural);
    for (enum Choice rule = PARITY; rule <= COIN; rule++)
        printf("  %s %d", names[rule], result->through[rule]);
    putchar('\n');
}

int main(void)
{
    const int altered[] = {3, 6, 10}; /* Lowered Mi, raised Fa and lowered Ti. */
    struct Results pairs[PAIRS] = {0};
    printf("Semitones above Do. First-attempt passes per %d starts.\n", STARTS);
    for (int run = 1; run <= STARTS; run++)
        for (int i = 0; i < PAIRS; i++) {
            int pitch = altered[i / 2], natural = pitch + (i % 2 ? 1 : -1);
            try_pair(&pairs[i], run, pitch, natural);
        }
    for (int i = 0; i < PAIRS; i++) {
        int pitch = altered[i / 2];
        show_pair(&pairs[i], pitch, pitch + (i % 2 ? 1 : -1));
    }
    try_sixths(107);
    try_sixths(117);
    try_sevenths(92, 0);
    try_sevenths(100, STAGES * STARTS);
    for (int i = 1; i <= LESSONS; i++) {
        int name = lessons[i].subjects[0];
        if (lessons[i].kind == SUBJECT && (name == MELODY_OVER_DOMINANTS || name == BORROWED_NOTES))
            try_chord_colors(i);
    }
    return report("contrast");
}
