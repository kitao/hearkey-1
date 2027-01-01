/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * The order in which the twelve slots of a lesson come up, with the returns of those that
 * were missed.
 */
#ifndef HEARKEY_DECK_H
#define HEARKEY_DECK_H

#include "course.h"

enum { MAX_QUESTIONS = QUESTIONS + MAX_MISSES, RETURN_GAP = 3 };

struct Deck {
    uint8_t count;
    uint8_t last_return;          /* The question that repeats the last one missed. */
    uint8_t is_song;
    uint8_t paired;
    uint8_t slots[MAX_QUESTIONS]; /* The slot of each question. */
};

/* The phrases of a song keep their order. The slots of other lessons are shuffled. */
void deck_deal(struct Deck *deck, const struct Lesson *lesson, uint32_t seed);

/* What came before a question. */
struct Turn {
    uint8_t slot;
    uint8_t place;  /* Of the slot in the order without returns. */
    uint8_t first;  /* The question that had the slot for the first time. */
    uint8_t recent; /* This slot was heard less than RETURN_GAP other questions ago. */
    uint8_t misses; /* So often the slot has been missed. */
};
struct Turn turn_at(const struct Deck *deck, int question);

int first_question_of(const struct Deck *deck, int slot);

/* This question was missed. Its slot comes back after three to five others, or after as many
 * as are left. Two that wait keep their order, or the first would have to wait longer. The last
 * phrase of a song stays the last one, because it brings the music home. */
void deck_return(struct Deck *deck, int question, uint32_t seed);

#endif
