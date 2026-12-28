/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Watches the order of the questions and the return of those that were missed.
 */
#include <string.h>

#include "check.h"
#include "learner.h"
#include "hearkey/composer.h"
#include "hearkey/walk.h"
#include "rules.h"

enum { SEEDS = 300, A_LESSON = 100 };

/* Every slot comes once. */
static void check_slots(const struct Deck *deck, int lesson)
{
    int seen = 0;
    CHECK(deck->count == ALL_DOTS, "lesson %d deals %d questions", lesson, deck->count);
    for (int i = 0; i < deck->count; i++) seen |= 1 << deck->slots[i];
    CHECK(seen == (1 << ALL_DOTS) - 1, "lesson %d does not deal every slot", lesson);
}

static void test_order(void)
{
    static const int in_order[ALL_DOTS] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    int firsts = 0;
    for (int lesson = 1; lesson <= LESSONS; lesson++) {
        struct Deck deck;
        int is_in_order = 1;
        deck_deal(&deck, &lessons[lesson], lesson);
        check_slots(&deck, lesson);
        for (int i = 0; i < ALL_DOTS; i++) is_in_order &= deck.slots[i] == in_order[i];
        CHECK(is_in_order == (lessons[lesson].kind == SONG), "lesson %d is %sin order", lesson,
              is_in_order ? "" : "not ");
        firsts |= 1 << deck.slots[0];
    }
    CHECK(firsts == (1 << ALL_DOTS) - 1, "some slots never come first");
}

/* The slot comes back after three to five others, or after all that are left. */
static void test_return(void)
{
    int gaps = 0;
    for (uint32_t seed = 1; seed <= SEEDS; seed++)
        for (int question = 0; question < ALL_DOTS; question++) {
            struct Deck before, after;
            deck_deal(&before, &lessons[A_LESSON], seed);
            after = before;
            deck_return(&after, question, seed);
            int place = question + 1, left = ALL_DOTS - 1 - question;
            while (after.slots[place] != before.slots[question]) place++;
            int gap = place - question - 1;
            CHECK(gap <= 5 && gap >= (left < 3 ? left : 3), "a slot returns after %d others",
                  gap);
            CHECK(after.count == ALL_DOTS + 1, "%d questions after a miss", after.count);
            CHECK(!memcmp(before.slots, after.slots, place), "the order before it changes");
            CHECK(!memcmp(&before.slots[place], &after.slots[place + 1], ALL_DOTS - place),
                  "the order behind it changes");
            if (left >= 5) gaps |= 1 << gap;
        }
    CHECK(gaps == (1 << 3 | 1 << 4 | 1 << 5), "the distances %x are used", gaps);
}

static struct Question compose_due(const struct Attempt *attempt)
{
    struct Question question;
    compose(&question, attempt);
    return question;
}

/* A question is heard, and then it is right or missed. */
static void pass(struct Attempt *attempt, const struct Question *question)
{
    attempt_hear(attempt, question->key);
    attempt_pass(attempt, question->last_key);
}

static void miss(struct Attempt *attempt, const struct Question *question)
{
    attempt_hear(attempt, question->key);
    attempt_miss(attempt, question->key);
}

static int has_same_music(const struct Question *a, const struct Question *b)
{
    return a->sound_count == b->sound_count && a->key.tonic == b->key.tonic &&
           !memcmp(a->sounds, b->sounds, a->sound_count * sizeof *a->sounds);
}

/* The answer as distances from the reference, and the ups and downs of its line. */
static uint64_t notes_of(const struct Question *question)
{
    uint64_t notes = question->last_key.is_minor;
    for (int i = 0; i < question->note_count; i++) {
        const struct Note *note = &question->notes[i];
        int is_up = note->match == FROM_LAST && note->pitch > note[-1].pitch;
        notes = notes * (2 * OCTAVE + 1) +
                2 * pitch_class(note->pitch - question->key.tonic) + is_up;
    }
    return notes;
}

static void answer_until(struct Attempt *attempt, int slot, int round)
{
    while (slot_due(attempt) != slot || attempt->round != round) {
        struct Question question = compose_due(attempt);
        pass(attempt, &question);
    }
}

/* Miss the first or the last part of the present question. */
static struct Question miss_until_return(struct Attempt *attempt, int is_last_part)
{
    int slot = slot_due(attempt), parts = rounds_due(attempt);
    answer_until(attempt, slot, is_last_part ? parts - 1 : 0);
    struct Question question = compose_due(attempt);
    miss(attempt, &question);
    answer_until(attempt, slot, 0);
    return compose_due(attempt);
}

/* All parts of the question that is due, or an empty one instead of the second. */
struct Whole {
    struct Question parts[2];
};

static struct Whole whole_due(struct Attempt attempt)
{
    struct Whole whole = {0};
    int count = rounds_due(&attempt);
    for (int i = 0; i < count; i++) {
        whole.parts[i] = compose_due(&attempt);
        pass(&attempt, &whole.parts[i]);
    }
    return whole;
}

/* Only a spaced transposition of one subject keeps the notes. */
static int check_again(int lesson, const struct Question *first, const struct Question *again)
{
    int has_same_notes = notes_of(first) == notes_of(again);
    int moves = lessons[lesson].kind == SUBJECT && lessons[lesson].keys.most && again->task != PLAY_HOME;
    CHECK(first->task == again->task, "lesson %d: another task returns", lesson);
    CHECK(!has_same_music(first, again) || memcmp(&first->band, &again->band, sizeof first->band),
          "lesson %d: a question returns with the same sound", lesson);
    CHECK(!moves || has_same_notes, "lesson %d: other notes return", lesson);
    CHECK(!moves || !is_same_key(first->key, again->key),
          "lesson %d: a question returns in the same key", lesson);
    return has_same_notes;
}

static void test_what_returns(void)
{
    enum { ATTEMPTS = 4 };
    int others = 0, alike = 0;
    for (int lesson = 1; lesson <= LESSONS; lesson++)
        for (uint32_t seed = 1; seed <= ATTEMPTS; seed++) {
            struct Attempt attempt = attempt_start(lesson, seed);
            struct Whole first = whole_due(attempt);
            for (int misses = 1; misses < HEARTS; misses++) {
                miss_until_return(&attempt, misses == 1);
                struct Whole again = whole_due(attempt), once_more = whole_due(attempt);
                CHECK(!memcmp(&again, &once_more, sizeof again), "lesson %d changes a question",
                      lesson);
                CHECK(first.parts[0].parts == again.parts[0].parts ||
                      (lesson <= 6 && first.parts[0].parts == 1 && again.parts[0].parts == 2),
                      "lesson %d changed the number of parts", lesson);
                for (int i = 0; i < first.parts[0].parts; i++) {
                    int is_alike = check_again(lesson, &first.parts[i], &again.parts[i]);
                    int is_other = lessons[lesson].kind != SUBJECT &&
                                   again.parts[i].task != PLAY_HOME;
                    others += is_other;
                    alike += is_other && is_alike;
                }
                first = again;
            }
        }
    CHECK(alike * 10 < others, "%d of %d other questions have the same notes", alike, others);
}

/* Whoever remembers how far home was from the reference gains nothing when the question returns.
 * There are at least three places where home can be. */
static void test_homes_that_return(void)
{
    enum { ATTEMPTS = 100, MOST_ALIKE = 40 };
    for (int lesson = 1; lesson <= LESSONS; lesson++) {
        if (!format_in(&lessons[lesson], 0).asks_home) continue;
        int alike = 0;
        for (uint32_t seed = 1; seed <= ATTEMPTS; seed++) {
            struct Attempt attempt = attempt_start(lesson, seed);
            struct Question question = compose_due(&attempt);
            struct Question again = miss_until_return(&attempt, 0);
            alike += notes_of(&question) == notes_of(&again);
        }
        CHECK(alike <= MOST_ALIKE, "lesson %d: %d homes return in the same place", lesson, alike);
    }
}

