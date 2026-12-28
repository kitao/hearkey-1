/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Repeat each panel action while the question sounds and while the player
 * thinks, in every lesson. Follow the other states in Lesson 1. Start afresh
 * so that an action cannot change the starting point of the next one.
 */
#include "groups.h"
#include "learner.h"
#include "rules.h"

enum Place { LIST, EXAMPLE, MUSIC, TURN, CHIME, BUZZ, CORRECTION, PAUSE, LOST, WON };
enum Action { TAP, HOLD, BACK, REFERENCE, ONE, TEN, DOWN, UP };

static const char *const places[] = {
    "list", "example", "music", "turn", "chime", "buzz", "correction", "pause", "failure", "success"
};
static const char *const actions[] = {
    "PLAY", "held PLAY", "HOME", "SEL", "SELECT", "KNOB 1", "OCT-", "OCT+"
};

static void reach(int lesson, enum Place place)
{
    board.now = 0;
    if (place == LIST) {
        board_start(1);
        return;
    }
    if (place == EXAMPLE) {
        open_lesson(lesson);
        board_run(4100); /* After the opening chords and the reference. */
        CHECK(find_label("Example ") && sounding_notes(), "the example is not playing");
        return;
    }
    begin_lesson(lesson);
    if (place == MUSIC) {
        await_music();
        board_run(100);
    } else if (place == TURN) {
        await_turn();
    } else if (place == CHIME || place == PAUSE) {
        answer_next();
        CHECK(find_label("Correct"), "no confirmation");
        if (place == PAUSE) {
            await_turn();
            press_button(HOME);
            CHECK(find_label("Resume"), "no pause after the first answer");
        }
    } else if (place == BUZZ || place == CORRECTION) {
        miss_next();
        if (place == CORRECTION) board_run(AFTER_WRONG_KEY + 70);
        CHECK(find_label("Wrong note"), "no explanation");
        if (place == CORRECTION) CHECK(board.lit_keys, "the correction is not playing");
    } else if (place == LOST) {
        for (int i = 0; i < FULL_HEARTS; i++) miss_next();
        await("Lesson failed");
        board_run(UNREAD);
    } else {
        complete_lesson();
    }
}

static int reference_sounds(void)
{
    for (int i = 0; i < PITCHES; i++)
        if (board.sounding[REFERENCE_TRACK][i]) return 1;
    return 0;
}

#define EXPECT(condition) \
    CHECK((condition), "lesson %d: %s during %s", lesson, actions[action], places[place])

/* Answer the same question after the gesture. Leaving and returning
 * uses a hearing when one remains, just like a replay. */
static void finish_turn(int lesson, enum Place place, enum Action action,
                        const struct Question *before)
{
    if (action == ONE) press_button(HOME);
    if (action == ONE || action == BACK) {
        EXPECT(chosen_lesson() == lesson && find_label("Resume"));
        press_button(PLAY);
    }
    int replay = action == ONE || action == BACK || action == TAP || action == HOLD;
    int extra = replay && lessons[lesson].hearings != 1;
    await_turn();
    EXPECT(find_label("Q1/12") && !dots() && hearts() == FULL_HEARTS);
    EXPECT(remembered().attempt.hearings == 1 + extra);
    play_answer(before);
    struct Attempt next = remembered().attempt;
    EXPECT(next.lesson == lesson && !next.misses && next.passed + next.round == 1);
    check_screen();
}

static void try_control(int lesson, enum Place place, enum Action action)
{
    reach(lesson, place);
    check_screen();
    int open = place == MUSIC || place == TURN;
    struct Question before;
    if (open) before = question_due();
    int selection = chosen_lesson(), lives = hearts(), passed = dots();
    if (action == TAP || action == HOLD) {
        hold_button(PLAY);
        if (action == HOLD) board_run(1050);
        release_button(PLAY);
        EXPECT(!chosen_lesson());
        if (place == PAUSE && action == TAP) {
            EXPECT(dots() == 1 && find_label("Q2/12"));
        } else if (place == LIST || place == LOST || place == WON || place == PAUSE) {
            EXPECT(find_label("Example ") && remembered().attempt.lesson == (place == WON ? 2 : 1));
        } else if (place == EXAMPLE && example_count(&lessons[lesson]) > 1) {
            EXPECT(find_label("Example 2 of ") && !find_label("Q1/"));
            EXPECT(hearts() == FULL_HEARTS && !dots() && !remembered().attempt.hearings);
        } else if (place == CHIME || place == CORRECTION) {
            EXPECT(find_label(place == CHIME ? "Q2/12" : "Q2/13"));
        } else if (place == BUZZ) {
            EXPECT(find_label("Wrong note") && hearts() == 2);
        } else {
            EXPECT(find_label("Q1/12") && !dots() && hearts() == FULL_HEARTS);
            if (!open || lessons[lesson].hearings != 1) EXPECT(board.lit_buttons >> PLAY & 1);
            else EXPECT(find_label("No more hearings"));
        }
    } else if (action == BACK || action == ONE || action == TEN) {
        if (action == BACK) {
            press_button(HOME);
            EXPECT(chosen_lesson() == (place == WON ? 2 : lesson));
        } else if (action == ONE) {
            turn_knob(SELECT, 1);
            EXPECT(chosen_lesson() == lesson % LESSONS + 1);
        } else {
            turn_knob(K1, 1);
            EXPECT(chosen_lesson() == (selection ? 11 : 0));
        }
        if (chosen_lesson()) EXPECT(!board.lit_keys && !sounding_notes());
    } else if (action == REFERENCE) {
        hold_button(SEL);
        board_run(50);
        EXPECT(reference_sounds() == (place == MUSIC || place == TURN || place == CHIME));
        release_button(SEL);
        board_run(50);
        EXPECT(!reference_sounds());
    } else {
        int button = action == UP ? OCTAVE_UP : OCTAVE_DOWN;
        press_button(button);
        EXPECT(board.lit_buttons >> button & 1);
        press_button(action == UP ? OCTAVE_DOWN : OCTAVE_UP);
        EXPECT(!(board.lit_buttons & ((1 << OCTAVE_UP) | (1 << OCTAVE_DOWN))));
    }
    if (action == REFERENCE || action == DOWN || action == UP || (action == TEN && !selection))
        EXPECT(hearts() == lives && dots() == passed && chosen_lesson() == selection);
    check_screen();
    if (open) finish_turn(lesson, place, action, &before);
}

static void try_controls(int group, int groups)
{
    for (int place = LIST; place <= WON; place++) {
        int last = place == MUSIC || place == TURN ? LESSONS : 1;
        for (int lesson = 1 + group; lesson <= last; lesson += groups)
            for (int action = TAP; action <= UP; action++) try_control(lesson, place, action);
    }
}

int main(void)
{
    return run_groups("controls", 4, try_controls);
}
