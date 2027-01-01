/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * The course: one row for each lesson, in the order of the textbook. The reasons are in
 * curriculum/course.md.
 */
#ifndef HEARKEY_LESSON_H
#define HEARKEY_LESSON_H

#include "songs.h"

/* Twelve right answers complete a lesson, and the third miss fails it. */
#ifdef HEARKEY_SHORT_COURSE
enum { SHORT_COURSE = 1, LESSONS = 184 };
#else
enum { SHORT_COURSE = 0, LESSONS = 465 };
#endif
enum { QUESTIONS = PHRASES, HEARTS = 3, MAX_SUBJECTS = 5 };

enum Kind {
    SUBJECT, /* One subject by itself. */
    REVIEW,  /* Several subjects, mixed. */
    SONG,    /* Twelve phrases that follow each other. */
    SOLO,    /* An unaccompanied note or pair in one register. */
    STUDY,   /* A focus and a related return, one passage per question. */
    DUET,    /* Six phrases. Each part earns its own dot. */
};

/* The keys of a lesson by the number of their sharps or flats. */
struct KeyRange {
    uint8_t least, most;
};

struct Lesson {
    const char *title;
    struct KeyRange keys;
    uint8_t kind;
    uint8_t new_subject;   /* One-based index of the subject to demonstrate, or zero. */
    uint8_t beats;         /* Per minute. */
    uint8_t hearings;      /* So often each example can be heard, or zero for no limit. */
    uint8_t subjects[MAX_SUBJECTS]; /* They take turns. */
    const struct Form *form;        /* The songs at the end have a form instead ... */
    const char *format;             /* ... and ask for the same in each phrase. */
    uint8_t return_traits;          /* Additional backing for a return. */
    struct KeyRange return_keys;   /* Range for the second subject of a study. */
};

/* Lessons are numbered from one. */
extern const struct Lesson lessons[LESSONS + 1];

const char *return_title(const struct Lesson *lesson);

/* How many subjects take turns. */
int subject_count(const struct Lesson *lesson);

/* Explicit scale degrees in a single-note exercise, independent of the current draw. */
const char *degree_choices(const struct Lesson *lesson);

/* The number is relative to the selected set of examples on return. */
const struct Subject *example_subject(const struct Lesson *lesson, int *number);
int example_count(const struct Lesson *lesson);
int has_checkpoint(int lesson);

/* The twelve questions of a lesson have a slot each. A question comes in rounds: a review may
 * ask for two phrases, and a phrase may have two parts to play. */
int rounds_in(const struct Lesson *lesson, int slot);

/* Which phrase a round takes, and whether it is the second part of the phrase. */
int phrase_of_round(const struct Lesson *lesson, int slot, int round);
int is_second_part(const struct Lesson *lesson, int slot, int round);

const struct Subject *subject_in(const struct Lesson *lesson, int slot);
struct Format format_in(const struct Lesson *lesson, int slot);

#endif
