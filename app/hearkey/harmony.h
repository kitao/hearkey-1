/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Chord progressions, drawn from a short text. The same text serves major and minor keys.
 *
 *   4          the triad of the key on its fourth degree
 *   2*         the seventh chord of the key
 *   b7  5j     a lowered or raised degree carries a major triad; j asks for one
 *   m o s      minor, diminished, suspended fourth
 *   7 M m7 mM h o7 s7 6 m6    sevenths and sixths; a is a dominant with a lowered ninth
 *   .9 .b9.13  these colors in place of the fifth, 57. without either
 *   1:3        only the first degree and the third note of the key above it
 *   4^5        the fifth degree of the key in the bass
 *   a|b|c      one of these, each as likely
 *
 * Marks that call up the rivals of a chord, each as likely as the chord itself:
 *
 *   4!         other thirds or sevenths on the same root, as songs use them
 *   57?        other colors; with only three notes to a chord, the same as !
 *   5a?=b9     play the flat ninth, but voice it with the same rivals as 5a?
 *   4^?        the root, the third or the fifth in the bass below the same chord
 *   /3         the chords of the key that have its third degree as root, third or fifth,
 *              with that degree in the bass
 *   0          any single note, which says nothing about the key
 *
 *   (1 4)      only heard
 *   4~         a second note of the bass leads on from this chord
 *   >0,7,-3    the key moves by one of these distances in semitones
 *   >:4,r,p    to the key of its fourth degree, to the relative, to the parallel key
 *   <          home
 *   a // b     the first in major keys, the second in minor ones
 *   =steps     the bass goes by steps but once; =run always on by up to a third;
 *              =inversion has one; =foreign has a link outside the key; =pass has one that
 *              goes on in its direction by steps; =keys are three different ones
 */
#ifndef HEARKEY_HARMONY_H
#define HEARKEY_HARMONY_H

#include "music.h"
#include "notation.h"

enum { MAX_CELLS = 14, NONE = -1 };

/* All notes are pitch classes. A set of them has one bit for each. */
struct Chord {
    int8_t root, third, fifth, seventh, bass;
    int8_t step;          /* The step of the key that the root is written on, or NONE. */
    uint16_t upper;       /* Without a bass that is not part of the chord. */
};

struct Cell {
    struct Key key;
    struct Chord chord;
    int8_t link;          /* The second note of the bass, or NONE. */
    int8_t top;           /* The highest note of a chord that has to be played, or NONE. */
    uint8_t is_asked;
    uint8_t rivals;       /* The chords that could have come over the same bass. */
    uint16_t common;      /* The notes that all rivals have, without a bass that is asked for. */
    uint16_t possible;    /* The notes that one of them has. */
    uint16_t resting;     /* What a melody may rest on, whichever of them comes. */
    uint16_t rubbing;     /* What rubs against a note that one of them raises or lowers. */
};

struct Harmony {
    uint8_t count;
    uint8_t last_change;  /* The first chord after the last change of key. */
    struct Key last_key;
    struct Cell cells[MAX_CELLS];
};

/* An answer takes so many notes of every chord: three without fifth and colors, four with
 * one more note, five with two. Zero leaves the chords as they are written. The result is
 * zero where the progression lacks what it needs, and another draw is due. The first chord to
 * play is drawn too if its number is zero, or else counted out among those that are possible. */
int draw_harmony(struct Harmony *harmony, struct Text text, struct Key start, struct Key home,
                 int width, int first_chord);

/* Also where the key might have changed. */
int stays_in_key(const struct Harmony *harmony);

uint16_t one_tone(int pitch);
int has_tone(uint16_t tones, int pitch);
int count_tones(uint16_t tones);
uint16_t tones_of(const struct Chord *chord);
uint16_t scale_of(struct Key key);

/* The step of the key that a note is written on. Notes of the key have their own. Those that
 * only the chord brings lie in thirds above its root: the third of E is G sharp, not A flat. */
int written_step(const struct Cell *cell, int pitch);

/* The same for a chord that has moved with its key. Where the root is a white key and goes by its
 * own letter, the whole chord is written from there: E, G sharp, B and not E, A flat, B. */
int step_in_moved_chord(const struct Cell *cell, int pitch, int shift);

/* The notes that may lie on top of a chord. They tell nothing about it. */
uint16_t tops_of(const struct Cell *cell);

/* One of the rivals has a raised ninth, which rubs against a third beside it. */
int may_rub_against_third(const struct Cell *cell);

#endif