/* A slot comes back after three to five others, or sooner if fewer are left. */
static void check_return(const struct Deck *deck, int miss)
{
    int turn = miss + 1, left = deck->count - 2 - miss;
    while (turn < deck->count && deck->slots[turn] != deck->slots[miss]) turn++;
    int others = turn - miss - 1;
    CHECK(turn < deck->count, "question %d does not return", miss);
    CHECK(others <= 5 && (others >= 3 || others >= left - 1), "question %d returns after %d",
          miss, others);
}

/* Two missed questions wait at the same time. */
static void test_two_returns(void)
{
    for (uint32_t seed = 1; seed <= SEEDS; seed++)
        for (int first = 0; first < ALL_DOTS; first++)
            for (int second = first + 1; second <= first + 5 && second < ALL_DOTS; second++) {
                struct Deck deck;
                deck_deal(&deck, &lessons[A_LESSON], seed);
                deck_return(&deck, first, seed);
                if (deck.slots[second] == deck.slots[first]) break;
                deck_return(&deck, second, seed);
                check_return(&deck, first);
                check_return(&deck, second);
            }
}

/* Near the end, memorizing an immediately shown answer must do no better than a new guess.
 * The last question and a second miss of its return both have to draw again. */
static void test_late_returns(void)
{
    for (int gap = 0; gap <= 3; gap++) {
        int alike = 0, twice = 0;
        for (unsigned seed = 1; seed <= SEEDS; seed++) {
            struct Attempt attempt = attempt_start(1, seed);
            while (attempt.passed < ALL_DOTS - 1 - gap) {
                struct Question question = compose_due(&attempt);
                pass(&attempt, &question);
            }
            struct Question first = compose_due(&attempt);
            struct Question again = miss_until_return(&attempt, 0);
            struct Question last = miss_until_return(&attempt, 0);
            alike += notes_of(&first) == notes_of(&again);
            twice += notes_of(&again) == notes_of(&last);
        }
        CHECK(alike > SEEDS / 5 && alike < SEEDS / 2,
              "%d of %d answers match after %d questions", alike, SEEDS, gap);
        CHECK(twice > SEEDS / 5 && twice < SEEDS / 2, "%d second misses match", twice);
    }
}

/* Copy every lit key from the fourth correction. A spaced return used to
 * accept this in every fixed-key subject, whatever the delay. */
static void test_fixed_key_returns(void)
{
    for (int lesson = 1; lesson <= LESSONS; lesson++) {
        if (lessons[lesson].kind != SUBJECT || lessons[lesson].keys.most) continue;
        int copies = 0;
        for (int seed = 7341; seed < 7541; seed++) {
            struct Attempt a = attempt_start(lesson, seed);
            while (a.passed < 3) {
                struct Question q = compose_due(&a);
                pass(&a, &q);
            }
            struct Question first = compose_due(&a);
            struct Attempt previous = a;
            previous.note_plan &= ~FRESH_RETURNS;
            /* The first five- and seven-note saves that repeated the
             * same answer used the original single-call plan. */
            if (counts_calls(saved_plan(&a))) previous.note_plan = SHUFFLED_CONTRASTS;
            struct Question earlier = compose_due(&previous);
            struct Question old = miss_until_return(&previous, 0);
            CHECK(notes_of(&earlier) == notes_of(&old) && old.parts == earlier.parts,
                  "lesson %d changed a return from a saved attempt", lesson);
            struct Question again = miss_until_return(&a, 0);
            struct Answer answer = {0};
            for (int i = 0; i < first.note_count; i++) {
                if (judge(&answer, &again, key_to_show(&first, i, 0), 0) != RIGHT) break;
            }
            copies += is_complete(&answer, &again);
        }
        CHECK(copies < 100, "lesson %d accepted %d copies in 200 returns", lesson, copies);
    }
}

/* After the first four calls neither the length nor the corrected key
 * should identify the answer. Test every possible delay and second call. */
static void test_opening_returns(void)
{
    for (int lesson = 1; lesson <= 6; lesson++) {
        for (int missed = 0; missed < QUIET_OPENING; missed++) {
            int choices[6][2] = {{0}}, copies = 0;
            for (int i = 0; i < SEEDS; i++) {
                struct Attempt a = attempt_start(lesson, 723500 + i);
                while (a.passed < missed) {
                    struct Question q = compose_due(&a);
                    pass(&a, &q);
                }
                struct Question first = compose_due(&a);
                struct Question again = miss_until_return(&a, 0);
                int gap = question_number(&a) - missed - 1;
                CHECK(gap >= 3 && gap <= 5 && first.parts == 1 && again.parts == 2,
                      "lesson %d Q%d gives away its return", lesson, missed + 1);
                if (gap < 3 || gap > 5) continue;
                copies += notes_of(&first) == notes_of(&again);
                struct Whole both = whole_due(a);
                for (int part = 0; part < 2; part++) {
                    const struct Question *call = &both.parts[part];
                    int degree = pitch_class(call->notes[0].pitch - call->key.tonic);
                    choices[gap][part] |= 1 << degree;
                }
            }
            CHECK(copies && 2 * copies < SEEDS, "lesson %d Q%d repeats %d/%d",
                  lesson, missed + 1, copies, SEEDS);
            for (int gap = 3; gap <= 5; gap++) for (int part = 0; part < 2; part++)
                CHECK(count_tones(choices[gap][part]) == 3 + 2 * ((lesson - 1) / 2),
                      "lesson %d Q%d gap %d part %d lost a choice", lesson, missed + 1, gap, part);
        }
    }
}

static void test_wide_pairs(void)
{
    for (int number = 1; number <= LESSONS; number++) {
        if (!strstr(lessons[number].title, "Fifths to Octaves")) continue;
        int sizes = 0;
        for (int seed = 1; seed <= 40; seed++) {
            struct Attempt a = attempt_start(number, seed);
            while (!is_finished(&a)) {
                struct Question pair = compose_due(&a);
                int span = pair.notes[1].pitch - pair.notes[0].pitch;
                if (span < 0) span = -span;
                CHECK(span >= 6 && span <= 12, "lesson %d spans %d semitones", number, span);
                sizes |= 1 << span;
                pass(&a, &pair);
            }
        }
        CHECK((sizes & 0x1f80) == 0x1f80, "missing wide intervals in %d", number);
    }
}

static void test_pair_starts(int lesson)
{
    int counts = 0, coverage = 0, up = 0, down = 0;
    int destinations[PITCHES][2] = {0};
    for (unsigned seed = 1; seed <= SEEDS; seed++) {
        struct Attempt attempt = attempt_start(lesson, seed);
        int starts = 0, upward = 0;
        for (int i = 0; i < ALL_DOTS; i++) {
            struct Question pair = compose_due(&attempt);
            int first = pair.notes[0].pitch, second = pair.notes[1].pitch;
            int tone = one_tone(first);
            destinations[first][second > first] |= one_tone(second);
            starts |= tone;
            if (second > first) up |= tone;
            else down |= tone;
            upward += second > first;
            pass(&attempt, &pair);
        }
        coverage += count_tones(starts);
        counts |= 1 << upward;
    }
    CHECK(coverage >= 6 * SEEDS, "fewer than six different starts on average");
    CHECK(count_tones(up & down) == STEPS_PER_OCTAVE, "a degree lacks a direction");
    CHECK(count_tones(counts) >= 6, "the last direction follows from the previous ones");
    /* Even given the exact first pitch and the direction, the second,
     * third and fourth must all occur. Check each register separately. */
    for (int pitch = 0; pitch < PITCHES; pitch++) {
        if (!destinations[pitch][0] && !destinations[pitch][1]) continue;
        for (int rising = 0; rising < 2; rising++) {
            int choices = count_tones(destinations[pitch][rising]);
            CHECK(choices == 3, "lesson %d from %d going %s only %d intervals occur",
                  lesson, pitch, rising ? "up" : "down", choices);
        }
    }
}

/* Questions with one note. */

