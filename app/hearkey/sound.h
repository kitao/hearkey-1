/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * The instruments: one track per voice of an example, one that guides the learner with
 * the key and the answer, and one for the learner's own keys.
 */
#ifndef HEARKEY_SOUND_H
#define HEARKEY_SOUND_H

#include "question.h"

/* The learner has a track alone. A key that sounds there already would not be struck again. */
enum { GUIDE_TRACK = VOICES, KEYBOARD_TRACK, REFERENCE_TRACK, TRACKS };

void sound_init(void);

/* Give the voices their instruments and levels. None of them may sound. */
void sound_set_band(const struct Band *band);
void sound_set_instrument(int track, struct Instrument instrument);

/* Every start needs its stop. The synthesizer counts them, so a pitch sounds until the
 * last one who holds it lets go. */
void sound_start(int track, int pitch);
void sound_stop(int track, int pitch);

#endif
