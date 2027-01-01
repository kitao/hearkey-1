/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Turns questions into sound: the introduction of the key, the example and the answer.
 */
#ifndef HEARKEY_PERFORMANCE_H
#define HEARKEY_PERFORMANCE_H

#include "question.h"

/* What the learner hears before the music. The reference is the tonic, or the note that the
 * question starts from. It has the sound and the register of the part to play. */
enum LeadIn {
    NO_LEAD_IN,
    FIRST_REFERENCE,         /* The preceding lesson cannot have introduced it. */
    REFERENCE,
    KEY_AND_REFERENCE,       /* I–V–I and the tonic. */
    SLOW_KEY_AND_REFERENCE,
    SLOW_CHORDS,             /* Establish a fresh key without an isolated pitch. */
    NEW_CHORDS,              /* Establish the key for the next question. */
};

void perform_example(const struct Question *question, enum LeadIn before_music, int before,
                     uint32_t now);

/* What sounds now, until the music begins. */
enum LeadIn present_lead_in(void);

/* The reference sounds, has sounded or was the same before. */
int has_reference_begun(void);

/* The lead-in is over, and the first note is due. */
int has_question_begun(void);

/* The music with the answer as the learner should have played it, and then silence. A home note
 * comes at the end of the music, so it sounds first as well. */
void perform_answer(const struct Question *question, enum LeadIn before_music, int before,
                    int after, uint32_t now);

/* Just the part of an answer around a mistake. */
void perform_correction(const struct Question *question, int missed, int before, int after,
                        uint32_t now);

/* Only let time pass. */
void perform_rest(int length, uint32_t now);

/* The notes to play while the music sounds, in an example as in an answer: how many have begun,
 * and whether one sounds now. */
int is_answer_performed(void);
int notes_begun(void);
int note_sounds(int i);

/* A chord that is only heard sounds now in an example. */
int rest_sounds(int i);

#endif