/* One bit for every semitone above home. */
enum {
    TRIAD_ONLY = 1 << 0 | 1 << 4 | 1 << 7,
    FIRST_FIVE = TRIAD_ONLY | 1 << 2 | 1 << 5,
    MAJOR_SCALE = FIRST_FIVE | 1 << 9 | 1 << 11,
    MINOR_SCALE = 1 << 0 | 1 << 2 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 8 | 1 << 10,
    NEIGHBORS = 1 << 2 | 1 << 3 | 1 << 4 | 1 << 5 | 1 << 6 | 1 << 7 | 1 << 9 | 1 << 10 | 1 << 11,
    EVERY_NOTE = (1 << OCTAVE) - 1
};

/* On a clean run, always guess the least frequent answer, breaking ties
 * in the order Do, Mi, Sol. A fixed quota would give the last one away. */
static void test_opening_notes(int lesson)
{
    enum { STARTS = 5000, CALLS = 2 * ALL_DOTS - QUIET_OPENING };
    int hits[CALLS] = {0}, early = 0, twice = 0;
    int pairs[3][3] = {0};
    int total[3] = {0}, upper[3] = {0};
    for (unsigned seed = 800001; seed <= 800000 + STARTS; seed++) {
        struct Attempt attempt = attempt_start(lesson, seed);
        int seen[3] = {0}, last = 0;
        for (int i = 0; i < CALLS; i++) {
            int guess = 0;
            for (int j = 1; j < 3; j++)
                if (seen[j] < seen[guess]) guess = j;
            struct Question q = compose_due(&attempt);
            CHECK(q.parts == 1 + (i >= QUIET_OPENING) && !q.is_second_part,
                  "lesson %d, call %d must be a separate note", lesson, i + 1);
            int pitch = pitch_class(q.notes[0].pitch);
            CHECK(q.note_count == 1 && (TRIAD_ONLY & (1 << pitch)), "outside the opening triad");
            int note = pitch == 0 ? 0 : pitch == 4 ? 1 : 2;
            if (attempt.round) pairs[last][note]++;
            last = note;
            int shift = q.notes[0].pitch - pitch - reference_pitch(&q);
            CHECK(!shift || shift == OCTAVE, "lesson %d, register offset %d", lesson, shift);
            total[note]++;
            upper[note] += shift == OCTAVE;
            for (int j = 0; j < q.sound_count; j++)
                if (q.voice == BASS && q.sounds[j].voice != BASS)
                    CHECK(q.sounds[j].pitch > HIGHEST_KEY - OCTAVE,
                          "the upper line crosses the bass register at %d", q.sounds[j].pitch);
            hits[i] += guess == note;
            seen[note]++;
            if (i == 7) early += seen[0] && seen[1] && seen[2];
            pass(&attempt, &q);
        }
        CHECK(is_finished(&attempt), "lesson %d did not yield twelve dots", lesson);
        twice += seen[0] >= 2 && seen[1] >= 2 && seen[2] >= 2;
    }
    for (int i = 0; i < CALLS; i++)
        CHECK(100 * hits[i] < 45 * STARTS, "lesson %d, count predicts %d of %d at %d",
              lesson, hits[i], STARTS, i + 1);
    for (int i = 0; i < 3; i++) {
        int count = pairs[i][0] + pairs[i][1] + pairs[i][2];
        for (int j = 0; j < 3; j++)
            CHECK(10 * pairs[i][j] > 3 * count && 10 * pairs[i][j] < 4 * count,
                  "lesson %d, second call %d after %d in %d of %d", lesson, j, i, pairs[i][j], count);
    }
    CHECK(10 * early >= 9 * STARTS && 10 * twice >= 9 * STARTS,
          "lesson %d, all by eight in %d, twice in %d of %d", lesson, early, twice, STARTS);
    for (int j = 0; j < 3; j++)
        CHECK(100 * upper[j] > 23 * total[j] && 100 * upper[j] < 27 * total[j],
              "lesson %d, choice %d in the upper register %d of %d times",
              lesson, j, upper[j], total[j]);
}

/* Each new contrast must occur in matching registers in both calls.
 * In the full scale only Sol, La and Ti change octave between windows. */
static void test_scale_registers(enum NotePlan earlier)
{
    for (int lesson = earlier ? 5 : 3; lesson <= 6; lesson++) {
        int five = lesson <= 4;
        int total[2][OCTAVE] = {0}, shifted[2][OCTAVE] = {0};
        for (unsigned seed = 6100001; seed <= 6102000; seed++) {
            struct Attempt attempt = attempt_start(lesson, seed);
            if (earlier) attempt.note_plan = FRESH_RETURNS | COMPARE_MISSES | earlier;
            while (!is_finished(&attempt)) {
                struct Question q = compose_due(&attempt);
                int distance = q.notes[0].pitch - reference_pitch(&q);
                int degree = pitch_class(distance);
                int other = five ? OCTAVE : degree >= PERFECT_FIFTH ? -OCTAVE : 0;
                int shift = distance - degree;
                CHECK(!shift || shift == other, "lesson %d, degree %d, shift %d", lesson, degree, shift);
                total[attempt.round][degree]++;
                shifted[attempt.round][degree] += shift != 0;
                int top = reference_pitch(&q) + (five ? OCTAVE + PERFECT_FIFTH : OCTAVE - 1);
                for (int i = 0; i < q.sound_count; i++)
                    if (q.voice == BASS && q.sounds[i].voice != BASS)
                        CHECK(q.sounds[i].pitch > top, "lesson %d, pitch %d overlaps the bass range",
                              lesson, q.sounds[i].pitch);
                pass(&attempt, &q);
            }
        }
        for (int part = 0; part < 2; part++)
            for (int degree = five ? 0 : PERFECT_FIFTH; degree < OCTAVE; degree++) {
                if (!has_tone(five ? FIRST_FIVE : MAJOR_SCALE, degree)) continue;
                int percent = five ? 25 : 50;
                if (!five && degree > PERFECT_FIFTH && earlier != SEVEN_WITH_NEIGHBORS)
                    percent = earlier == BOTH_REGISTERS ? 36 : 20;
                int n = total[part][degree], count = shifted[part][degree];
                CHECK(100 * count > (percent - 6) * n && 100 * count < (percent + 6) * n,
                      "lesson %d, call %d, degree %d shifted %d/%d", lesson, part + 1, degree, count, n);
            }
    }
}

/* A first-part mistake must leave the follow-up draw available. A
 * second-part mistake must advance it, including after a prior miss. */
static void test_heard_calls(void)
{
    for (int lesson = 3; lesson <= 6; lesson++)
        for (int first = 0; first < ALL_DOTS; first++)
            for (int second = first + 1; second <= ALL_DOTS; second++)
                for (int parts = 0; parts < 4; parts++) {
                    struct Attempt a = attempt_start(lesson, 123400 + 16 * first + second);
                    int calls[2] = {0};
                    while (!is_finished(&a)) {
                        int question = question_number(&a), part = a.round;
                        CHECK(call_number(&a) == calls[part], "lesson %d Q%d part %d lost a draw",
                              lesson, question + 1, part + 1);
                        calls[part]++;
                        struct Question q = compose_due(&a);
                        int late = question == first ? parts & 1 : parts >> 1;
                        if ((question == first || question == second) &&
                            (q.parts == 1 || part == late)) miss(&a, &q);
                        else pass(&a, &q);
                    }
                    CHECK(calls[0] == ALL_DOTS + 2 && calls[1] >= ALL_DOTS - QUIET_OPENING,
                          "lesson %d lost a call after two mistakes", lesson);
                }
}

