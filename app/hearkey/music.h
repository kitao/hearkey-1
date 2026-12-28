/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Pitches, scales, keys and the letters of written music. A pitch is a MIDI note number.
 */
#ifndef HEARKEY_MUSIC_H
#define HEARKEY_MUSIC_H

#include <stdint.h>

/* Distances in semitones. */
enum Interval {
    MINOR_THIRD = 3,
    MAJOR_THIRD = 4,
    PERFECT_FOURTH = 5,
    DIMINISHED_FIFTH = 6,
    PERFECT_FIFTH = 7,
    MAJOR_SIXTH = 9,
    MINOR_SEVENTH = 10,
    MAJOR_SEVENTH = 11,
    OCTAVE = 12
};

/* The steps of a scale. */
enum { STEPS_PER_OCTAVE = 7 };

/* The keys of the panel run from F3 to G5. OCT moves them by an octave, so a bass goes
 * down to F2. */
enum {
    LOWEST_KEY = 53,
    HIGHEST_KEY = 79,
    KEYS = HIGHEST_KEY - LOWEST_KEY + 1,
    LOWEST_BASS = LOWEST_KEY - OCTAVE
};

/* The tonic lies in the middle of the panel. */
struct Key {
    uint8_t tonic;
    uint8_t is_minor;
};

/* The key with this tonic, moved to the octave from A3 up. */
struct Key key_on(int tonic, int is_minor);
int is_same_key(struct Key a, struct Key b);

/* The minor key with the notes of a major one, or the major key with those of a minor one. */
struct Key relative_key(struct Key key);

/* Semitones above the tonic, for every step of an octave. */
extern const uint8_t MAJOR[STEPS_PER_OCTAVE];
extern const uint8_t MINOR[STEPS_PER_OCTAVE];

const uint8_t *key_scale(struct Key key);
enum Interval key_third(struct Key key);

/* Step 0 is the root, step 7 the root an octave higher. */
int scale_pitch(int root, const uint8_t *scale, int step);
int is_in_scale(int semitones, const uint8_t *scale);

/* The letters from C to B are the steps of C major. */
int tonic_letter(struct Key key);

/* The step of the key that a note is written on, counted from zero. Outside the scale the
 * fourth is raised and the other steps are lowered, but in minor the third, sixth and seventh
 * are raised to those of the major key. */
int step_in_key(int pitch, struct Key key);

/* Keep the letters of chord members and the raised sixth and seventh of melodic minor.
 * Otherwise prefer the white key's name. Always simplify a double accidental. */
int letter_on_step(int pitch, int step, struct Key key, int chord_member);

/* Semitones from the plain letter, or from the plain step of the key, to the pitch: 1 for a
 * sharp and -1 for a flat. */
int accidental(int pitch, int letter);
int accidental_on_step(int pitch, int step, struct Key key);

/* Remainders that never become negative. */
int wrap(int value, int size);
int pitch_class(int pitch);
int scale_degree(int step);

int clamp(int value, int lowest, int highest);
int distance(int from, int to);

/* Move a pitch by octaves until it lies in the octave above the lowest one. */
int within_octave(int pitch, int lowest);

/* Whether the panel has a key for the pitch when OCT has moved it by so many octaves, and the
 * pitch of the nearest key with the same note. */
int is_on_keyboard(int pitch, int octave);
int nearest_on_keyboard(int pitch, int octave);

#endif
