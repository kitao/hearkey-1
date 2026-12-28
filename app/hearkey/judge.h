/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Decides about each key as soon as it is struck.
 */
#ifndef HEARKEY_JUDGE_H
#define HEARKEY_JUDGE_H

#include "question.h"

/* The notes that the learner has found in the order of the question. */
struct Answer {
    uint16_t found;   /* One bit per note. */
    uint8_t last_key; /* The key of the last note that was found, ... */
    int8_t octave;    /* ... and where the keyboard lay. */
};

enum Verdict {
    RIGHT,
    FOUND_BEFORE,    /* A tone of the present chord once more. */
    WRONG_NOTE,      /* This verdict and the following ones are mistakes. */
    WRONG_DIRECTION, /* The right note above the last key instead of below, or the reverse. */
    NOT_LOWEST,      /* A tone of the chord, but the lowest one is due. It is no mistake if that
                      * one comes at once. */
};

/* Take a key into account and say what it means. The keyboard lies so many octaves above its
 * place. */
enum Verdict judge(struct Answer *answer, const struct Question *question, int pitch, int octave);

/* Show a single degree relative to the lit tonic. Other lines keep their sounding
 * register when they fit. Every lamp shows a key accepted after the previous ones. */
int key_to_show(const struct Question *question, int note, int octave);

int is_mistake(enum Verdict verdict);

/* How many notes have been found. */
int notes_found(const struct Answer *answer);

int is_complete(const struct Answer *answer, const struct Question *question);

#endif