/* What each lesson has to ask for. */
static uint16_t expected_notes(const char *title)
{
    static const struct {
        char title[24];
        uint16_t notes;
    } lists[] = {
        {"Scale Degrees #1", TRIAD_ONLY}, {"Low Notes #1", TRIAD_ONLY},
        {"Scale Degrees #2", FIRST_FIVE},  {"Low Notes #2", FIRST_FIVE},
        {"Scale Degrees #3", MAJOR_SCALE}, {"Low Notes #3", MAJOR_SCALE},
        {"Scale Degrees #4", MAJOR_SCALE}, {"Scale Degrees #5", MAJOR_SCALE},
        {"Scale Degrees #6", MAJOR_SCALE}, {"Scale Degrees #7", MAJOR_SCALE},
        {"Scale Degrees #8", MAJOR_SCALE}, {"Bass Notes #1", MAJOR_SCALE},
        {"Minor Scale #1", MINOR_SCALE},   {"Minor Scale #2", MINOR_SCALE},
        {"Minor Scale #3", MINOR_SCALE},   {"Chromatic Notes #1", NEIGHBORS},
        {"Chromatic Notes #2", NEIGHBORS}, {"Lowered Degrees #1", EVERY_NOTE},
        {"Lowered Degrees #2", EVERY_NOTE},
    };
    for (int i = 0; i < (int)(sizeof lists / sizeof *lists); i++)
        if (!strcmp(lists[i].title, title)) return lists[i].notes;
    CHECK(0, "%s asks for one note, and nobody says which ones", title);
    return 0;
}

static int asks_note_of_line(const struct Lesson *lesson)
{
    if (lesson->kind != SUBJECT) return 0;
    struct Format format = format_in(lesson, 0);
    int has_line = subject_in(lesson, 0)->line != NULL;
    return format.melody + format.bass == 1 && has_line && !format.asks_home;
}

/* Familiar notes immediately below and above the new ones, in semitones from Do.
 * For the two consecutive notes La and Ti, test the neighbors of the pair. */
struct Contrast {
    uint16_t added, below, above;
};

static struct Contrast contrast_in(int lesson)
{
    switch (lesson) {
    case 3: case 4: return (struct Contrast){FIRST_FIVE ^ TRIAD_ONLY, 1 << 0 | 1 << 4,
                                            1 << 4 | 1 << 7};
    case 5: case 6: return (struct Contrast){MAJOR_SCALE ^ FIRST_FIVE, 1 << 7, 1 << 0};
    case 70: case 79: return (struct Contrast){NEIGHBORS & ~MAJOR_SCALE,
        1 << 2 | 1 << 5 | 1 << 9, 1 << 4 | 1 << 7 | 1 << 11};
    case 73: case 82: return (struct Contrast){1 << 1 | 1 << 8, 1 << 0 | 1 << 7, 1 << 2 | 1 << 9};
    default: return (struct Contrast){0};
    }
}

/* A learner always confuses the notes of one set, even on their return. */
static int passes_missing(struct Attempt attempt, uint16_t unknown, int position)
{
    while (!is_finished(&attempt) && !is_failed(&attempt)) {
        struct Question q = compose_due(&attempt);
        struct Answer answer = {0};
        for (int i = 0; i < q.note_count; i++) {
            int pitch = q.notes[i].pitch;
            int degree = pitch - q.key.tonic;
            int missed = unknown ? has_tone(unknown, degree) : !is_in_scale(degree, key_scale(q.key));
            int wrong = (position == NONE || i == position) && missed;
            if (is_mistake(judge(&answer, &q, pitch + wrong, 0))) break;
        }
        if (is_complete(&answer, &q)) pass(&attempt, &q);
        else miss(&attempt, &q);
    }
    return is_finished(&attempt);
}

static int passes_without(int lesson, uint32_t seed, uint16_t unknown)
{
    return passes_missing(attempt_start(lesson, seed), unknown, NONE);
}

/* A high frequency of new degrees must not reward playing them in place of
 * the old ones. Test the two directions separately, including black keys. */
static void test_contrast(int lesson, struct Contrast contrast)
{
    enum { RUNS = 3000 };
    /* Two late misses on just one pitch can both come back as other
     * pitches. Missing all the new degrees would hide that problem. */
    for (int n = 0; n < OCTAVE; n++) {
        uint16_t tested = contrast.added;
        if (lessons[lesson].subjects[0] == CHROMATIC_NOTES ||
            counts_calls(subject_in(&lessons[lesson], 0)->note_plan))
            tested |= contrast.below | contrast.above;
        if (!has_tone(tested, n)) continue;
        int passed = 0;
        for (int seed = 1; seed <= RUNS; seed++)
            passed += passes_without(lesson, seed, one_tone(n));
        CHECK(passed < RUNS / 50, "lesson %d passed %d times without degree %d", lesson, passed, n);
    }
    int missed = 0, both = 0, above = 0, below = 0;
    for (int seed = 1; seed <= RUNS; seed++) {
        missed += passes_without(lesson, seed, contrast.added);
        both += passes_without(lesson, seed, contrast.below | contrast.above);
        if (count_tones(contrast.above) >= 2)
            above += passes_without(lesson, seed, contrast.above);
        if (count_tones(contrast.below) >= 2)
            below += passes_without(lesson, seed, contrast.below);
    }
    CHECK(missed < RUNS / 50, "lesson %d passed %d times without the new notes", lesson, missed);
    CHECK(both < RUNS / 50, "lesson %d passed %d times without either side", lesson, both);
    CHECK(above < RUNS / 10 && below < RUNS / 10,
          "lesson %d passed %d or %d times without the neighbors", lesson, above, below);
}

/* Count across attempts. Within one attempt no fixed minimum can be promised. */
static void test_single_notes(void)
{
    for (int lesson = 1; lesson <= LESSONS; lesson++) {
        int earlier = lessons[lesson].subjects[0] == CHROMATIC_NOTES;
        if (!earlier && !asks_note_of_line(&lessons[lesson])) continue;
        uint16_t expected = expected_notes(lessons[lesson].title);
        struct Contrast contrast = contrast_in(lesson);
        uint16_t neighbors = contrast.above | contrast.below;
        int totals[OCTAVE] = {0}, after_two[OCTAVE] = {0}, coverage = 0, incomplete = 0;
        int guesses[ALL_DOTS] = {0}, hits[ALL_DOTS] = {0};
        int notes = count_tones(expected);
        int runs = contrast.added ? 8 * SEEDS : SEEDS;
        for (int seed = 1; seed <= runs; seed++) {
            struct Attempt attempt = attempt_start(lesson, seed);
            /* Keep testing unfinished single-note attempts from the preceding page. */
            if (earlier) attempt.note_plan = EARLY_CONTRASTS;
            int asked[OCTAVE] = {0}, heard = 0;
            for (int i = 0; i < ALL_DOTS; i++) {
                struct Question question = compose_due(&attempt);
                CHECK(question.note_count == 1, "lesson %d lost its single note", lesson);
                int pc = pitch_class(question.notes[0].pitch - question.key.tonic);
                CHECK(has_tone(expected, pc), "lesson %d has unexpected degree %d", lesson, pc);
                if (i == ALL_DOTS - 1)
                    for (int n = 0; n < OCTAVE; n++)
                        if (asked[n] == 2) after_two[n] |= one_tone(pc);
                /* Guess the last missing new pitch without listening. */
                int missing = contrast.added & ~heard;
                if (count_tones(missing) == 1) {
                    guesses[i]++;
                    hits[i] += has_tone(missing, pc);
                }
                heard |= one_tone(pc);
                asked[pc]++;
                totals[pc]++;
                pass(&attempt, &question);
                /* This comparison tracks the first call of every dot. */
                while (attempt.round) {
                    struct Question next = compose_due(&attempt);
                    pass(&attempt, &next);
                }
            }
            incomplete += (heard & contrast.added) != contrast.added;
            coverage += count_tones(heard);
        }
        for (int i = 0; i < ALL_DOTS; i++)
            if (guesses[i] >= 100)
                CHECK(4 * hits[i] < 3 * guesses[i],
                      "lesson %d Q%d: counting gives %d of %d answers",
                      lesson, i + 1, hits[i], guesses[i]);
        int planned = count_tones(contrast.added) + ALL_DOTS / 2;
        int breadth = contrast.added && planned < notes ? planned : notes;
        CHECK(coverage * 4 >= breadth * 3 * runs, "poor coverage in lesson %d", lesson);
        CHECK(incomplete < runs / 50, "lesson %d omitted a new pitch %d times", lesson, incomplete);
        for (int n = 0; n < OCTAVE; n++) {
            if (!has_tone(expected, n)) continue;
            int mean = runs * ALL_DOTS / notes;
            if (contrast.added) {
                /* Half the positions for new notes, one for each neighbor.
                 * Spare positions always draw from the whole set. */
                int added = count_tones(contrast.added);
                int spare = ALL_DOTS / 2 - count_tones(neighbors);
                int fresh = !!has_tone(contrast.added, n);
                int fixed = fresh ? ALL_DOTS / 2 / added : !!has_tone(neighbors, n);
                double redraw = 1.0 / ALL_DOTS;
                double free_draws = spare + (ALL_DOTS - spare) * redraw;
                double planned_hits = fixed * (1 - redraw);
                /* In the chromatic contrast, one opportunity per new
                 * degree is replaced only once in 144. */
                if (added == 3) {
                    double difference = redraw - redraw * redraw;
                    free_draws -= added * difference;
                    planned_hits += fresh * difference;
                }
                mean = (int)(runs * (planned_hits + free_draws / notes) + 0.5);
            }
            /* Six of the nine shuffled comparisons fall on the first
             * call. A neighbor occurs three times in the full set. */
            if (lesson >= 3 && lesson <= 6) {
                double positions = has_tone(contrast.added, n) ? 3 :
                                   has_tone(neighbors, n) ? 2 : 2.0 / 3;
                mean = (int)(runs * positions + 0.5);
            }
            CHECK(totals[n] >= mean * 4 / 5 && totals[n] <= mean * 6 / 5,
                  "lesson %d degree %d given %d times, expected about %d", lesson, n, totals[n], mean);
            if (expected == TRIAD_ONLY || has_tone(contrast.added, n))
                CHECK(after_two[n] == expected, "counting predicts the last note in %d", lesson);
        }
        if (contrast.added) test_contrast(lesson, contrast);
    }
}

