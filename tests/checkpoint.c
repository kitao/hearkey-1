/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * A separate build of the program with two sections of six answers each.
 */
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "learner.h"
#include "rules.h"

static void start(int position)
{
    board_start(1);
    CHECK(chosen_lesson() == 409, "the trial starts in %d", chosen_lesson());
    CHECK(find_label("3 hearts per half") && !find_label("KNOB 1"), "wrong trial controls");
    CHECK(find_label(PLUS_MINUS "1 lesson") && !find_label("HOME"), "unnamed trial step");
    turn_knob(K1, 1);
    CHECK(chosen_lesson() == 409, "the small list still jumps by ten");
    turn_knob(SELECT, position);
    CHECK(chosen_lesson() == lesson_at(position), "unexpected lesson %d", chosen_lesson());
    const struct Label *step = find_label(PLUS_MINUS "1 lesson"), *back = find_label("HOME");
    CHECK(step && (position ? back && back->y > step->y && find_label("Back") : !back),
          "trial step or way back missing");
    check_screen();
    press_button(PLAY);
    while (find_label("Example ")) {
        board_run(UNREAD);
        press_button(PLAY);
    }
}

static void right(void)
{
    int before = 0;
    for (int i = 0; i < 2; i++) {
        forget_sounds();
        struct Question q = await_music();
        before = dots();
        play_answer(&q);
        if (dots() > before) break;
    }
    CHECK(dots() == before + 1, "a complete answer did not add a dot");
    check_screen();
    board_run(UNREAD);
}

static void fail_section(int back)
{
    for (int n = FULL_HEARTS; n; n--) {
        forget_sounds();
        struct Question q = await_music();
        CHECK(hearts() == n, "expected %d hearts, saw %d", n, hearts());
        play_wrong_key(&q);
        CHECK(hearts() == n - 1, "no immediate cost");
        board_run(700);
        press_button(PLAY);
    }
    await(back ? "Section failed" : "Lesson failed");
    CHECK(find_label(back ? "Retry last 6" : "Try again"), "wrong retry action");
    check_screen();
    board_run(UNREAD);
}

static void back_half(int position, int errors)
{
    start(position);
    for (int i = 0; i < 4; i++) right();
    for (int i = 0; i < errors; i++) {
        struct Question q = await_music();
        play_wrong_key(&q);
        board_run(700);
        press_button(PLAY);
    }
    right();
    struct Question sixth = await_music();
    play_answer(&sixth);
    if (sixth.parts == 2) {
        await_music();
        CHECK(!remembered().checkpoint.passed, "one part saved the checkpoint");
        press_button(HOME);
        board_start(0);
        press_button(PLAY);
        struct Question last = await_music();
        CHECK(last.is_second_part && dots() == 5, "lost the first part");
        play_answer(&last);
    }
    CHECK(find_label("First 6 complete") && hearts() == 3, "no new section");
    board_run(UNREAD);
    struct Question seventh = await_music();
    struct Attempt checkpoint = remembered().checkpoint;
    CHECK(checkpoint.passed == 6 && checkpoint.misses == errors, "wrong checkpoint");
    struct Deck deck = deck_of(&checkpoint);
    for (int n = 0; n < 2; n++) {
        if (!n) for (int i = 0; i < 5; i++) right();
        fail_section(1);
        if (!errors && !n) save_position(lesson_at(position), "retry", -1);
        if (errors && n) save_position(lesson_at(position), "repeat", -1);
        if (n) {
            board_start(0);
            CHECK(find_label("Retry last 6"), "the retry vanished on reload");
            turn_knob(SELECT, 1);
            CHECK(find_label("Lose place in "), "no warning before leaving the checkpoint");
            press_button(HOME);
            check_screen();
        }
        press_button(PLAY);
        struct Question again = await_music();
        struct Attempt resumed = remembered().attempt;
        CHECK(dots() == 6 && hearts() == 3 && !resumed.round, "wrong restart position");
        CHECK(resumed.seed == checkpoint.seed && resumed.variation, "wrong seed on restart");
        CHECK(is_same_key(resumed.key, checkpoint.key), "the song lost its key");
        struct Deck restored = deck_of(&resumed);
        CHECK(deck.count == restored.count && !memcmp(deck.slots, restored.slots, deck.count),
              "an outstanding return or a remaining slot moved");
        CHECK(memcmp(&seventh, &again, sizeof again), "exactly the same music on retry");
        seventh = again;
    }
    for (int i = 0; i < 6; i++) right();
    CHECK(has_passed() && !find_label("Perfect"), "a retry earned a perfect result");
    struct Progress done = remembered();
    CHECK(is_finished_lesson(&done, done.attempt.lesson) &&
          !is_perfect_lesson(&done, done.attempt.lesson), "wrong saved credit");
    if (errors) save_position(lesson_at(position), "finished", -1);
}

/* The trial refills the hearts at six. The unfinished work still belongs to this attempt. */
static void missed_fifth(int position, int miss_second)
{
    start(position);
    for (int i = 0; i < 4; i++) right();
    struct Question original = await_music();
    struct Attempt before = remembered().attempt;
    int slot = slot_due(&before);
    struct Question second;
    if (miss_second) {
        CHECK(original.parts == 2, "no second part");
        play_answer(&original);
        second = await_music();
        play_wrong_key(&second);
    } else play_wrong_key(&original);
    right();
    right();
    CHECK(dots() == CHECKPOINT && hearts() == FULL_HEARTS, "not at the second half");
    fail_section(1);
    board_start(0);
    press_button(PLAY);
    for (int i = CHECKPOINT; i < ALL_DOTS; i++) {
        struct Question next = await_music();
        struct Attempt attempt = remembered().attempt;
        if (slot_due(&attempt) == slot) {
            check_transposed_return(lesson_at(position), &original, &next);
            if (miss_second) {
                play_answer(&next);
                struct Question chords = await_music();
                check_transposed_return(lesson_at(position), &second, &chords);
            }
            return;
        }
        right();
    }
    CHECK(0, "lesson %d lost the fifth question", lesson_at(position));
}

int main(void)
{
    board_start(1);
    for (int i = 0; i < 6; i++) {
        CHECK(chosen_lesson() == lesson_at(i), "the trial has another lesson");
        turn_knob(SELECT, 1);
    }
    for (int i = 0; i < COURSE_SIZE; i++) {
        start(i);
        for (int n = 0; n < 5; n++) right();
        fail_section(0);
        save_position(lesson_at(i), "early", -1);
        press_button(PLAY);
        await_music();
        CHECK(!dots() && hearts() == 3, "a checkpoint before six successes");
        for (int n = 0; n < 12; n++) right();
        CHECK(find_label("Perfect"), "a clean run was not perfect");
        struct Progress done = remembered();
        CHECK(is_perfect_lesson(&done, lesson_at(i)), "no saved perfect credit");
        save_position(lesson_at(i), "perfect", -1);
        for (int errors = 0; errors <= 2; errors += 2) {
            start(i);
            for (int n = 0; n < 5; n++) right();
            for (int n = 0; n < errors; n++) miss_next();
            save_final_key(lesson_at(i), errors ? "mixed" : "sixth");
        }
        back_half(i, 0);
        back_half(i, 2);
        if (lessons[lesson_at(i)].kind == SUBJECT) {
            missed_fifth(i, 0);
            if (rounds_in(&lessons[lesson_at(i)], 0) == 2) missed_fifth(i, 1);
        }
    }
    return report("checkpoint");
}
