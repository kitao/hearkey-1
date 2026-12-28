/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * One attempt at a lesson: which question is due, and how many hearts are left. The seed and
 * these few numbers are enough to write the present question again.
 */
#ifndef HEARKEY_ATTEMPT_H
#define HEARKEY_ATTEMPT_H

#include "deck.h"
#include "judge.h"

struct Comparison {
    uint8_t heard, played; /* Scale steps. Equal when there is no comparison. */
};

struct Attempt {
    uint32_t seed;
    uint32_t variation; /* New music on retry, with the original order and song home. */
    uint16_t lesson;
    uint8_t passed;                /* Questions with a right answer. */
    uint8_t misses;                /* Hearts that are gone. */
    uint8_t missed[MAX_MISSES];   /* The questions that cost them. */
    uint8_t note_plan;            /* The plan used when this attempt began. */
    uint8_t first_misses;         /* Part of the order, paid for in the first section. */
    uint8_t round;                 /* The part of the question that is due. */
    uint16_t hearings;             /* Counted from the first note, also after a pause. */
    struct Answer answer;          /* What has been found of the part that is due. */
    struct Key key;                /* The one in which a song goes on. No tonic at its start. */
    union {
        struct Key starts[QUESTIONS]; /* Key of each slot on its first hearing. */
        struct Comparison comparisons[QUESTIONS]; /* Single degrees in a fixed key. */
    };
};

struct Attempt attempt_start(int lesson, uint32_t seed);

/* Every question before the present one was either passed or missed. */
int question_number(const struct Attempt *attempt);

/* The order of the questions with the returns so far, and the slot of the present one. */
struct Deck deck_of(const struct Attempt *attempt);
int slot_due(const struct Attempt *attempt);
/* The high bit of the saved plan distinguishes new fixed-key draws from
 * attempts that still owe the exact phrase, including its original length. */
enum { FRESH_RETURNS = 0x80, COMPARE_MISSES = 0x40 };
static inline enum NotePlan saved_plan(const struct Attempt *attempt)
{
    return attempt->note_plan & ~(FRESH_RETURNS | COMPARE_MISSES);
}

static inline int separate_calls(const struct Attempt *attempt)
{
    enum NotePlan plan = saved_plan(attempt);
    return counts_calls(plan) || plan == TWO_CALLS || plan == FIVE_DEGREES || plan == SEVEN_DEGREES ||
           attempt->note_plan == (FRESH_RETURNS | SHUFFLED_CONTRASTS);
}

enum { QUIET_OPENING = 4 };
int rounds_due(const struct Attempt *attempt);
/* Position in the first or second set of calls, counting only those presented. */
int call_number(const struct Attempt *attempt);
int missed_question(const struct Attempt *attempt, int index);
void remember_comparison(struct Attempt *attempt, const struct Question *question, int pitch);

/* The example sounds. It begins in this key. */
void attempt_hear(struct Attempt *attempt, struct Key start);

/* Lessons without a limit always have some. */
int hearings_left(const struct Attempt *attempt);

/* This round was answered. The question is passed with its last round, and the music goes on
 * from this key. */
void attempt_pass(struct Attempt *attempt, struct Key last_key);

/* A wrong key costs a heart and ends the question. The music goes on from the key in which the
 * question began. */
void attempt_miss(struct Attempt *attempt, struct Key start);

int is_spotless(const struct Attempt *attempt);
int hearts_left(const struct Attempt *attempt);
int is_failed(const struct Attempt *attempt);
int is_finished(const struct Attempt *attempt);

/* Something would be lost by starting another lesson. */
int is_under_way(const struct Attempt *attempt);

#endif
