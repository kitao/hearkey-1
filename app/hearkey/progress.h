/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Everything that is remembered while the power is off.
 */
#ifndef HEARKEY_PROGRESS_H
#define HEARKEY_PROGRESS_H

#include "attempt.h"

enum { LESSON_WORDS = LESSONS / 32 + 1 };

struct Progress {
    uint32_t finished[LESSON_WORDS]; /* One bit per lesson. */
    uint32_t perfect[LESSON_WORDS];  /* Finished once with all hearts. */
    struct Attempt attempt;          /* The lesson under way, or the last one. */
    struct Attempt checkpoint;    /* Immediately after the sixth whole answer. */
    uint32_t bookmark;               /* The next lesson after the last new one. */
};

/* Zero if there was no readable lesson and we supplied the first one. */
int progress_load(struct Progress *progress);

/* Write only when the record has changed. */
void progress_save(const struct Progress *progress);
void progress_pause(const struct Progress *progress);

/* A failed write leaves the current progress in working memory only. */
int progress_is_unsaved(void);

/* Begin a lesson from its first question. The moment makes its music differ from that of every
 * other learner. */
void progress_start_lesson(struct Progress *progress, int lesson, uint32_t now);

int can_retry_section(const struct Progress *progress);
void progress_pass(struct Progress *progress, struct Key last_key);

/* Remember that the lesson under way has been finished. If that is new, or if the bookmark lies
 * there, it moves to the next lesson that is still to be finished. */
void progress_finish_lesson(struct Progress *progress);

int is_finished_course(const struct Progress *progress);
int is_finished_lesson(const struct Progress *progress, int lesson);
int is_perfect_lesson(const struct Progress *progress, int lesson);

#endif