static int available_keys(struct KeyRange range)
{
    enum { MOST = 6 };
    int count = 0;
    for (int fifths = range.least; fifths <= range.most; fifths++)
        count += fifths % MOST ? 2 : 1;
    return count;
}

/* A player must hear the inflection at the start, in the middle and at the end.
 * Test the actual deal, including the two familiar pitches around each new one. */
static void test_chromatic_lines(int lesson)
{
    enum { RUNS = 8 * SEEDS };
    uint16_t seen[4] = {0}, keys[OCTAVE] = {0};
    int omitted[OCTAVE] = {0}, moves = 0;
    for (int seed = 1; seed <= RUNS; seed++) {
        struct Attempt attempt = attempt_start(lesson, seed);
        uint16_t heard = 0;
        for (int i = 0; i < ALL_DOTS; i++) {
            struct Question q = compose_due(&attempt);
            CHECK(q.note_count == 4 && q.parts == 1, "%d: expected one four-note line", lesson);
            for (int j = 0; j < 4; j++) {
                int pitch = q.notes[j].pitch;
                int degree = pitch_class(pitch - q.key.tonic);
                keys[degree] |= one_tone(q.key.tonic);
                heard |= one_tone(degree);
                seen[j] |= one_tone(degree);
                if (j) {
                    int step = pitch - q.notes[j - 1].pitch;
                    CHECK(distance(step, 0) <= 4 && q.notes[j].match == FROM_LAST,
                          "%d: step of %d semitones", lesson, step);
                    if (distance(step, 0) <= 4) moves |= 1 << (step + 4);
                }
            }
            pass(&attempt, &q);
        }
        for (int n = 0; n < OCTAVE; n++) omitted[n] += !has_tone(heard, n);
    }
    for (int j = 0; j < 4; j++)
        CHECK(seen[j] == NEIGHBORS, "%d: unexpected choices at attack %d", lesson, j + 1);
    CHECK(moves == 511, "%d: missing direction, distance or repetition", lesson);
    for (int n = 0; n < OCTAVE; n++) {
        if (!has_tone(NEIGHBORS, n)) continue;
        CHECK(omitted[n] < RUNS / 50, "%d: degree %d missing %d times", lesson, n, omitted[n]);
        CHECK(count_tones(keys[n]) == available_keys(lessons[lesson].keys),
              "%d: keys for degree %d", lesson, n);
    }
}

/* Check what reaches the keyboard after harmony, range and free draws.
 * In the old plan even a perfect attempt could contain no alteration. */
static void test_chromatic_neighbors(int lesson, enum NotePlan notes)
{
    enum { RUNS = 5000 };
    const uint16_t altered = (1 << 3) | (1 << 6) | (1 << 10);
    int old_pair = notes == MIXED_NEIGHBORS;
    const int last = old_pair ? 1 : notes == SHARED_SCALE_TONE ? 2 : 3;
    uint16_t at[2] = {0};
    int omitted[OCTAVE] = {0}, shortcuts = 0, missed_end[2] = {0}, combinations = 0;
    for (int seed = 1; seed <= RUNS; seed++) {
        struct Attempt start = attempt_start(lesson, seed);
        start.note_plan = notes;
        struct Attempt attempt = start;
        uint16_t heard = 0;
        for (int n = 0; n < ALL_DOTS; n++) {
            struct Question q = compose_due(&attempt);
            CHECK(q.note_count == last + 1 && q.parts == 1, "%d: wrong line length", lesson);
            int changes = 0;
            for (int i = 0; i < 2; i++) {
                int degree = pitch_class(q.notes[i * last].pitch - q.key.tonic);
                changes |= has_tone(altered, degree) << i;
                at[i] |= one_tone(degree);
            }
            for (int i = 0; i <= last; i++) heard |= one_tone(q.notes[i].pitch - q.key.tonic);
            combinations |= 1 << changes;
            if (old_pair) CHECK(changes != 3, "%d: no scale tone for comparison", lesson);
            else if (notes == SHARED_SCALE_TONE)
                CHECK(has_tone(MAJOR_SCALE, q.notes[1].pitch - q.key.tonic),
                      "%d: the middle note left the scale", lesson);
            pass(&attempt, &q);
        }
        CHECK(heard & altered, "%d: seed %d asks only for natural notes", lesson, seed);
        for (int i = 0; i < OCTAVE; i++) omitted[i] += !has_tone(heard, i);
        shortcuts += passes_missing(start, altered, NONE);
        for (int i = 0; i < 2; i++)
            missed_end[i] += passes_missing(start, altered, i * last);
    }
    CHECK(combinations == (old_pair ? 7 : 15), "%d: missing combination of ends", lesson);
    for (int i = 0; i < 2; i++) {
        CHECK((at[i] & altered) == altered, "%d: missing inflection at %d", lesson, i);
        CHECK(missed_end[i] < RUNS / 50, "%d: passed %d times missing alterations at %d",
              lesson, missed_end[i], i);
    }
    for (int i = 0; i < OCTAVE; i++)
        if (has_tone(altered, i))
            CHECK(omitted[i] < RUNS / 50, "%d: degree %d absent %d times", lesson, i, omitted[i]);
    if (notes == CHANGING_CHORDS) {
        for (int i = 1; i < last; i++) {
            int missed = 0;
            for (int seed = 1; seed <= RUNS; seed++)
                missed += passes_missing(attempt_start(lesson, seed), altered, i);
            CHECK(missed < RUNS / 50, "%d: missed %d, passed %d times", lesson, i, missed);
        }
    }
    CHECK(!shortcuts, "%d: passed %d times without the changed notes", lesson, shortcuts);
}

/* The altered pitch must actually reach the learner. Use the scale of
 * each question, since a later pair can be in either mode. */
