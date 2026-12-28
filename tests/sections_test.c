/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Take the third loss before, at and after the halfway point of every lesson.
 * The first two misses leave one heart even at the checkpoint. Only a retry restores three.
 */
#include <stdio.h>
#include <string.h>
#include "check.h"
#include "learner.h"
#include "hearkey/composer.h"
#include "rules.h"

static struct Question hear(struct Progress *p)
{
    struct Question q;
    compose(&q, &p->attempt);
    attempt_hear(&p->attempt, q.key);
    return q;
}

static void pass(struct Progress *p)
{
    int saved = p->checkpoint.passed;
    do {
        struct Question q = hear(p);
        progress_pass(p, q.last_key);
        CHECK(!p->attempt.round || p->checkpoint.passed == saved, "part saved as a dot");
    } while (p->attempt.round);
}

static void miss(struct Progress *p)
{
    struct Question q = hear(p);
    attempt_miss(&p->attempt, q.key);
}

static void fail_at(int lesson, int right)
{
    int retry = right >= CHECKPOINT && has_checkpoint(lesson);
    struct Progress p = {.attempt = attempt_start(lesson, 1234), .bookmark = lesson};
    for (int i = 0; i < 4; i++) pass(&p);
    miss(&p);
    miss(&p);
    while (p.attempt.passed < right) pass(&p);
    CHECK(hearts_left(&p.attempt) == 1, "lesson %d gave back a heart", lesson);
    CHECK(p.checkpoint.passed == (retry ? CHECKPOINT : 0), "wrong save in %d", lesson);
    if (retry && right == CHECKPOINT) {
        board_start(1);
        progress_save(&p);
        board_start(0);
        CHECK(find_label("Resume") && find_label("Hold") && find_label("Restart"),
              "unclear restart in %d", lesson);
        check_screen();
        hold_button(PLAY);
        board_run(1000);
        release_button(PLAY);
        struct Progress fresh = remembered();
        CHECK(fresh.attempt.lesson == lesson && !fresh.attempt.passed && !fresh.attempt.misses &&
              !fresh.checkpoint.passed, "hold kept a half in %d", lesson);
    }
    miss(&p);
    CHECK(is_failed(&p.attempt) && can_retry_section(&p) == retry,
          "lesson %d has the wrong result after %d", lesson, right);
    if (right == ALL_DOTS - 1) {
        board_start(1);
        progress_save(&p);
        board_start(0);
        CHECK(chosen_lesson() == lesson, "lost lesson %d on reload", lesson);
        CHECK(find_label(retry ? "Retry last 6" : "Start"), "lost retry offer in %d", lesson);
        save_for_return(lesson, "late");
        check_screen();
        press_button(PLAY);
        CHECK(hearts() == FULL_HEARTS && dots() == (retry ? 6 : 0), "bad retry in %d", lesson);
        p = remembered();
    } else progress_start_lesson(&p, lesson, 30);
    if (!retry) {
        CHECK(!p.attempt.passed && !p.attempt.misses, "wrong restart in %d", lesson);
        return;
    }
    for (int i = 0; i < 2; i++) {
        struct Attempt restored = p.attempt;
        CHECK(restored.passed == CHECKPOINT && !restored.round && !restored.hearings &&
              hearts_left(&restored) == FULL_HEARTS && !is_spotless(&restored),
              "lesson %d did not restore a clean half", lesson);
        CHECK(is_same_key(restored.key, p.checkpoint.key), "lost song key in %d", lesson);
        struct Deck before = deck_of(&p.checkpoint), after = deck_of(&restored);
        CHECK(before.count == after.count && !memcmp(before.slots, after.slots, before.count),
              "lost pending work in %d", lesson);
        for (int heart = FULL_HEARTS; heart; heart--) {
            pass(&p);
            miss(&p);
            CHECK(hearts_left(&p.attempt) == heart - 1, "bad cost after retry in %d", lesson);
        }
        CHECK(can_retry_section(&p), "lost the second retry in %d", lesson);
        progress_start_lesson(&p, lesson, 30);
        CHECK(restored.variation != p.attempt.variation, "same draw in %d", lesson);
    }
    for (int i = 0; i < CHECKPOINT; i++) pass(&p);
    CHECK(is_finished_lesson(&p, lesson) && !is_perfect_lesson(&p, lesson),
          "wrong mark after retry in %d", lesson);
}

/* The fifth question comes back in the second half despite a section failure. */
static void check_return(int lesson, int miss_second)
{
    struct Progress p = {.attempt = attempt_start(lesson, 1234), .bookmark = lesson};
    for (int i = 0; i < 4; i++) pass(&p);
    int slot = slot_due(&p.attempt);
    struct Question original = hear(&p);
    struct Question second;
    if (miss_second) {
        CHECK(original.parts == 2, "no second part in %d", lesson);
        progress_pass(&p, original.last_key);
        second = hear(&p);
    }
    attempt_miss(&p.attempt, miss_second ? second.key : original.key);
    pass(&p);
    pass(&p);
    miss(&p);
    miss(&p);
    CHECK(can_retry_section(&p), "the third miss has no consequence");
    progress_start_lesson(&p, lesson, 0);
    while (!is_finished(&p.attempt) && slot_due(&p.attempt) != slot) pass(&p);
    CHECK(!is_finished(&p.attempt), "lesson %d never asks again", lesson);
    if (is_finished(&p.attempt)) return;
    struct Question again = hear(&p);
    check_transposed_return(lesson, &original, &again);
    if (miss_second) {
        progress_pass(&p, again.last_key);
        struct Question chords = hear(&p);
        check_transposed_return(lesson, &second, &chords);
    }
}

static void positions(void)
{
    int lessons_to_try[] = {409, 413, 465};
    for (int i = 0; i < 3; i++) {
        int lesson = lessons_to_try[i];
        begin_lesson(lesson);
        for (int n = 0; n < 2; n++) miss_next();
        for (int n = 0; n < 5; n++) {
            struct Question q = await_music();
            play_answer(&q);
            if (q.parts == 2) {
                q = await_music();
                play_answer(&q);
            }
            forget_sounds();
        }
        CHECK(hearts() == 1 && dots() == 5, "wrong position in %d", lesson);
        save_final_key(lesson, "sixth");
    }
    begin_lesson(97);
    struct Question q = await_turn();
    press_button(HOME);
    save_position(97, "upper", key_to_show(&q, 1, 0) - LOWEST_KEY);
}

int main(void)
{
    for (int lesson = 1; lesson <= LESSONS; lesson++) {
        fail_at(lesson, CHECKPOINT - 1);
        fail_at(lesson, CHECKPOINT);
        fail_at(lesson, ALL_DOTS - 1);
    }
    check_return(409, 0);
    check_return(413, 0);
    check_return(413, 1);
    positions();
    return report("sections");
}
