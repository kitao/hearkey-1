/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Keep a single save through the entire course. A lesson tested from an
 * empty board cannot catch a bad transition or loss of an earlier result. */
#include <stdio.h>

#include "check.h"
#include "learner.h"

static void check_history(int last)
{
    struct Progress p = remembered();
    CHECK(p.bookmark == (unsigned)(last % LESSONS + 1), "%d: bookmark %u", last, p.bookmark);
    CHECK(!!is_finished_course(&p) == (last == LESSONS), "%d: course flag", last);
    for (int n = 1; n <= LESSONS; n++) {
        CHECK(!!is_finished_lesson(&p, n) == (n <= last), "%d: credit for %d", last, n);
        CHECK(!!is_perfect_lesson(&p, n) == (n <= last && n % 2 == 0),
              "%d: perfect mark for %d", last, n);
    }
}

static void course(void)
{
    board_start(1);
    CHECK(chosen_lesson() == 1, "first selection");
    for (int n = 1; n <= LESSONS; n++) {
        press_button(PLAY);
        struct Question q = await_music();
        CHECK(remembered().attempt.lesson == n && dots() == 0 && hearts() == HEARTS,
              "%d: PLAY did not start a fresh lesson", n);
        int pitch = q.notes[0].pitch;
        unsigned octave = board.lit_buttons & ((1u << OCTAVE_UP) | (1u << OCTAVE_DOWN));
        int high = !!(octave & (1u << OCTAVE_UP));
        press_button(high ? OCTAVE_DOWN : OCTAVE_UP);
        press_button(high ? OCTAVE_UP : OCTAVE_DOWN);
        CHECK((board.lit_buttons & ((1u << OCTAVE_UP) | (1u << OCTAVE_DOWN))) == octave,
              "%d: octave failed to return", n);
        hold_button(SEL);
        board_run(50);
        release_button(SEL);
        press_button(HOME);
        turn_knob(SELECT, -1);
        turn_knob(K1, 1);
        CHECK(chosen_lesson() == (n + 8) % LESSONS + 1, "%d: wrong dial position", n);
        press_button(HOME);
        CHECK(chosen_lesson() == n, "%d: HOME lost the current lesson", n);
        press_button(PLAY);
        q = await_music();
        CHECK(q.notes[0].pitch == pitch && !dots() && hearts() == HEARTS,
              "%d: browse or resume changed the question", n);
        for (int miss = 0; miss < HEARTS; miss++) {
            if (miss) q = await_music();
            play_wrong_key(&q);
            CHECK(hearts() == HEARTS - miss - 1, "%d: miss %d", n, miss + 1);
        }
        await("Try again");
        check_history(n - 1);
        board_run(1000);
        press_button(PLAY);
        q = await_music();
        CHECK(remembered().attempt.lesson == n && hearts() == HEARTS && !dots(),
              "%d: retry", n);
        press_button(HOME);
        hold_button(PLAY);
        board_run(1200);
        release_button(PLAY);
        q = await_music();
        CHECK(remembered().attempt.lesson == n && hearts() == HEARTS && !dots(),
              "%d: long press after a retry", n);
        if (n % 2) play_wrong_key(&q);
        else play_answer(&q);
        for (int step = 0; step < 26 && !has_passed(); step++) {
            board_run(1100);
            if (has_passed()) break;
            q = await_music();
            play_answer(&q);
            forget_sounds();
        }
        CHECK(has_passed(), "%d: no result after the last key", n);
        if (!has_passed()) return;
        CHECK(!!find_label("Course complete") == (n == LESSONS), "%d: wrong result", n);
        check_history(n);
        board_run(1500);
        if (n % 10 == 0 || n == LESSONS) {
            board_start(0);
            CHECK(chosen_lesson() == n % LESSONS + 1, "%d: wrong lesson after restart", n);
            check_history(n);
        }
        forget_sounds();
    }
    check_history(LESSONS);
}

int main(void)
{
    course();
    printf("%d lessons on one save with failure, retry and alternating perfect results\n", LESSONS);
    return report("continuous course");
}