static void test_outside_notes(int lesson)
{
    enum { RUNS = 5000 };
    int seventh = lessons[lesson].subjects[0] == MINOR_LEADING_TONE;
    int counts = 0, missed[2] = {0}, passed = 0;
    for (int seed = 1; seed <= RUNS; seed++) {
        struct Attempt start = attempt_start(lesson, seed), attempt = start;
        int outside[2] = {0};
        uint16_t degrees[2] = {0};
        for (int n = 0; n < ALL_DOTS; n++) {
            struct Question q = compose_due(&attempt);
            CHECK(q.note_count == 2 + seventh, "lesson %d has %d notes", lesson, q.note_count);
            if (seventh)
                CHECK(q.key.is_minor && has_tone(MINOR_SCALE, q.notes[1].pitch - q.key.tonic),
                      "lesson %d lost its natural minor comparison", lesson);
            for (int end = 0; end < 2; end++) {
                int degree = q.notes[end * (1 + seventh)].pitch - q.key.tonic;
                outside[end] += !is_in_scale(degree, key_scale(q.key));
                degrees[end] |= one_tone(degree);
            }
            pass(&attempt, &q);
        }
        for (int end = 0; end < 2; end++) {
            CHECK(outside[end] >= 2, "%d seed %d lacks alterations at end %d", lesson, seed, end);
            if (seventh)
                CHECK(has_tone(degrees[end], MINOR_SEVENTH) && has_tone(degrees[end], MAJOR_SEVENTH),
                      "%d seed %d lacks the seventh at end %d", lesson, seed, end);
            missed[end] += passes_missing(start, 0, end * (1 + seventh));
        }
        counts |= 1 << (outside[0] + outside[1]);
        passed += passes_missing(start, 0, NONE);
    }
    CHECK(counts & (counts - 1), "%d has a fixed quota", lesson);
    CHECK(!passed && missed[0] < RUNS / 50 && missed[1] < RUNS / 50,
          "%d passes missing altered notes, %d either, %d first, %d last",
          lesson, passed, missed[0], missed[1]);
}

/* Count actual opportunities to hear the degree, independently of
 * where the exercise put it or what the accompaniment played. */
static void test_inflected_lines(void)
{
    for (int number = 1; number <= LESSONS; number++) {
        const struct Lesson *lesson = &lessons[number];
        if (lesson->kind != SUBJECT) continue;
        int name = lesson->subjects[0];
        if (!has_inflected_lines(subjects[name].note_plan)) continue;
        int same_extra_sixths = 0;
        for (int seed = 1; seed <= SEEDS; seed++) {
            struct Attempt attempt = attempt_start(number, seed);
            int outside = 0, sixth = 0, seventh = 0, natural = 0, pairs = 0;
            for (int n = 0; n < QUESTIONS; n++) {
                struct Question q = compose_due(&attempt);
                int heard = 0, lower = 0, has_seventh = 0;
                for (int i = 0; i < q.note_count; i++) {
                    int d = pitch_class(q.notes[i].pitch - q.key.tonic);
                    lower |= d == MAJOR_SIXTH - 1;
                    has_seventh |= d == MINOR_SEVENTH || d == MAJOR_SEVENTH;
                    if (!is_in_scale(d, key_scale(q.key))) heard |= one_tone(d);
                }
                outside += !!heard;
                natural += lower;
                pairs += has_seventh && (lower || has_tone(heard, MAJOR_SIXTH));
                sixth += has_tone(heard, MAJOR_SIXTH);
                seventh += has_tone(heard, MAJOR_SEVENTH);
                pass(&attempt, &q);
            }
            CHECK(outside >= QUESTIONS / 3, "%d seed %d has only %d alterations", number, seed, outside);
            if (name == MINOR_SCALE_FORMS) {
                CHECK(natural >= QUESTIONS / 3, "%d seed %d missed the natural sixth", number, seed);
                CHECK(pairs >= 2 * QUESTIONS / 3, "%d seed %d missed comparisons", number, seed);
                same_extra_sixths += pairs == QUESTIONS &&
                                     (natural == QUESTIONS / 3 || sixth == QUESTIONS / 3);
            }
            if (name == MINOR_SCALE_FORMS || name == MINOR_MELODY || name == MINOR_PHRASES)
                CHECK(sixth >= QUESTIONS / 3, "%d seed %d missed the raised sixth", number, seed);
            if (name == MINOR_MELODY || name == MINOR_PHRASES)
                CHECK(seventh >= QUESTIONS / 3, "%d seed %d missed the leading tone", number, seed);
        }
        /* Even if every open slot compared a sixth with a seventh,
         * four independent fair choices would agree one time in eight. */
        CHECK(same_extra_sixths < SEEDS / 8, "%d: %d identical sets of free comparisons",
              number, same_extra_sixths);
    }
}

/* The degree of the scale that carries this triad, or NONE. */
static int root_of_triad(uint16_t tones)
{
    static const int8_t scale[] = {0, 2, 4, 5, 7, 9, 11, 12, 14, 16, 17};
    for (int i = 0; i < STEPS_PER_OCTAVE; i++) {
        uint16_t triad = 0;
        for (int j = 0; j < 3; j++) triad |= one_tone(scale[i + 2 * j]);
        if (triad == tones) return i;
    }
    return NONE;
}

/* Above the bass sounds a triad of the key. Every chord comes in every attempt. Three chords have
 * room for each of their three basses, and seven have it in the long run. */
static void test_basses_of_chords(const char *title, uint16_t expected_roots)
{
    enum { ATTEMPTS = 40, POSITIONS = 3 };
    int lesson = number_of(title), chords = __builtin_popcount(expected_roots);
    uint8_t ever[STEPS_PER_OCTAVE] = {0};
    int coverage = 0;
    for (uint32_t seed = 1; seed <= ATTEMPTS; seed++) {
        struct Attempt attempt = attempt_start(lesson, seed);
        uint8_t basses[STEPS_PER_OCTAVE] = {0};
        for (int i = 0; i < ALL_DOTS; i++) {
            struct Question question = compose_due(&attempt);
            uint16_t tones = 0;
            for (int j = 0; j < question.sound_count; j++) {
                const struct Sound *sound = &question.sounds[j];
                if (sound->voice != CHORDS) continue;
                tones |= one_tone(sound->pitch - question.key.tonic);
            }
            int root = root_of_triad(tones);
            CHECK(root != NONE && expected_roots >> root & 1, "%s plays the chord %x", title,
                  tones);
            if (root == NONE) return;
            static const int8_t scale[] = {0, 2, 4, 5, 7, 9, 11};
            int bass = pitch_class(question.notes[0].pitch - question.key.tonic);
            for (int j = 0; j < POSITIONS; j++)
                basses[root] |= (scale[(root + 2 * j) % STEPS_PER_OCTAVE] == bass) << j;
            pass(&attempt, &question);
        }
        for (int root = 0; root < STEPS_PER_OCTAVE; root++) {
            coverage += __builtin_popcount(basses[root]);
            ever[root] |= basses[root];
        }
    }
    int possible = chords * POSITIONS < ALL_DOTS ? chords * POSITIONS : ALL_DOTS;
    CHECK(coverage * 3 >= 2 * possible * ATTEMPTS, "%s repeats too few inversions", title);
    for (int root = 0; root < STEPS_PER_OCTAVE; root++)
        CHECK(!(expected_roots >> root & 1) || ever[root] == (1 << POSITIONS) - 1,
              "%s never has some basses of chord %d", title, root + 1);
}

/* Keys, slash chords and examples. */

