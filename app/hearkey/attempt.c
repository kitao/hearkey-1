/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "attempt.h"

static enum NotePlan plan_for(const struct Lesson *lesson)
{
    if (lesson->form) return lesson->form->note_plan;
    if (SHORT_COURSE) return EVEN_NOTES; /* The subject owns its plan in a mixed lesson. */
    /* One saved plan covers every subject in a review. */
    enum NotePlan latest = EVEN_NOTES;
    for (int i = 0; i < subject_count(lesson); i++) {
        const struct Subject *subject = subject_in(lesson, i);
        if (subject->earlier_harmony && subject->note_plan > latest) latest = subject->note_plan;
    }
    return lesson->kind == SUBJECT ? subject_in(lesson, 0)->note_plan : latest;
}

struct Attempt attempt_start(int lesson, uint32_t seed)
{
    const struct Lesson *course = &lessons[lesson];
    uint8_t plan = plan_for(course);
    if (course->kind == SOLO) {
        struct Format format = format_in(course, 0);
        if (format.melody + format.bass == 1) plan |= COMPARE_MISSES;
    } else if (counts_calls(plan)) plan |= COMPARE_MISSES;
    if ((course->kind == SUBJECT || course->kind == SOLO) && !course->keys.most)
        plan |= FRESH_RETURNS;
    return (struct Attempt){.lesson = lesson, .seed = seed, .note_plan = plan};
}

int question_number(const struct Attempt *attempt)
{
    return attempt->passed + attempt->misses;
}

/* Preserve the question in the low bits of the saved byte. Older attempts
 * have no part mark and keep their own draw. */
enum { SECOND_CALL = 0x80 };
_Static_assert(MAX_QUESTIONS <= (int)SECOND_CALL, "room for the missed part");

int missed_question(const struct Attempt *attempt, int index)
{
    return attempt->missed[index] & ~SECOND_CALL;
}

int call_number(const struct Attempt *attempt)
{
    int number = question_number(attempt);
    if (!attempt->round) return number;
    for (int i = 0; i < attempt->misses; i++) {
        int missed = attempt->missed[i];
        if (missed >= QUIET_OPENING && !(missed & SECOND_CALL)) number--;
    }
    return number - QUIET_OPENING;
}

struct Deck deck_of(const struct Attempt *attempt)
{
    struct Deck deck;
    deck_deal(&deck, &lessons[attempt->lesson], attempt->seed);
    for (int i = 0; i < attempt->misses; i++)
        deck_return(&deck, missed_question(attempt, i), attempt->seed);
    return deck;
}

int slot_due(const struct Attempt *attempt)
{
    return deck_of(attempt).slots[question_number(attempt)];
}

int rounds_due(const struct Attempt *attempt)
{
    struct Deck deck = deck_of(attempt);
    int number = question_number(attempt);
    if (separate_calls(attempt)) {
        if (attempt->note_plan & FRESH_RETURNS) return 1 + (number >= QUIET_OPENING);
        return 1 + (turn_at(&deck, number).place >= QUIET_OPENING);
    }
    return rounds_in(&lessons[attempt->lesson], deck.slots[number]);
}

void attempt_hear(struct Attempt *attempt, struct Key start)
{
    if (!(attempt->note_plan & COMPARE_MISSES)) {
        struct Key *first_start = &attempt->starts[slot_due(attempt)];
        if (!first_start->tonic) *first_start = start;
    }
    if (attempt->hearings < UINT16_MAX) attempt->hearings++;
}

void remember_comparison(struct Attempt *attempt, const struct Question *question, int pitch)
{
    if (!(attempt->note_plan & COMPARE_MISSES)) return;
    /* Replaying a solo needs the confusion at the time of each mistake.
     * A later error on the same slot must not overwrite the earlier one. */
    int index = lessons[attempt->lesson].kind == SOLO ? attempt->misses : slot_due(attempt);
    struct Comparison *pair = &attempt->comparisons[index];
    *pair = (struct Comparison){0};
    struct Key key = question->key;
    int played = step_in_key(pitch, key);
    if (!is_in_scale(pitch - key.tonic, key_scale(key))) return;
    if (saved_plan(attempt) == FIVE_WITH_NEIGHBORS && played >= 5) return;
    pair->heard = step_in_key(question->notes[0].pitch, key);
    pair->played = played;
}

int hearings_left(const struct Attempt *attempt)
{
    int limit = lessons[attempt->lesson].hearings;
    if (!limit) return QUESTIONS;
    return attempt->hearings < limit ? limit - attempt->hearings : 0;
}

static void begin_round(struct Attempt *attempt, int round)
{
    attempt->round = round;
    attempt->hearings = 0;
    attempt->answer = (struct Answer){0};
}

void attempt_pass(struct Attempt *attempt, struct Key last_key)
{
    int next_round = attempt->round + 1;
    if (next_round < rounds_due(attempt)) {
        begin_round(attempt, next_round);
        return;
    }
    attempt->passed++;
    attempt->key = last_key;
    begin_round(attempt, 0);
}

void attempt_miss(struct Attempt *attempt, struct Key start)
{
    int number = question_number(attempt);
    if (attempt->round && counts_calls(saved_plan(attempt))) number |= SECOND_CALL;
    attempt->missed[attempt->misses] = number;
    attempt->misses++;
    attempt->key = start;
    begin_round(attempt, 0);
}

int is_spotless(const struct Attempt *attempt)
{
    if (attempt->variation) return 0;
    return !attempt->misses;
}

int hearts_left(const struct Attempt *attempt)
{
    return HEARTS - (attempt->misses - attempt->first_misses);
}

int is_failed(const struct Attempt *attempt)
{
    return !hearts_left(attempt);
}

int is_finished(const struct Attempt *attempt)
{
    return attempt->passed == QUESTIONS;
}

int is_under_way(const struct Attempt *attempt)
{
    int has_begun = attempt->hearings || attempt->round || question_number(attempt);
    return has_begun && !is_failed(attempt) && !is_finished(attempt);
}
