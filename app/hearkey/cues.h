/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * The short sounds that tell the learner how an answer or a lesson went.
 */
#ifndef HEARKEY_CUES_H
#define HEARKEY_CUES_H

#include "fm1.h"
#include "music.h"

enum Cue { NO_CUE, CORRECT_CUE, WRONG_CUE, COMPLETE_CUE, FAILED_CUE, CUES };

/* Both strokes and the short room tail fit in this many milliseconds. */
enum { CHIME_TIME = 350 };

/* The new cue replaces the one that sounds. NO_CUE brings silence. */
void cue_start(enum Cue cue);

/* The chime for a correct answer falls from the third to the tonic of the music. */
void cue_set_key(struct Key key);

/* The cue steps back for a moment so that a struck key is heard. */
void cue_step_back(void);

/* Add the cue to one block of stereo output. Audio interrupt only. */
FM1_AUDIO_CODE void cue_mix(int32_t *output);

#endif