/* As many keys as an attempt has room for. */
static void test_keys(void)
{
    enum { ATTEMPTS = 5 };
    for (int lesson = 1; lesson <= LESSONS; lesson++) {
        struct KeyRange range = lessons[lesson].keys;
        if (lessons[lesson].kind != SUBJECT || format_in(&lessons[lesson], 0).asks_home) continue;
        int available = available_keys(range);
        for (uint32_t seed = 1; seed <= ATTEMPTS; seed++) {
            struct Attempt attempt = attempt_start(lesson, seed);
            uint16_t majors = 0;
            while (attempt.passed < ALL_DOTS) {
                struct Question question = compose_due(&attempt);
                majors |= one_tone(question.key.tonic + (question.key.is_minor ? 3 : 0));
                pass(&attempt, &question);
            }
            int count = __builtin_popcount(majors);
            CHECK(count == available, "lesson %d has %d of %d keys", lesson, count, available);
        }
    }
}

static int lowest_at(const struct Question *question, int at)
{
    int lowest = INT8_MAX;
    for (int i = 0; i < question->sound_count; i++) {
        const struct Sound *sound = &question->sounds[i];
        if (sound->at == at && sound->pitch < lowest) lowest = sound->pitch;
    }
    return lowest;
}

static int has_held_bass(const struct Question *question)
{
    int last = question->note_count - 1;
    return lowest_at(question, question->notes[0].at) ==
           lowest_at(question, question->notes[last].at);
}

/* The basses of the chords to play, from the last one backwards. */
static int bass_from_end(const struct Question *question, int chords_after)
{
    int bass = question->note_count - 1;
    while (question->notes[bass].match == TOGETHER || chords_after-- > 0) bass--;
    return question->notes[bass].pitch;
}

static int comes_home(const struct Question *question)
{
    return !pitch_class(bass_from_end(question, 0) - question->key.tonic);
}

static int has_substitute(const struct Question *question)
{
    return pitch_class(bass_from_end(question, 1) - bass_from_end(question, 0)) == 1;
}

static int count_in_attempt(const char *title, uint32_t seed,
                            int (*belongs)(const struct Question *))
{
    struct Attempt attempt = attempt_start(number_of(title), seed);
    int count = 0;
    while (attempt.passed < ALL_DOTS) {
        struct Question question = compose_due(&attempt);
        count += belongs(&question);
        pass(&attempt, &question);
    }
    return count;
}

/* What a lesson contrasts comes equally often in every attempt, */
static void test_halves(const char *title, int (*belongs)(const struct Question *))
{
    enum { ATTEMPTS = 40 };
    for (uint32_t seed = 1; seed <= ATTEMPTS; seed++) {
        int count = count_in_attempt(title, seed, belongs);
        CHECK(count == ALL_DOTS / 2, "%s: %d of one half", title, count);
    }
}

/* or at least in the long run. */
static void test_balance(const char *title, int (*belongs)(const struct Question *))
{
    enum { ATTEMPTS = 40, ALL = ATTEMPTS * ALL_DOTS };
    int count = 0;
    for (uint32_t seed = 1; seed <= ATTEMPTS; seed++)
        count += count_in_attempt(title, seed, belongs);
    CHECK(count > ALL * 2 / 5 && count < ALL * 3 / 5, "%s: %d of %d", title, count, ALL);
}

/* Neither the octave nor the pitch of a single bass is always the same for one degree. */
static void test_registers_of_basses(const char *title)
{
    enum { ATTEMPTS = 40 };
    int8_t lowest[OCTAVE] = {0}, highest[OCTAVE] = {0};
    for (uint32_t seed = 1; seed <= ATTEMPTS; seed++) {
        struct Attempt attempt = attempt_start(number_of(title), seed);
        while (attempt.passed < ALL_DOTS) {
            struct Question question = compose_due(&attempt);
            int pitch = question.notes[0].pitch, degree = pitch_class(pitch);
            if (!lowest[degree] || pitch < lowest[degree]) lowest[degree] = pitch;
            if (pitch > highest[degree]) highest[degree] = pitch;
            pass(&attempt, &question);
        }
    }
    for (int i = 0; i < OCTAVE; i++)
        CHECK(!lowest[i] || lowest[i] < highest[i], "%s: %d has one octave only", title, i);
}

/* Tonic light alone cannot answer a mixed dictation or a modulation. */
static void test_first_chords(const char *title)
{
    int begun[2][OCTAVE] = {{0}}, total[2] = {0};
    for (uint32_t seed = 1; seed <= 40; seed++) {
        struct Attempt attempt = attempt_start(number_of(title), seed);
        while (attempt.passed < ALL_DOTS) {
            struct Question question = compose_due(&attempt);
            if (question.task == PLAY_CHORDS) {
                int minor = question.key.is_minor;
                begun[minor][pitch_class(question.notes[0].pitch - question.key.tonic)]++;
                total[minor]++;
            }
            pass(&attempt, &question);
        }
    }
    for (int minor = 0; minor <= 1; minor++) {
        int different = 0;
        for (int n = 0; n < OCTAVE; n++) {
            different += begun[minor][n] > 0;
            CHECK(2 * begun[minor][n] <= total[minor], "%s overuses bass %d", title, n);
        }
        CHECK(different >= 3, "%s offers only %d opening basses", title, different);
    }
}

/* The relative key stands in where a phrase needs the other mode. */
static struct Key key_for(const struct Attempt *attempt, struct Key key)
{
    const struct Lesson *lesson = &lessons[attempt->lesson];
    int modes = lesson->form ? lesson->form->mode : subject_in(lesson, slot_due(attempt))->modes;
    return modes & (key.is_minor ? MINOR_KEYS : MAJOR_KEYS) ? key : relative_key(key);
}

/* Every phrase of a song goes on where the last right answer has led, or where the phrase that was
 * missed began. A song without mercy comes back to its first key with the last answer and not
 * before, whatever was missed. */
static void sing(int lesson, uint32_t seed, int first_miss, int second_miss)
{
    struct Attempt attempt = attempt_start(lesson, seed);
    struct Key home = compose_due(&attempt).key, now = home;
    int is_without_mercy = lessons[lesson].form && lessons[lesson].form->changes;
    struct Band band = compose_due(&attempt).band;
    while (attempt.passed < ALL_DOTS) {
        int number = question_number(&attempt), is_last = attempt.passed == ALL_DOTS - 1;
        struct Question question = compose_due(&attempt);
        for (int voice = 0; voice < VOICES; voice++)
            CHECK(question.band.instruments[voice].program == band.instruments[voice].program,
                  "lesson %d: voice %d changes instrument at %d", lesson, voice, number);
        CHECK(is_same_key(question.key, key_for(&attempt, now)),
              "lesson %d: phrase %d begins in another key", lesson, number);
        CHECK(!is_without_mercy || is_same_key(question.last_key, home) == is_last,
              "lesson %d: phrase %d %s home", lesson, number, is_last ? "stays away from" : "is");
        if (number == first_miss || number == second_miss) {
            miss(&attempt, &question);
            now = question.key;
            continue;
        }
        pass(&attempt, &question);
        if (!attempt.round) now = question.last_key; /* All its parts are right. */
    }
}

static void test_song_starts(void)
{
    for (int lesson = 1; lesson <= 67; lesson++) {
        if (lessons[lesson].kind != SONG) continue;
        int seen[ALL_DOTS] = {0};
        for (int seed = 1; seed <= 100; seed++) {
            struct Attempt a = attempt_start(lesson, seed);
            int first[ALL_DOTS];
            for (int i = 0; i < ALL_DOTS; i++) {
                struct Question q = compose_due(&a);
                first[i] = pitch_class(q.notes[0].pitch - q.key.tonic);
                if (i >= 2) seen[i] += first[i] == first[i - 2];
                pass(&a, &q);
            }
        }
        for (int i = 2; i < ALL_DOTS; i++)
            CHECK(seen[i] < 40, "lesson %d phrase %d copies its first note", lesson, i + 1);
    }
}

