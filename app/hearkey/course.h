/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Positions in the list start at zero. Lesson numbers always refer to the full course.
 */
#ifndef HEARKEY_COURSE_H
#define HEARKEY_COURSE_H

#include "lesson.h"

/* Reaching halfway costs at most HEARTS - 1. A retry can lose all HEARTS. */
enum { CHECKPOINT = QUESTIONS / 2, MAX_MISSES = (HEARTS - 1) + HEARTS };

#ifdef HEARKEY_CHECKPOINT_TRIAL
static const int trial_lessons[] = {409, 413, 465};
enum {
    COURSE_SIZE = sizeof trial_lessons / sizeof *trial_lessons
};

static inline int lesson_at(int position)
{
    return trial_lessons[wrap(position, COURSE_SIZE)];
}

static inline int position_of(int lesson)
{
    for (int i = 0; i < COURSE_SIZE; i++)
        if (trial_lessons[i] == lesson) return i;
    return 0;
}
#else
enum { COURSE_SIZE = LESSONS };

static inline int lesson_at(int position)
{
    return 1 + wrap(position, COURSE_SIZE);
}

static inline int position_of(int lesson)
{
    return lesson - 1;
}
#endif
#endif
