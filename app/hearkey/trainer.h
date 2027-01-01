/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Leads the learner through the lessons. The panel changes this state, and the screen
 * and the lamps show it.
 */
#ifndef HEARKEY_TRAINER_H
#define HEARKEY_TRAINER_H

#include "judge.h"
#include "performance.h"
#include "progress.h"
#include "strikes.h"

/* BROWSING, ANSWERING and RESULT wait for the learner. The other modes last as long as their
 * performance. */
enum Mode {
    BROWSING,   /* The list of lessons. */
    PRESENTING, /* An example. */
    LEADING_IN, /* The introduction of a question sounds. PLAY skips it. */
    LISTENING,  /* The music of a question sounds. */
    ANSWERING,  /* The music is over. */
    CONFIRMING, /* The answer was right. */
    RETURNING,  /* From a single note the scale leads home, also after an example. */
    EXPLAINING, /* The answer was wrong, and the right one sounds. */
    RESULT,     /* The lesson is over. */
};

struct Trainer {
    enum Mode mode;
    struct Progress progress;
    struct Question question;
    enum Verdict verdict;      /* What the last key of the answer meant. */
    uint16_t early_tones;      /* One bit per pitch class that waits for the lowest note. */
    uint32_t early_tick;       /* First upper tone awaiting the bass, on the contact clock. */
    uint8_t has_lesson;        /* PLAY has started a lesson, even if only its example. */
    uint8_t paused_miss;       /* Keep the reason and hearts with the paused lesson. */
    uint8_t missed_note;       /* The one that was due when a wrong key came. */
    uint8_t buzzing;           /* The charged mistake can outlast the pause. */
    uint32_t missed_at;
    uint32_t turned_at;        /* PLAY is unavailable briefly after a transition. */
    uint8_t play_locked;        /* A second press would skip the new message. */
    uint8_t examples_left;     /* They come before the first question. */
    struct Key last_key_heard; /* No tonic before the first music. */
    uint8_t is_in_flow;        /* The last thing that the learner did was right. */
    uint8_t reference_requested; /* SEL pressed during this question. */
    uint8_t silent_resume;     /* The question has no hearings left on return. */
    uint8_t reading_contacts;  /* The current scan list predates any music it requests. */
    uint8_t completed_course;  /* This answer finished the last outstanding lesson. */
    int8_t octave;             /* The shift of the keyboard. */
    uint16_t cursor;           /* The chosen lesson of the list. */
};

void trainer_init(struct Trainer *trainer);

/* Go on when a performance is over. */
void trainer_update(struct Trainer *trainer, uint32_t now);

/* The list of lessons, with the cursor where the learner goes on. */
void browse(struct Trainer *trainer, uint32_t now);
void move_cursor(struct Trainer *trainer, int lessons_forward, uint32_t now);

/* The lesson under way, or the one at the bookmark. */
int next_lesson(const struct Trainer *trainer);

/* A lesson waits behind the list. */
int is_paused(const struct Trainer *trainer);

/* While a lesson waits, and between the parts of a question, the music is known but no key would
 * cost a heart. So the answer cannot be tried out there. */
int are_keys_silent(const struct Trainer *trainer);

/* Whether the chosen lesson is under way. */
int can_resume(const struct Trainer *trainer);
void resume_lesson(struct Trainer *trainer, uint32_t now);
void start_lesson(struct Trainer *trainer, int lesson, uint32_t now);

/* PLAY during a lesson: skip, hear again or go to the next lesson. */
int can_press_play(const struct Trainer *trainer);
void press_play(struct Trainer *trainer, uint32_t now);

/* A question is open from its first note until it is right or missed. When it is heard again, it
 * is open from the beginning. */
int is_question_open(const struct Trainer *trainer);

/* Compare contacts in panel ticks. Start any feedback at the current time in milliseconds. */
void check_bass(struct Trainer *trainer, uint32_t tick, uint32_t now);

/* A key of the keyboard was struck. As long as a question is open, it is an answer. */
void take_key(struct Trainer *trainer, int pitch, uint32_t tick, uint32_t now);

/* After all keys in one panel reading, before displaying the result. */
void save_answer(const struct Trainer *trainer);

/* Move the keyboard by at most one octave from its place. */
void shift_octave(struct Trainer *trainer, int octaves);

/* The reference helps to find the first key. A lamp shows it, except while an answer is
 * performed. In the study a comparison pitch is available on demand during the question. */
int has_reference(const struct Trainer *trainer);
int is_reference_lit(const struct Trainer *trainer);
int can_sound_reference(const struct Trainer *trainer);

int is_performing(const struct Trainer *trainer);

#endif