static void test_keys_of_songs(void)
{
    enum { ATTEMPTS = 6, WITHOUT_MISS = -1 };
    /* In this draw the melody instrument used to switch to the other line on question 2. */
    sing(34, 190, WITHOUT_MISS, WITHOUT_MISS);
    sing(34, 190, 1, 6);
    for (int lesson = 1; lesson <= LESSONS; lesson++) {
        if (lessons[lesson].kind != SONG) continue;
        for (uint32_t seed = 1; seed <= ATTEMPTS; seed++) {
            sing(lesson, seed, WITHOUT_MISS, WITHOUT_MISS);
            for (int miss = 0; miss < ALL_DOTS; miss++)
                sing(lesson, seed, miss, miss + 1 + seed % ATTEMPTS);
        }
    }
}

/* The last phrase of a song stays the last one, whichever two are missed. */
static void test_end_of_songs(void)
{
    int song = 1;
    while (lessons[song].kind != SONG) song++;
    for (int first = 0; first < ALL_DOTS; first++)
        for (int second = first + 1; second <= ALL_DOTS; second++) {
            struct Deck deck;
            deck_deal(&deck, &lessons[song], first);
            deck_return(&deck, first, first);
            deck_return(&deck, second, first);
            CHECK(deck.count == ALL_DOTS + 2 && deck.slots[deck.count - 1] == ALL_DOTS - 1,
                  "after %d and %d phrase %d is the last", first, second,
                  deck.slots[deck.count - 1]);
        }
}

/* The first example does not play what is asked for first, except by chance. */
static void test_examples(void)
{
    enum { ATTEMPTS = 200 };
    for (int lesson = 1; lesson <= LESSONS; lesson++) {
        if (!lessons[lesson].new_subject) continue;
        int alike = 0, chance = 0;
        struct Question example, before = {0};
        for (uint32_t seed = 1; seed <= ATTEMPTS; seed++) {
            struct Attempt attempt = attempt_start(lesson, seed);
            struct Question question = compose_due(&attempt);
            compose_example(&example, &attempt, 0);
            alike += notes_of(&example) == notes_of(&question);
            chance += seed > 1 && notes_of(&before) == notes_of(&question);
            before = question;
        }
        CHECK(alike < 2 * chance + ATTEMPTS / 10,
              "lesson %d: %d examples give the first answer away, by chance it is %d", lesson,
              alike, chance);
    }
}

/* A note that is asked for by itself was shown before, in an example or on its way home. */
static void test_new_degrees(void)
{
    enum { ATTEMPTS = 10 };
    uint16_t known[2] = {0};
    for (int lesson = 1; lesson <= LESSONS; lesson++) {
        if (lessons[lesson].kind != SUBJECT) continue;
        uint16_t shown[2];
        for (uint32_t seed = 1; seed <= ATTEMPTS; seed++) {
            struct Attempt attempt = attempt_start(lesson, seed);
            memcpy(shown, known, sizeof shown);
            for (int i = 0; i < example_count(&lessons[lesson]); i++) {
                struct Question example;
                compose_example(&example, &attempt, i);
                walk_home(&example);
                for (int j = 0; j < example.note_count; j++)
                    shown[example.key.is_minor] |=
                        one_tone(example.notes[j].pitch - example.key.tonic);
            }
            while (attempt.passed < ALL_DOTS) {
                struct Question question = compose_due(&attempt);
                int degree = pitch_class(question.notes[0].pitch - question.key.tonic);
                CHECK(question.note_count > 1 || question.task == PLAY_HOME ||
                          has_tone(shown[question.key.is_minor], degree),
                      "%s asks for %d and has not shown it", lessons[lesson].title, degree);
                pass(&attempt, &question);
            }
        }
        memcpy(known, shown, sizeof known);
    }
}

/* Songs. */

static int slot_of_miss(const struct Attempt *attempt)
{
    return attempt->misses ? deck_of(attempt).slots[attempt->missed[0]] : NONE;
}

/* A melody that comes back has the ups and downs that were heard when it came for the first time,
 * also if that was late because of a miss. */
static void test_melodies_that_return(int missed)
{
    enum { ATTEMPTS = 20, NEW_END = 2 };
    int lesson = number_of("J-pop Melody #1");
    for (uint32_t seed = 1; seed <= ATTEMPTS; seed++) {
        struct Attempt attempt = attempt_start(lesson, seed);
        struct Question first[ALL_DOTS];
        uint8_t is_heard[ALL_DOTS] = {0};
        for (int i = 0; i <= ALL_DOTS; i++) {
            if (attempt.passed == ALL_DOTS) break;
            struct Question question = compose_due(&attempt);
            int slot = slot_due(&attempt), model = first_with_role(lessons[lesson].form, slot);
            int is_return = i > missed && slot == slot_of_miss(&attempt);
            for (int j = 1; !is_return && is_heard[model] && j < question.note_count - NEW_END;
                 j++) {
                const struct Note *now = &question.notes[j], *then = &first[model].notes[j];
                CHECK((now->pitch > now[-1].pitch) == (then->pitch > then[-1].pitch) &&
                          (now->pitch < now[-1].pitch) == (then->pitch < then[-1].pitch),
                      "phrase %d is not the melody of phrase %d", slot, model);
            }
            if (!is_heard[slot]) first[slot] = question;
            is_heard[slot] = 1;
            if (i == missed) miss(&attempt, &question);
            else pass(&attempt, &question);
        }
    }
}

/* A lesson has so little music at the beginning of the course that two attempts may open alike. */
static void test_other_attempts(void)
{
    enum { ATTEMPTS = 10 };
    for (int lesson = 1; lesson <= LESSONS; lesson++) {
        struct Attempt attempt = attempt_start(lesson, 1);
        struct Question first = compose_due(&attempt);
        int same = 1;
        for (uint32_t seed = 2; seed <= ATTEMPTS && same; seed++) {
            struct Attempt other = attempt_start(lesson, seed);
            struct Question question = compose_due(&other);
            same = has_same_music(&first, &question);
        }
        CHECK(!same, "lesson %d always begins with the same music", lesson);
    }
}

int main(void)
{
    test_order();
    test_opening_notes(1);
    test_opening_notes(2);
    test_scale_registers(EVEN_NOTES);
    test_scale_registers(SEVEN_WITH_NEIGHBORS);
    test_scale_registers(BOTH_REGISTERS);
    test_heard_calls();
    test_return();
    test_two_returns();
    test_what_returns();
    test_late_returns();
    test_fixed_key_returns();
    test_opening_returns();
    test_pair_starts(7);
    test_pair_starts(10);
    test_wide_pairs();
    test_homes_that_return();
    test_single_notes();
    test_inflected_lines();
    test_outside_notes(92);
    test_outside_notes(100);
    test_outside_notes(127);
    test_outside_notes(140);
    test_chromatic_lines(70);
    test_chromatic_lines(79);
    test_chromatic_lines(87);
    test_chromatic_lines(94);
    const enum NotePlan neighbors[] = {MIXED_NEIGHBORS, SHARED_SCALE_TONE, CHANGING_CHORDS};
    for (unsigned i = 0; i < sizeof neighbors / sizeof *neighbors; i++) {
        test_chromatic_neighbors(87, neighbors[i]);
        test_chromatic_neighbors(94, neighbors[i]);
    }
    test_basses_of_chords("Bass Notes #2", 1 << 0 | 1 << 3 | 1 << 4);
    test_basses_of_chords("Bass Notes #3", (1 << STEPS_PER_OCTAVE) - 1);
    test_keys();
    test_halves("Slash Chords #1", has_held_bass);
    test_halves("Tritone Substitution #1", comes_home);
    test_halves("Tritone Substitution #2", comes_home);
    test_balance("Tritone Substitution #1", has_substitute);
    test_balance("Tritone Substitution #2", has_substitute);
    test_registers_of_basses("Bass Notes #2");
    test_registers_of_basses("Bass Notes #3");
    test_first_chords("Three Keys #1");
    test_first_chords("Combined Dictation #1");
    test_first_chords("Combined Dictation #2");
    test_song_starts();
    test_keys_of_songs();
    test_end_of_songs();
    test_examples();
    test_new_degrees();
    test_melodies_that_return(NONE);
    test_melodies_that_return(0);
    test_other_attempts();
    return report("deck");
}
