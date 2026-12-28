/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * The instruments that play the music.
 */
#ifndef HEARKEY_BAND_H
#define HEARKEY_BAND_H

#include <stdint.h>

/* The parts of the music. */
enum Voice { MELODY, SECOND, CHORDS, BASS, VOICES };

/* A sound of the factory bank. The level makes it as loud as the others, and the octave
 * compensates for bass sounds tuned one or two octaves below their notes. */
struct Instrument {
    uint8_t program, level, octave;
};

extern const struct Instrument PIANO;

struct Band {
    struct Instrument instruments[VOICES];
};

/* No other part can be mistaken for the instrument of the reference. */
struct Band draw_band(void);

#endif
