/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "progress.h"

#include <stddef.h>
#include <string.h>

#include "dice.h"
#include "storage.h"

/* The flash compares and checksums whole records, including every byte of the attempt. */
_Static_assert(offsetof(struct Attempt, note_plan) == 17 && sizeof(struct Progress) == (SHORT_COURSE ? 156 : 228),
               "keep the previous question and score readable");
_Static_assert(sizeof(struct Attempt) == offsetof(struct Attempt, starts) +
                                             sizeof((struct Attempt){0}.starts),
               "the attempt has no padding");
_Static_assert(sizeof(struct Progress) == offsetof(struct Progress, bookmark) + sizeof(uint32_t),
               "the record has no trailing padding");
_Static_assert(sizeof(struct Progress) <= STORAGE_RECORD_BYTES, "progress must fit in one slot");

/* Never retry in the display loop. Save changes during play and retry
 * a failed write once when leaving the lesson. */
static struct Progress last_tried;
static int write_failed;
#ifdef HEARKEY_SHORT_COURSE
static int incomplete_read;
static struct Progress initial_record;
#endif
static uint32_t session_seed;

#ifdef FM1_OPEN_WEB
/* Even two empty browsers whose first action comes at clock zero need different music.
 * The Workbench transfers this memory to the sound thread before the first key. */
__attribute__((export_name("hearkey_seed")))
void hearkey_seed(uint32_t seed)
{
    session_seed = seed;
}
#endif

#ifndef HEARKEY_SHORT_COURSE
/* The previous course stored a single three-heart attempt. Its question may
 * have different notes now. Reopen that question, keeping all earned credit. */
static int load_previous(struct Progress *progress)
{
    struct {
        uint32_t finished[LESSON_WORDS], perfect[LESSON_WORDS];
        uint32_t seed;
        uint16_t lesson;
        uint8_t passed, misses, missed[3], round;
        uint16_t hearings;
        struct Answer answer;
        struct Key key, starts[QUESTIONS];
        uint32_t bookmark;
    } old;
    _Static_assert(sizeof old == 168, "previous development record");
    int status = storage_load(&old, sizeof old);
    if (status != STORAGE_OK) return status;
    if (old.lesson < 1 || old.lesson > LESSONS ||
        old.bookmark < 1 || old.bookmark > LESSONS || old.passed > QUESTIONS ||
        old.misses > HEARTS) return STORAGE_EMPTY;
    for (int i = 0; i < old.misses; i++)
        if (old.missed[i] > old.passed + i || (i && old.missed[i - 1] >= old.missed[i]))
            return STORAGE_EMPTY;
    *progress = (struct Progress){.bookmark = old.bookmark};
    memcpy(progress->finished, old.finished, sizeof old.finished);
    memcpy(progress->perfect, old.perfect, sizeof old.perfect);
    struct Attempt *attempt = &progress->attempt;
    /* These records predate the contrast plans. Keep their single notes. */
    *attempt = (struct Attempt){.lesson = old.lesson, .seed = old.seed, .note_plan = EVEN_NOTES};
    attempt->passed = old.passed;
    attempt->misses = old.misses;
    memcpy(attempt->missed, old.missed, sizeof old.missed);
    attempt->key = old.key;
    memcpy(attempt->starts, old.starts, sizeof old.starts);
    if (old.passed == CHECKPOINT && has_checkpoint(old.lesson) && !is_failed(attempt))
        progress->checkpoint = *attempt;
    return STORAGE_OK;
}

#endif

int progress_load(struct Progress *progress)
{
    enum { FIRST_SEED = 0x2f6b };
    *progress = (struct Progress){0};
    int status = storage_load(progress, sizeof *progress);
#ifdef HEARKEY_SHORT_COURSE
    incomplete_read = status == STORAGE_INCOMPLETE;
    if (incomplete_read) initial_record = *progress;
#else
    if (status == STORAGE_EMPTY) status = load_previous(progress);
#endif
    /* An incomplete read can still return a usable record. */
    int found = progress->attempt.lesson != 0;
    if (!found) {
        progress->attempt = attempt_start(lesson_at(0), FIRST_SEED);
        progress->bookmark = lesson_at(0);
    }
    last_tried = *progress;
    write_failed = status == STORAGE_INCOMPLETE;
    return found;
}

