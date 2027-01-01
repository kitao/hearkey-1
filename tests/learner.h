/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Someone who practices on the board, knows every answer and can make mistakes on purpose.
 */
#ifndef HEARKEY_LEARNER_H
#define HEARKEY_LEARNER_H

#include "board.h"
#include "hearkey/progress.h"

int number_of(const char *title);

/* Switch on a new board, turn to the lesson in the list and start it. */
void open_lesson(int lesson);

/* The same, and skip the example that a new subject opens with. */
void begin_lesson(int lesson);

/* The number beside the cursor of the list, or zero in a lesson. */
int chosen_lesson(void);

/* What the board has saved, and the question that follows from it. The program shares the
 * reader, so after this it goes on as if it had just read its memory. */
struct Progress remembered(void);
struct Question question_due(void);

/* Move the keyboard if the pitch is out of reach, and strike the key. */
int strike(int pitch); /* Returns the key. */
void let_go(int pitch);

/* Strike a key and let go of it. */
void play_key(int pitch);
void play_answer(const struct Question *question);
void play_wrong_key(const struct Question *question);
void check_transposed_return(int lesson, const struct Question *first, const struct Question *again);

/* The same after so many right keys. */
void play_wrong_key_after(const struct Question *question, int found);

/* Fail the test if the text does not appear in a minute and a half. */
void await(const char *text);

/* Fail the test if it is still there after that time. */
void await_end_of(const char *text);

/* The next question, and what the learner does with it. */
struct Question await_music(void); /* It has begun, and keys count. */
int is_turn(void);
struct Question await_turn(void);  /* It is over. */
void answer_next(void);
void miss_next(void);

/* Answer everything that is left of the lesson. */
void complete_lesson(void);
int has_passed(void);

/* Workbench snapshots from the simulated board. */
#if defined(HEARKEY_SHORT_COURSE) && defined(TEST_SCANNER)
#define RECORDS "build/tests/short/scanner"
#elif defined(HEARKEY_SHORT_COURSE)
#define RECORDS "build/tests/short"
#elif defined(TEST_SCANNER)
#define RECORDS "build/tests/scanner"
#elif defined(HEARKEY_CHECKPOINT_TRIAL)
#define RECORDS "build/tests/checkpoint"
#else
#define RECORDS "build/tests"
#endif

void save_position(int lesson, const char *stage, int key);
/* The course-wide power-on checks in return_page.py. */
void save_for_return(int lesson, const char *stage);
void save_final_key(int lesson, const char *stage);

/* Every label can be read: it leaves its ink, keeps to the margins and covers no other. */
void check_screen(void);

/* What the learner sees in the row of the dots. */
int hearts(void);
int dots(void);
int rings(void);
int empty_dots(void);

/* The blanks and the dashes that are lit because the example plays what they stand for, with one
 * bit for each. */
unsigned lit_blanks(void);
unsigned lit_rests(void);

/* Read the names of the answer. Returns how many there are, and the pitch class of each. */
int read_names(const struct Question *question, int classes[MAX_NOTES]);

/* The note or the chord that is marked as the mistake, counted from 0, or -1. */
int marked_name(void);

#endif
