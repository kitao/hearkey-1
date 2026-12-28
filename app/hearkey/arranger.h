/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Gives a phrase its key, voices, registers, rhythm and instruments. The composer can
 * request register practice. The ways up and down do not depend on the key.
 */
#ifndef HEARKEY_ARRANGER_H
#define HEARKEY_ARRANGER_H

#include "phrase.h"
#include "question.h"

enum { REGISTER_CHANCES = 32, EITHER_WINDOW = REGISTER_CHANCES / 2 };

struct Arrangement {
    const struct Phrase *phrase;
    struct Band band;
    int shift;            /* Semitones from C to the key of the phrase. */
    uint8_t bass_floor;   /* Semitones above C. Where a bass to play turns depends on it. */
    uint8_t traits;       /* Of the subject. */
    uint8_t is_busy;      /* The backing moves, and a second line competes. */
    uint8_t lower_chance; /* Chances in REGISTER_CHANCES of using the lower group of keys. */
    uint8_t scale_registers; /* La and Ti together above or below Do. */
    uint8_t upper_registers; /* Each note fits in both groups above Do. */
    uint8_t asks_second;  /* Of a melody and its chords or bass, the melody is asked first. */
    uint8_t beats;        /* Per minute. */
};

/* Both parts of a phrase get the same music if the dice start on the same page. */
void arrange(struct Question *question, const struct Arrangement *arrangement);

#endif