static void save(const struct Progress *progress, int retry)
{
#ifdef HEARKEY_SHORT_COURSE
    if (incomplete_read) return;
#endif
    if (!retry && !memcmp(progress, &last_tried, sizeof last_tried)) return;
    last_tried = *progress;
    write_failed = storage_save(progress, sizeof *progress) != 0;
}

void progress_save(const struct Progress *progress)
{
    save(progress, 0);
}

/* Retry only at the boundary between practice and browsing. A better
 * read can reveal a later attempt we must never replace with this one. */
void progress_pause(const struct Progress *progress)
{
#ifdef HEARKEY_SHORT_COURSE
    if (incomplete_read) {
        struct Progress latest = {0};
        if (storage_load(&latest, sizeof latest) == STORAGE_INCOMPLETE ||
            memcmp(&latest, &initial_record, sizeof latest)) return;
        incomplete_read = 0;
    }
#endif
    save(progress, SHORT_COURSE && write_failed);
}

int progress_is_unsaved(void)
{
    return write_failed;
}

static void set_bit(uint32_t *words, int i)
{
    words[i / 32] |= 1U << i % 32;
}

static int has_bit(const uint32_t *words, int i)
{
    return words[i / 32] >> i % 32 & 1;
}

int can_retry_section(const struct Progress *progress)
{
    return is_failed(&progress->attempt) && progress->checkpoint.passed == CHECKPOINT;
}

void progress_start_lesson(struct Progress *progress, int lesson, uint32_t now)
{
    if (can_retry_section(progress) && progress->checkpoint.lesson == lesson) {
        uint32_t variation = next_seed(progress->attempt.variation);
        progress->attempt = progress->checkpoint;
        progress->attempt.first_misses = progress->attempt.misses;
        progress->attempt.variation = variation ? variation : next_seed(0);
        return;
    }
    progress->checkpoint = (struct Attempt){0};
    uint32_t seed = next_seed(progress->attempt.seed + now + session_seed + lesson);
    progress->attempt = attempt_start(lesson, seed);
}

void progress_pass(struct Progress *progress, struct Key last_key)
{
    struct Attempt *attempt = &progress->attempt;
    attempt_pass(attempt, last_key);
    if (attempt->round) return;
    if (attempt->passed == CHECKPOINT && has_checkpoint(attempt->lesson)) {
#ifdef HEARKEY_CHECKPOINT_TRIAL
        attempt->first_misses = attempt->misses;
#endif
        progress->checkpoint = *attempt;
    }
    if (is_finished(attempt)) progress_finish_lesson(progress);
}

/* The row goes round. When the course is over, no lesson is left out. */
static int lesson_after(const struct Progress *progress, int lesson)
{
    int is_over = is_finished_course(progress);
    do lesson = lesson_at(position_of(lesson) + 1);
    while (!is_over && is_finished_lesson(progress, lesson));
    return lesson;
}

void progress_finish_lesson(struct Progress *progress)
{
    int lesson = progress->attempt.lesson, is_new = !is_finished_lesson(progress, lesson);
    set_bit(progress->finished, lesson);
    if (is_spotless(&progress->attempt)) set_bit(progress->perfect, lesson);
    if (is_new || lesson == (int)progress->bookmark)
        progress->bookmark = lesson_after(progress, lesson);
}

int is_finished_course(const struct Progress *progress)
{
    for (int i = 0; i < COURSE_SIZE; i++)
        if (!is_finished_lesson(progress, lesson_at(i))) return 0;
    return 1;
}

int is_finished_lesson(const struct Progress *progress, int lesson)
{
    return has_bit(progress->finished, lesson);
}

int is_perfect_lesson(const struct Progress *progress, int lesson)
{
    return has_bit(progress->perfect, lesson);
}
