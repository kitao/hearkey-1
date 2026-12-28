/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Tries the buttons and knobs, reads the words beside them and listens to what sounds
 * around a question.
 */
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "hearkey/composer.h"
#include "hearkey/cues.h"
#include "learner.h"
#include "rules.h"

enum { MOMENT = 300, LONG = 3000, MAX_WAY = 6 };

/* Lessons that show something of their own. */
static const char TWO_NOTES[] = "Seconds to Fourths #2";
static const char DEGREES[] = "Scale Degrees #3";
static const char MINOR_DEGREES[] = "Minor Scale #2";
static const char ANY_KEY[] = "Two Notes #13";
static const char TWO_BASSES[] = "Bass Motion #2";
static const char TRIAD[] = "Triads #2";
static const char HOME_NOTE[] = "Finding the Tonic #2";
static const char TWO_PARTS[] = "Melody and Bass #2";
static const char SONG_MELODY[] = "Song Melody #1";
static const char NEW_KEY[] = "Related Keys #1";

static void begin(const char *title)
{
    begin_lesson(number_of(title));
}

static int only_sound_is(int track, int pitch)
{
    return sounding_notes() == 1 && board.sounding[track][pitch];
}

static int is_lit(int pitch)
{
    return board.lit_keys >> (pitch - LOWEST_KEY) & 1;
}

/* The notes of the answer that have turned green. */
static int right_notes(void)
{
    int count = 0;
    for (int i = 0; i < canvas_label_count(); i++) {
        const struct Label *label = &canvas_labels()[i];
        count += label->color == ACCENT && !strcmp(label->text, NOTE);
    }
    return count;
}

/* Since forget_sounds. */
static int tones_on(int track)
{
    int count = 0;
    for (int i = 0; i < board.tone_count; i++) count += board.tones[i].track == track;
    return count;
}

/* The list. */

static void test_list(void)
{
    board_start(1);
    CHECK(chosen_lesson() == 1, "a new board begins with lesson %d", chosen_lesson());
    CHECK(!find_label("HOME"), "HOME leads nowhere");
    turn_knob(SELECT, -1);
    CHECK(chosen_lesson() == LESSONS, "the list is no ring");
    CHECK(find_label("HOME") && find_label("Back"), "the way back is not shown");
    const struct Label *one = find_label(PLUS_MINUS "1"), *ten = find_label(PLUS_MINUS "10 lessons");
    const struct Label *back = find_label("HOME");
    CHECK(one && ten && back && !strcmp(one->text, PLUS_MINUS "1") &&
          one->x == ten->x && one->y < ten->y &&
          back->y == one->y && back->x >= one->x + canvas_width(one->text) + CELL_WIDTH,
          "the two dial steps and HOME are hard to tell apart");
    check_screen();
    turn_knob(SELECT, 1);
    turn_knob(K1, 2);
    CHECK(chosen_lesson() == 21, "K1 does not turn ten lessons");
    press_button(HOME);
    CHECK(chosen_lesson() == 1, "HOME does not return to the next lesson");
}

/* The instrument may be shared. Explain why it opened at a later lesson
 * even when the previous learner only heard an example. */
static void test_last_example(void)
{
    board_start(1);
    CHECK(!find_label("Last "), "a new board already has a last lesson");
    turn_knob(SELECT, 4);
    CHECK(chosen_lesson() == 5 && !find_label("Last "), "turning SELECT started a lesson");
    press_button(PLAY);
    CHECK(find_label("Example "), "no example in 5");
    press_button(HOME);
    for (int reboot = 0; reboot < 2; reboot++) {
        if (reboot) board_start(0);
        CHECK(chosen_lesson() == 5 && find_label("Last 5") && find_label("Start") &&
              !find_label("Resume"), "lesson 5 is unexplained after %d restarts", reboot);
        CHECK(!remembered().attempt.hearings, "the example spent a hearing");
        check_screen();
    }
    turn_knob(SELECT, 1);
    CHECK(find_label("Last 5") && chosen_lesson() == 6, "browsing moved the last lesson");
    press_button(PLAY);
    board_start(0);
    CHECK(chosen_lesson() == 6 && find_label("Last 6"), "new example lost on power-off");
}

/* Join the two actual rows. A missing word must fail even when the margins look fine. */
static void check_title(int lesson, int y, enum Color color)
{
    char number[12], title[2 * MAX_COLUMNS + 2] = "";
    int numbered = 0;
    snprintf(number, sizeof number, "%d", lesson);
    for (int i = 0; i < canvas_label_count(); i++) {
        const struct Label *label = &canvas_labels()[i];
        if (label->y != y && label->y != y + 19) continue;
        if (y == 12 && label->color == MUTED) continue; /* Choices during play. */
        if (label->color == NUMBER) {
            CHECK(!numbered, "two numbers in lesson %d", lesson);
            numbered = label->y == y && label->x == 24 && !strcmp(number, label->text);
            continue;
        }
        if (label->x == 12 && label->color == CONTROL && !strcmp(label->text, CURSOR)) continue;
        CHECK(label->color == color && color != NUMBER, "unexpected label in lesson %d", lesson);
        if (title[0]) strcat(title, " ");
        strncat(title, label->text, sizeof title - strlen(title) - 1);
    }
    CHECK(numbered && !strcmp(title, lessons[lesson].title), "lesson %d reads %s", lesson, title);
    check_screen();
}

static void test_whole_scale(void)
{
    const int lesson[] = {5, 6, 45, 52};
    for (int i = 0; i < 4; i++) {
        begin_lesson(lesson[i]);
        struct Question question = await_music();
        CHECK(find_label("All 7 notes"), "lesson %d: range missing", lesson[i]);
        play_wrong_key(&question);
        CHECK(find_label("All 7 notes"), "lesson %d: range lost after miss", lesson[i]);
    }
}

static void test_titles(void)
{
    board_start(1);
    for (int lesson = 1; lesson <= LESSONS; lesson++) {
        const struct Label *cursor = find_label(CURSOR);
        CHECK(cursor, "lesson %d has no cursor", lesson);
        int first = lesson == 1 ? 1 : lesson == LESSONS ? LESSONS - 2 : lesson - 1;
        for (int i = first; i < first + 3; i++) {
            int y = 37 + (i - first) * 37;
            if (i == lesson) CHECK(cursor && cursor->y == y, "cursor on another row in %d", i);
            check_title(i, y, i == lesson ? INK : FAINT);
        }
        CHECK(find_label(has_checkpoint(lesson) ? "6+6 right," : "12 right,") &&
              find_label("hearts"), "lesson %d has no clear cost or goal", lesson);
        turn_knob(SELECT, 1);
    }
    for (int lesson = 1; lesson <= LESSONS; lesson++) {
        open_lesson(lesson);
        check_title(lesson, 12, INK);
    }
}

static void test_warnings(void)
{
    int lesson = number_of(TWO_NOTES);
    begin(TWO_NOTES);
    answer_next();
    turn_knob(SELECT, -1);
    CHECK(chosen_lesson() == lesson - 1, "one step back from %d is %d", lesson, chosen_lesson());
    CHECK(find_label("Paused") && !find_label(RING), "paused lesson needs only a heading");
    CHECK(find_label("Lose place in 9"), "nothing warns that the lesson under way ends");
    check_screen();
    turn_knob(SELECT, 1);
    CHECK(find_label("Hold") && find_label("Restart"), "starting over is not offered");
    check_screen();
}

static void test_leaving(void)
{
    open_lesson(2);
    board_run(MOMENT);
    press_button(HOME);
    CHECK(chosen_lesson() == 2, "HOME does not lead to the list");
    CHECK(!sounding_notes() && !board.lit_keys, "the example goes on in the list");
}

static void test_keyboard_in_list(void)
{
    open_lesson(1);
    complete_lesson();
    press_button(HOME);
    CHECK(!find_label("Paused"), "a finished lesson is paused");
    board.cue_steps_back = 0;
    strike(MIDDLE_C);
    CHECK(only_sound_is(KEYBOARD_TRACK, MIDDLE_C), "the keyboard is silent in the list");
    CHECK(board.cue_steps_back == 1, "a cue would cover the key");
    let_go(MIDDLE_C);
    CHECK(!sounding_notes(), "the note goes on without its key");
}

/* SELECT leads back to the list and starts from the lesson on the screen, also when that
 * one is complete and the next one is due. */
static void test_knobs_in_lesson(void)
{
    open_lesson(4);
    turn_knob(K1, 1);
    CHECK(!chosen_lesson() && find_label("Listen first"), "K1 leaves the lesson");
    await_turn();
    turn_knob(K1, -1);
    CHECK(is_turn(), "K1 leaves an open question");
    open_lesson(1);
    complete_lesson();
    turn_knob(SELECT, 1);
    CHECK(chosen_lesson() == 2, "one step from lesson 1 is not lesson 2");
}

/* PLAY. */

static void test_play_button(void)
{
    begin(TWO_NOTES);
    CHECK(find_label("Listen first") && find_label("Skip"), "the example is not announced");
    CHECK(board.lit_buttons >> PLAY & 1, "PLAY is dark during the example");
    press_button(PLAY);
    CHECK(find_label("Listen first"), "a second press on PLAY takes the key away");
    board_run(UNREAD);
    press_button(PLAY);
    board_run(MOMENT);
    CHECK(find_label("Answer anytime") && find_label("Hear again"), "PLAY does not skip");
    CHECK(sounding_notes(), "the example is silent");
    press_button(PLAY);
    struct Question question = await_turn();
    CHECK(remembered().attempt.hearings == 2, "PLAY during the example does not replay");
    CHECK(find_label("Hear again"), "PLAY does not offer the example again");
    play_key(question.notes[0].pitch);
    CHECK(find_label(NOTE), "the first note leaves no mark");
    CHECK(find_label("Hear again"), "the label changes during the answer");
    press_button(PLAY);
    CHECK(find_label("Answer anytime") && find_label(NOTE), "the answer starts over");
    CHECK(find_label("Hear again") && !find_label("Skip"), "replay changed the offer");
    CHECK(hearts() == FULL_HEARTS, "hearing again costs a heart");
    play_key(question.notes[1].pitch);
    await("Compare with Do");
}

static void test_skipping_the_answer(void)
{
    begin(TWO_NOTES);
    miss_next();
    CHECK(find_label("Hear the answer") && find_label("Skip"), "the answer is not announced");
    for (int i = 0; i < 6; i++) {
        press_button(PLAY);
        CHECK(board.cue == WRONG_CUE && find_label("Wrong note"), "PLAY cuts off the buzzer");
        board_run(80);
    }
    board_run(MOMENT);
    press_button(PLAY);
    CHECK(find_label("Compare with Do"), "PLAY does not go on to the next question");
    CHECK(hearts() == 2 && !dots(), "PLAY leaves %d hearts and %d dots", hearts(), dots());
}

/* A second press on PLAY that was meant for the answer does not take the result away. */
static void test_result_after_two_presses(void)
{
    begin(TWO_NOTES);
    for (int i = 0; i < FULL_HEARTS; i++) miss_next();
    board_run(700);
    press_button(PLAY);
    press_button(PLAY);
    CHECK(find_label("Lesson failed"), "nobody sees the result");
    board_run(UNREAD);
    press_button(PLAY);
    CHECK(!find_label("Lesson failed"), "PLAY does not try again");
}

/* A lesson with limited hearings offers no more than it has. The lost one stays lost. */
static void test_hearings(const char *title, int hearings)
{
    begin(title);
    for (int heard = 1; heard < hearings; heard++) {
        await_turn();
        CHECK(find_label("One more time"), "%s: hearing %d is not offered", title, heard + 1);
        press_button(PLAY);
        CHECK(find_label("Answer anytime"), "%s: no hearing %d", title, heard + 1);
    }
    press_button(PLAY);
    board_run(MOMENT);
    press_button(PLAY);
    CHECK(sounding_notes(), "%s: PLAY cuts the last hearing short", title);
    await_turn();
    CHECK(find_label("Answer anytime"), "%s: no invitation to answer after the last hearing", title);
    CHECK(find_label("No more hearings") && !find_label("PLAY"), "%s: PLAY has an offer", title);
    press_button(PLAY);
    CHECK(is_turn() && find_label("Answer anytime") && !sounding_notes(),
          "%s: PLAY changed the last turn", title);
    answer_next();
    CHECK(dots() == 1 || find_label("Part 1 "), "%s: PLAY has spoiled the answer", title);
}

/* The last hearing keeps the same answer. */
static void test_last_hearing(void)
{
    begin("Melody Review #1");
    struct Question question = await_turn();
    play_key(question.notes[0].pitch);
    CHECK(find_label("One more time"), "the hearing offer changed after a key");
    check_screen();
    press_button(PLAY);
    CHECK(find_label("One more time") && !find_label("Skip"), "last replay says skip");
    await_turn();
    CHECK(right_notes() == 1 && find_label("No more hearings"), "a replay loses a right note");
}

/* No pause restores a spent hearing. */
static void test_hearings_after_pauses(void)
{
    begin("J-pop Melody #1");
    struct Question question = await_turn();
    for (int i = 0; i < 2; i++) {
        press_button(HOME);
        press_button(PLAY);
        CHECK(is_turn() && !sounding_notes(), "pause %d brings another hearing", i + 1);
    }
    check_screen();
    play_key(question.notes[0].pitch);
    press_button(HOME);
    press_button(PLAY);
    CHECK(find_label(NOTE), "a pause takes a right note away");
    play_key(question.notes[1].pitch);
    board_start(0);
    press_button(PLAY);
    CHECK(right_notes() == 2, "switching off takes a note away");
    for (int i = 2; i < question.note_count; i++) play_key(question.notes[i].pitch);
    CHECK(dots() == 1, "the silent question takes no answer");
}

/* The notes that were right stay where the learner had them, also when the question is heard once
 * more after the pause. */
static void test_answer_after_pause(void)
{
    begin(TWO_NOTES);
    struct Question question = await_turn();
    press_button(OCTAVE_UP);
    play_key(question.notes[0].pitch + OCTAVE);
    press_button(HOME);
    press_button(PLAY);
    question = await_music();
    CHECK(find_label("OCT+1") && right_notes() == 1, "a pause changes the answer");
    play_key(question.notes[1].pitch + OCTAVE);
    CHECK(dots() == 1, "the answer cannot be finished after a pause");
}

/* The music may leave its key or not. The way into the next hearing is always the same. */
static void test_introduction_of_replay(void)
{
    begin("Direct Modulation #1");
    for (int i = 0; i < ALL_DOTS; i++) {
        struct Question question = await_turn();
        forget_sounds();
        press_button(PLAY);
        await_turn();
        CHECK(!tones_on(GUIDE_TRACK), "the introduction tells that the key has changed");
        CHECK(board.tones[0].pitch == reference_pitch(&question), "the tonic does not come first");
        answer_next();
    }
}

/* What is stopped before its first note was not heard. */
static void test_leaving_the_introduction(void)
{
    begin("J-pop Melody #1");
    for (int i = 0; i < 5; i++) {
        board_run(MOMENT);
        CHECK(find_label("Skip"), "the introduction is over");
        press_button(HOME);
        press_button(PLAY);
    }
    board_run(UNREAD);
    press_button(PLAY);
    board_run(MOMENT);
    CHECK(find_label("Answer anytime") && sounding_notes(), "the music was lost unheard");
}

/* A review asks for two phrases in one question. The second does not count before it sounds. */
static void test_second_phrase(void)
{
    begin("Chord Review #1");
    struct Question first = await_turn();
    play_answer(&first);
    CHECK(find_label("Part 1 of 2 right"), "the first phrase is not confirmed");
    await_end_of("Part 1 of 2 right");
    struct Question second = question_due();
    CHECK(find_label("Compare with ") || find_label("New key: "),
          "the second phrase begins at once");
    play_wrong_key(&second);
    CHECK(hearts() == FULL_HEARTS, "a key in the introduction costs a heart");
    second = await_music();
    play_wrong_key(&second);
    CHECK(hearts() == FULL_HEARTS - 1, "a wrong key in the second phrase is free");
}

/* The sound of a new subject. */

/* The name of the reference is not one of the example. */
static int has_name(void)
{
    int count = 0;
    for (int i = 0; i < canvas_label_count(); i++) count += canvas_labels()[i].color == PITCH;
    return count && !find_label("Do = ");
}

static void check_choices(int lesson)
{
    const char *expected[] = {"Do", "Mi", "Sol"};
    int count = 0;
    for (int i = 0; i < canvas_label_count(); i++) {
        const struct Label *label = &canvas_labels()[i];
        if (label->y != 31 || label->color != MUTED) continue;
        int found = 0;
        for (int j = 0; j < 3; j++)
            if (!strcmp(label->text, expected[j])) found |= 1 << j;
        CHECK(found && !(count & found), "lesson %d: unexpected choice", lesson);
        count |= found;
    }
    CHECK(count == 7, "lesson %d: incomplete choices", lesson);
}

/* The reference is the only note on the requested track before the question. */
static void test_single_attack(int lesson, int voice)
{
    open_lesson(lesson);
    check_choices(lesson);
    for (int n = -1; n <= 12; n++) {
        struct Question question;
        if (n <= 0) {
            await(n < 0 ? "Example 1 of 2" : "Example 2 of 2");
            await("Hear the way home");
        }
        else question = await_turn();
        check_choices(lesson);
        uint32_t target = 0, backing = 0;
        for (int i = 0; i < board.tone_count; i++) {
            const struct Tone *tone = &board.tones[i];
            if (tone->track == voice) target = tone->start;
            else if (!backing && tone->track < VOICES) backing = tone->start;
        }
        int gap = (int)backing - (int)target;
        CHECK(target && backing && gap >= (n <= 4 ? 70 : -10) && gap <= (n <= 4 ? 90 : 10),
              "lesson %d, question %d: backing starts %d ms after the target", lesson, n, gap);
        forget_sounds();
        if (n > 0) play_answer(&question);
    }
}

static void test_presentation(void)
{
    open_lesson(1);
    CHECK(find_label("Example 1 of 2") && find_label("Skip"), "the example is not announced");
    CHECK(find_label("Get 12 right") && !find_label("Q1/"), "the example looks like a question");
    check_screen();
    for (int i = 0; i < 5; i++) play_key(MIDDLE_C + i);
    CHECK(hearts() == FULL_HEARTS && find_label("Example "), "the example is a question");
    await("Compare with Do");
    CHECK(is_lit(MIDDLE_C), "the first tonic of all is dark");
    for (int time = 0; time < 4 * LONG && !has_name(); time += 10) board_run(10);
    CHECK(board.lit_keys, "the note of the example is not lit");
    await("Hear the way home");
    CHECK(find_label("Listen first"), "the way home of the example is taken for an answer");
    check_screen();
    await("Answer anytime");
    complete_lesson();
    board_start(0);
    turn_knob(SELECT, -1);
    struct Progress credit = remembered();
    CHECK(chosen_lesson() == 1 && is_perfect_lesson(&credit, 1), "lost the first player's credit");
    CHECK(!find_label(HEART) && find_label("Last 1"), "a score appeared beside the title");
    press_button(PLAY);
    CHECK(find_label("Example 1 of 2") && find_label("Skip"),
          "a second player cannot learn from the opening example");
    board_run(UNREAD);
    press_button(PLAY);
    CHECK(find_label("Example 2 of 2") && find_label("Skip"), "second example missing");
    board_run(80);
    press_button(PLAY);
    CHECK(!find_label("Example "), "second skip ignored");
    await_turn();
    CHECK(find_label("Q1/12") && remembered().attempt.hearings == 1, "skip used a hearing");
    press_button(HOME);
    press_button(PLAY);
    CHECK(find_label("Q1/12") && !find_label("Example "), "resume restarted the example");
    press_button(HOME);
    hold_button(PLAY);
    board_run(1050);
    release_button(PLAY);
    CHECK(find_label("Example 1 of 2") && !find_label("Q1/"),
          "a full restart omitted the opening example");
    struct Progress again = remembered();
    CHECK(is_perfect_lesson(&again, 1) && again.bookmark == 2 && !again.attempt.hearings,
          "a restart lost a mark, moved the bookmark or spent a hearing");
}

static int check_way(int pitch, struct Key key);

static void check_mark(const struct Question *question, const char *title, int found, int expected)
{
    await("Hear the answer");
    int classes[MAX_NOTES];
    for (int looks = 0; looks < 1000 && read_names(question, classes) < question->note_count;
         looks++) {
        int mark = marked_name();
        CHECK(mark == -1 || mark == expected, "%s: name %d is marked after %d", title, mark,
              found);
        board_run(MOMENT);
    }
    CHECK(marked_name() == expected, "%s: name %d is marked after %d right keys", title,
          marked_name(), found);
}

/* Each single note finds its way home before the four-note task opens. */
static void test_several_examples(void)
{
    enum { NEW_NOTES = 3 };
    const int degrees[NEW_NOTES] = {3, 6, 10};
    int lesson = number_of("Chromatic Notes #1"), presented = 0;
    open_lesson(lesson);
    struct Attempt start = remembered().attempt;
    for (; presented < NEW_NOTES && find_label("Example "); presented++) {
        char label[32];
        snprintf(label, sizeof label, "Example %d of 4", presented + 1);
        CHECK(find_label(label), "missing %s", label);
        struct Question example;
        compose_example(&example, &start, presented);
        int pitch = example.notes[0].pitch;
        CHECK(example.note_count == 1 && pitch_class(pitch - example.key.tonic) == degrees[presented],
              "wrong pitch in %s", label);
        await("Hear the way home");
        forget_sounds(); /* Leave out the introductory chords on the same track. */
        await_end_of("Hear the way home");
        check_way(pitch, example.key);
    }
    CHECK(presented == NEW_NOTES && find_label("Example 4 of 4"), "%d examples", presented);
    await_end_of("Example ");
    CHECK(find_label("Hear the melody"), "the example did not lead to the question");
    struct Question first = await_turn();
    CHECK(first.note_count == 4 && find_label("Play the melody"), "no switch to four notes");
    for (int i = 0; i < 3; i++) play_key(first.notes[i].pitch);
    CHECK(hearts() == FULL_HEARTS && !dots(), "three right notes are only a prefix");
    play_wrong_key_after(&first, 3);
    CHECK(hearts() == FULL_HEARTS - 1 && !dots(), "one wrong ending after the examples");
    check_mark(&first, "After the examples", 3, 3);
    await_turn();
    CHECK(find_label("Q2/13") && hearts() == FULL_HEARTS - 1, "missed melody is not owed");
    open_lesson(lesson);
    press_button(HOME);
    press_button(PLAY);
    CHECK(find_label("Example "), "the examples are lost by a pause");
}

/* The way home. */

/* The way from each note of the octave, in semitones above the tonic. The degrees above sol rise
 * and the others fall. A raised note first goes on up and a lowered one down. */
static const int8_t WAYS[2][OCTAVE][MAX_WAY] = {
    {{0}, {1, 0}, {2, 0}, {3, 2, 0}, {4, 2, 0}, {5, 4, 2, 0}, {6, 7, 5, 4, 2, 0}, {7, 5, 4, 2, 0},
     {8, 7, 5, 4, 2, 0}, {9, 11, 12}, {10, 9, 11, 12}, {11, 12}},
    {{0}, {1, 0}, {2, 0}, {3, 2, 0}, {4, 5, 3, 2, 0}, {5, 3, 2, 0}, {6, 7, 5, 3, 2, 0},
     {7, 5, 3, 2, 0}, {8, 10, 12}, {9, 10, 12}, {10, 12}, {11, 12}}};

/* Returns whether the way ends above its start. */
static int check_way(int pitch, struct Key key)
{
    const int8_t *way = WAYS[key.is_minor][pitch_class(pitch - key.tonic)];
    int steps = 0;
    for (int i = 0; i < board.tone_count; i++) {
        const struct Tone *tone = &board.tones[i];
        if (tone->track != GUIDE_TRACK) continue;
        CHECK(steps < MAX_WAY && tone->pitch == pitch + way[steps] - way[0],
              "the way from %d has %d at step %d", pitch, tone->pitch, steps);
        steps++;
    }
    CHECK(steps && steps <= MAX_WAY && !pitch_class(way[steps - 1]), "the way from %d stops after %d notes", pitch,
          steps);
    return way[steps - 1] > way[0];
}

/* After a single degree the scale leads to the tonic. */
static void test_way_home(const char *title)
{
    enum { AFTER_CHIME = 650 };
    int rises = 0, falls = 0;
    begin(title);
    for (int i = 0; i < ALL_DOTS; i++) {
        struct Question question = await_turn();
        if (question.parts == 2) {
            play_answer(&question);
            CHECK(find_label("Part 1 of 2 right") && dots() == i,
                  "part one of answer %d earned a premature dot", i);
            question = await_turn();
            CHECK(find_label("2/2"), "missing the second call of answer %d", i);
        }
        int pitch = question.notes[0].pitch;
        int above_tonic = pitch_class(pitch - question.key.tonic);
        play_answer(&question);
        CHECK(find_label("Correct"), "answer %d is not confirmed", i);
        forget_sounds();
        board_run(AFTER_CHIME);
        CHECK(!!find_label("Hear the way home") == !!above_tonic, "the way from %d", pitch);
        CHECK(remembered().attempt.passed == i + 1, "answer %d is not saved after its chime", i);
        if (!above_tonic) continue;
        check_screen();
        await_end_of("Hear the way home");
        int is_rising = check_way(pitch, question.key);
        rises += is_rising;
        falls += !is_rising;
    }
    CHECK(rises && falls, "%d ways rise and %d fall", rises, falls);
}

/* Only a right answer leads home. */
static void test_way_home_after_mistake(void)
{
    const int numbers[] = {1, 2, number_of(DEGREES)};
    for (int i = 0; i < 3; i++) {
        begin_lesson(numbers[i]);
        struct Question q = await_turn();
        struct Instrument voice = q.band.instruments[q.voice];
        play_wrong_key(&q);
        forget_sounds();
        await_end_of("Hear the answer");
        CHECK(board.tone_count == 1 && board.tones[0].track == q.voice &&
                  board.tones[0].pitch == q.notes[0].pitch + OCTAVE * voice.octave,
              "lesson %d: the missed note did not sound alone on its own track", numbers[i]);
        CHECK(!find_label("Hear the way home"), "a mistake earns the walk home");
    }
}

/* The key. */

/* I–V–I before the next example, four tones at a time: two roots an octave apart and a triad
 * around the tonic. The dominant has its major third in minor as well. In a key that is known
 * nothing of it sounds. */
static int is_key_introduced(void)
{
    enum { CHORD_COUNT = 3, TONES = 4 };
    int count = 0, lengths[CHORD_COUNT] = {0};
    forget_sounds();
    struct Question question = await_turn();
    int tonic = question.key.tonic, dominant = tonic - PERFECT_FOURTH;
    int third = question.key.is_minor ? MINOR_THIRD : MAJOR_THIRD;
    const int first[] = {tonic - OCTAVE, tonic, tonic + third, dominant};
    const int second[] = {dominant - OCTAVE, dominant, tonic - 1, tonic + 2};
    const int *const expected[] = {first, second, first};
    uint32_t starts[CHORD_COUNT] = {0};
    int found[CHORD_COUNT] = {0};
    for (int i = 0; i < board.tone_count; i++) {
        const struct Tone *tone = &board.tones[i];
        if (tone->track != GUIDE_TRACK) continue;
        int chord = count / TONES, length = tone->end - tone->start;
        if (chord == CHORD_COUNT) return 0;
        if (count++ % TONES == 0) {
            starts[chord] = tone->start;
            lengths[chord] = length;
        }
        CHECK(tone->start == starts[chord] && length == lengths[chord],
              "%d is not together with chord %d of the introduction", tone->pitch, chord + 1);
        for (int j = 0; j < TONES; j++) found[chord] |= (expected[chord][j] == tone->pitch) << j;
    }
    if (!count) return 0;
    CHECK(count == CHORD_COUNT * TONES, "%d tones introduce the key", count);
    for (int i = 0; i < CHORD_COUNT; i++)
        CHECK(found[i] == (1 << TONES) - 1, "chord %d of the introduction lacks a tone", i + 1);
    CHECK(starts[1] - starts[0] == starts[2] - starts[1], "the introduction has no even beat");
    CHECK(lengths[0] == lengths[1] && lengths[2] > lengths[1],
          "the chords of the introduction last %d, %d and %d", lengths[0], lengths[1],
          lengths[2]);
    return 1;
}

static void test_introduction(void)
{
    begin(TWO_NOTES);
    CHECK(is_key_introduced(), "the first question does not introduce its key");
    answer_next();
    CHECK(!is_key_introduced(), "the same key is introduced again");
    press_button(HOME);
    press_button(PLAY);
    CHECK(is_key_introduced(), "somebody who has been away does not hear the key again");
    begin(ANY_KEY);
    answer_next();
    CHECK(is_key_introduced(), "another key is not introduced");
    begin(MINOR_DEGREES);
    CHECK(is_key_introduced(), "a minor key is not introduced");
}

/* The phrases of a song follow each other. Whoever misses one hears the tonic again. */
/* Whoever skips the answer has not heard where the music goes. */
static void test_introduction_after_skipping(void)
{
    begin(NEW_KEY);
    struct Question question = await_turn();
    while (question.last_key.tonic == question.key.tonic) {
        answer_next();
        question = await_turn();
    }
    play_wrong_key(&question);
    board_run(700);
    press_button(PLAY);
    struct Question next = question_due();
    CHECK(is_key_introduced() == !is_same_key(next.key, question.key),
          "the next key is taken for a known one");
}

/* There is no new introduction between the phrases of a song. On the very
 * first panel after a confirmation the next hearing must already have begun. */
static void test_continuous_song(int lesson)
{
    begin_lesson(lesson);
    int parts = await_turn().parts;
    for (int i = 0; i < parts; i++) {
        answer_next();
        const char *verdict = i + 1 == parts ? "Correct" : "Part 1 of 2 right";
        await(verdict);
        forget_sounds();
        await_end_of(verdict);
        CHECK(find_label("Answer anytime") && !find_label("Skip"),
              "%d after part %d briefly asks the learner to wait", lesson, i + 1);
        CHECK(remembered().attempt.hearings == 1 && board.tone_count,
              "%d after part %d showed the question before the first attack", lesson, i + 1);
        CHECK(find_label("No more hearings") && !find_label("PLAY"),
              "%d after part %d offers another hearing", lesson, i + 1);
    }
}

static void test_song(void)
{
    begin(SONG_MELODY);
    answer_next();
    await("Correct");
    forget_sounds();
    await_end_of("Correct");
    board_run(MOMENT);
    struct Question question = question_due();
    CHECK(find_label("Answer anytime"), "the second phrase has to wait");
    CHECK(board.has_sounded[MELODY][question.notes[0].pitch], "the second phrase does not sound");
    miss_next();
    await("Compare with ");
    question = question_due();
    board_run(MOMENT);
    CHECK(only_sound_is(MELODY, reference_pitch(&question)), "no tonic follows a miss");
}

/* Only the loudness of the voices follows the part to play. */
static int has_same_music(const struct Question *a, const struct Question *b)
{
    int size = a->sound_count * sizeof *a->sounds, other_sounds = 0;
    for (int voice = 0; voice < VOICES; voice++) {
        const struct Instrument *one = &a->band.instruments[voice];
        const struct Instrument *two = &b->band.instruments[voice];
        other_sounds += one->program != two->program || one->octave != two->octave;
    }
    return a->sound_count == b->sound_count && !memcmp(a->sounds, b->sounds, size) &&
           a->beats == b->beats && !other_sounds;
}

/* The second part of a question follows the first without a chime. */
static void test_two_parts(void)
{
    begin(TWO_PARTS);
    struct Question first = await_turn();
    board.cue = 0;
    play_answer(&first);
    CHECK(!board.cue && !dots(), "the first part alone completes the question");
    CHECK(find_label("Part 1 of 2 right"), "nobody says why no dot turns green");
    forget_sounds();
    play_key(first.notes[0].pitch);
    CHECK(!tones_on(KEYBOARD_TRACK), "a key can be tried out between the parts");
    struct Question second = await_music();
    CHECK(second.task != first.task, "the first part is asked twice");
    CHECK(has_same_music(&first, &second), "the second part has other music");
    answer_next();
    CHECK(board.cue && dots() == 1, "both parts do not complete the question");
}

/* The chime and its word stay for a moment. Keys that are struck meanwhile are not taken
 * for the next answer. */
static void test_keys_during_chime(void)
{
    begin(SONG_MELODY);
    answer_next();
    play_key(MIDDLE_C);
    play_key(MIDDLE_C + 1);
    board_run(MOMENT);
    CHECK(find_label("Correct"), "the chime is over");
    await_turn();
    CHECK(hearts() == FULL_HEARTS, "a key of the chime costs a heart");
    CHECK(!find_label(NOTE), "a key of the chime is taken for an answer");
}

/* The learner joins in the tonic of the introduction. The key is struck all the same. */
static void test_playing_along(void)
{
    begin(TWO_NOTES);
    board_run(MOMENT);
    CHECK(board.sounding[GUIDE_TRACK][MIDDLE_C], "the lead-in does not begin with its tonic");
    strike(MIDDLE_C);
    CHECK(board.sounding[KEYBOARD_TRACK][MIDDLE_C] == 1, "the key has no track of its own");
    let_go(MIDDLE_C);
}

/* An open question. */

static int has_sounded(const struct Question *question)
{
    return board.has_sounded[question->sounds[0].voice][question->sounds[0].pitch];
}

static struct Question open_question(const char *title)
{
    begin(title);
    forget_sounds();
    return question_due();
}

/* Whoever knows the answer at once plays it at once, and the example gives way. */
static void test_early_answer(void)
{
    struct Question question = open_question(TWO_NOTES);
    await("Answer anytime");
    board_run(MOMENT);
    CHECK(has_sounded(&question), "the question is open before it sounds");
    play_key(question.notes[0].pitch);
    CHECK(find_label("Answer anytime") && find_label(NOTE), "the example ends with the first key");
    for (int i = 1; i < question.note_count; i++) play_key(question.notes[i].pitch);
    CHECK(find_label("Correct") && dots() == 1, "an early answer is not accepted");
    CHECK(!sounding_notes(), "the example goes on after the answer");
}

/* The notes that were found early still count when the example is over. */
static void test_early_beginning(void)
{
    struct Question question = open_question(TWO_NOTES);
    await("Answer anytime");
    play_key(question.notes[0].pitch);
    await_turn();
    CHECK(find_label(NOTE), "the end of the example takes a note away");
    for (int i = 1; i < question.note_count; i++) play_key(question.notes[i].pitch);
    CHECK(dots() == 1, "an answer that began early is not accepted");
}

/* A wrong key at any moment, from the introduction into the turn. It is free as long as the
 * question has not sounded. After that nobody can look for the answer on the keys. The hearing
 * counts from the same moment on. */
static void test_wrong_key_at_every_moment(void)
{
    enum { STEP = 70, LONGER_THAN_EXAMPLE = 9000 };
    int free_keys = 0, costly_keys = 0;
    for (int moment = 0; moment < LONGER_THAN_EXAMPLE; moment += STEP) {
        struct Question question = open_question(TWO_NOTES);
        board_run(moment);
        int is_heard = has_sounded(&question), hearings = remembered().attempt.hearings;
        CHECK(hearings == is_heard, "at %d there are %d hearings", moment, hearings);
        play_wrong_key(&question);
        CHECK(hearts() == FULL_HEARTS - is_heard, "at %d a wrong key leaves %d hearts", moment,
              hearts());
        free_keys += !is_heard;
        costly_keys += is_heard;
    }
    CHECK(free_keys && costly_keys, "%d keys are free, and %d are not", free_keys, costly_keys);
}

/* Right before the first note a key is free, and from its first moment on it is not. */
static void test_wrong_key_at_first_note(void)
{
    enum { MOST_LOOKS = 1000, LOOK = 10 };
    struct Question question = open_question(TWO_NOTES);
    int looks = 0;
    for (; !has_sounded(&question) && looks < MOST_LOOKS; looks++) board_run(LOOK);
    for (int before = 2; before >= 0; before--) {
        question = open_question(TWO_NOTES);
        board_run((looks - before) * LOOK);
        CHECK(!!has_sounded(&question) == !before, "the first note comes at another time");
        /* The simulated finger arrives 2.2 ms into a 10 ms pass. The
         * Workbench delivers its key at the end of the same pass. */
#ifdef TEST_SCANNER
        int counts = before == 0;
#else
        int counts = before <= 1;
#endif
        play_wrong_key(&question);
        CHECK(hearts() == FULL_HEARTS - counts, "%d hearts are left %d looks before the note",
              hearts(), before);
    }
}

/* Whoever hears a question again knows it already, so there is no introduction to try in. */
static void test_wrong_key_in_replay(void)
{
    struct Question question = open_question(TWO_NOTES);
    await_turn();
    press_button(PLAY);
    CHECK(find_label("Answer anytime"), "a replay does not take answers from the beginning");
    play_wrong_key(&question);
    CHECK(hearts() == FULL_HEARTS - 1, "a wrong key in a replay is free");
}

/* The list is no place to try out the answer. */
static void test_pause(void)
{
    struct Question question = open_question(TWO_NOTES);
    await_turn();
    press_button(HOME);
    CHECK(find_label("Paused"), "the list does not say that the lesson waits");
    check_screen();
    strike(question.notes[0].pitch);
    CHECK(!sounding_notes(), "the keys sound while a question waits");
    let_go(question.notes[0].pitch);
    turn_knob(SELECT, 1);
    strike(question.notes[0].pitch);
    CHECK(!sounding_notes(), "the keys sound beside another lesson");
    let_go(question.notes[0].pitch);
    press_button(HOME);
    press_button(PLAY);
    play_wrong_key(&question);
    CHECK(hearts() == FULL_HEARTS - 1, "a wrong key after a pause is free");
}

/* SEL. */

static int sounds_like_reference(const struct Question *q)
{
    struct Instrument voice = q->band.instruments[q->voice];
    return only_sound_is(REFERENCE_TRACK, reference_pitch(q) + voice.octave * OCTAVE) &&
           board.programs[REFERENCE_TRACK] == voice.program && board.levels[REFERENCE_TRACK] == voice.level;
}

static void test_reference(void)
{
    begin(TWO_NOTES);
    board_run(MOMENT);
    CHECK(!board.lit_keys && !find_label(LIT_KEY), "the tonic is lit before it sounds");
    for (int time = 0; time < 4 * LONG && !board.lit_keys; time += 10) board_run(10);
    CHECK(is_lit(MIDDLE_C) && only_sound_is(MELODY, MIDDLE_C),
          "the lamp does not go with the tonic");
    CHECK(find_label("Compare with Do"), "nobody says what the light means");
    check_screen();
    await_music();
    CHECK(is_lit(MIDDLE_C), "the tonic is dark during the example");
    struct Question q = await_turn();
    CHECK(find_label("Do = C"), "the tonic of SEL is not named");
    CHECK(find_label("Compare with Do"), "the reference looks like the answer");
    CHECK(board.lit_keys == 1U << (MIDDLE_C - LOWEST_KEY), "the tonic is not the only lit key");
    hold_button(SEL);
    CHECK(sounds_like_reference(&q), "SEL does not sound the tonic");
    board_run(30); /* Hold past the minimum duration of a brief reference tap. */
    CHECK(sounds_like_reference(&q), "SEL stopped while held");
    release_button(SEL);
    CHECK(!sounding_notes(), "the tonic goes on without SEL");
    CHECK(hearts() == FULL_HEARTS, "SEL costs a heart");
    miss_next();
    hold_button(SEL);
    CHECK(!sounding_notes(), "SEL sounds before the answer");
    release_button(SEL);
    await_turn();
    hold_button(SEL);
    press_button(HOME);
    CHECK(!sounding_notes(), "SEL sounds in the list");
}

/* A shared row still reads "Compare with" and leaves a cell before the part. */
static void check_comparison(void)
{
    const struct Label *start = find_label("Compare");
    if (!start || !strncmp(start->text, "Compare with ", 13)) return;
    int i = (int)(start - canvas_labels());
    if (i + 2 >= canvas_label_count()) {
        CHECK(0, "incomplete comparison");
        return;
    }
    const struct Label *with = start + 1, *note = start + 2;
    const struct Label *part = find_label("1/2");
    if (!part) part = find_label("2/2");
    CHECK(!strcmp(start->text, "Compare") && !strcmp(with->text, "with") &&
          note->text[0] && part && start->y == with->y && with->y == note->y &&
          note->y == part->y && start->x + canvas_width(start->text) < with->x &&
          with->x + canvas_width(with->text) < note->x &&
          note->x + canvas_width(note->text) + CELL_WIDTH <= part->x,
          "comparison or part crowded");
}

/* Pause at the first confirmation in each two-part question of a clean run. */
static void test_return_to_second_part(void)
{
    for (int n = 1; n <= LESSONS; n++) {
        begin_lesson(n);
        for (int i = 0; i < ALL_DOTS; i++) {
            struct Question q = await_music();
            play_answer(&q);
            if (q.parts == 1) continue;
            CHECK(find_label("Part 1 of 2 right"), "lesson %d: first part", n);
            press_button(HOME);
            press_button(PLAY);
            for (int time = 0; time < 4 * LONG; time += 50) {
                CHECK(find_label("2/2"), "lesson %d Q%d: no part after %d ms", n, i + 1, time);
                check_comparison();
                if (find_label("Answer anytime") || find_label("Your turn")) break;
                board_run(50);
            }
            check_screen();
            q = await_music();
            play_answer(&q);
        }
        await("Lesson complete");
    }
}

/* The eye returns to the same hint after looking down at the lit key. */
static void test_comparison_hint(void)
{
    for (int n = 1; n <= LESSONS; n++) {
        begin_lesson(n);
        await("Compare");
        const struct Label *comparison = find_label("Compare");
        if (!comparison) continue;
        check_comparison();
        struct Label first = *comparison;
        unsigned lamp = board.lit_keys;
        CHECK(lamp && find_label("Hear ") && !find_label("Answer anytime"),
              "lesson %d: no reference before input", n);
        check_screen();
        struct Question question = await_music();
        CHECK(lamp == board.lit_keys, "lesson %d: the reference moved", n);
        const struct Label *hint = find_label(first.text);
        if (hint) {
            CHECK(hint->x == first.x && hint->y == first.y && hint->color == first.color,
                  "lesson %d: comparison moved at first input", n);
        } else {
            CHECK(find_label("Below the top line") || find_label("Lowest note first") ||
                  find_label("Then its 2nd bass") || find_label("In the last key"),
                  "lesson %d: missing task hint", n);
        }
        check_screen();
        play_wrong_key(&question);
        CHECK(hearts() == FULL_HEARTS - 1 && remembered().attempt.misses == 1,
              "lesson %d: first wrong key did not count once", n);
    }
}

/* A comparison in the preceding lesson is unknown after power-off. */
static void test_reference_after_restart(void)
{
    int lesson = number_of("Finding the Tonic #5");
    for (int start = 0; start < 2; start++) {
        board.now = 0;
        open_lesson(lesson);
        CHECK(!sounding_notes() && !board.lit_keys && !find_label(LIT_KEY) &&
              !find_label("Compare with "), "a previous reference lit the new introduction");
        CHECK(!find_label("Listen first") && find_label("Hear the home note"),
              "a brief instruction flashes before the comparison");
        board_run(80);
        CHECK(sounding_notes() && board.lit_keys && find_label(LIT_KEY) &&
              find_label("Compare with "), "the first reference is not marked as it sounds");
        await_turn();
    }
}

/* During a return the question counts even while the chords are playing. */
static void test_reference_on_return(void)
{
    for (int lesson = 1; lesson <= 2; lesson++) {
        begin_lesson(lesson);
        struct Question q = await_turn();
        int hearings = remembered().attempt.hearings;
        press_button(HOME);
        press_button(PLAY);
        CHECK(is_lit(MIDDLE_C) && find_label(LIT_KEY) && find_label("Compare with Do"),
              "lesson %d: no lamp at the first opportunity to answer", lesson);
        CHECK(find_label("SEL")->color == QUIET, "SEL is available over the opening chords");
        CHECK(remembered().attempt.hearings == hearings, "the lead-in spent another hearing");
        play_answer(&q);
        CHECK(dots() == 1 && hearts() == FULL_HEARTS, "the immediate answer did not count");
    }
}

static void test_direction_hint(void)
{
    const int numbers[] = {7, 10};
    for (int i = 0; i < 2; i++) {
        open_lesson(numbers[i]);
        CHECK(find_label("Example ") && find_label("Notes + direction"),
              "lesson %d: no introduction to direction", numbers[i]);
        check_screen();
    }
}

/* From the first question on the tonic stays where it is, and so does its light. */
static void test_light_of_reference(void)
{
    begin(TWO_NOTES);
    answer_next();
    for (int looks = 0; looks < 2 && !sounding_notes(); looks++) board_run(MOMENT);
    for (int time = 0; time < 4 * LONG && !is_turn(); time += 10) {
        CHECK(is_lit(MIDDLE_C), "the tonic is dark %d after a right answer", time);
        board_run(10);
    }
}

/* Mi and Sol each lead down to the same lit Do. */
static void test_first_lamps(void)
{
    const int way[] = {7, 5, 4, 2, 0};
    for (int lesson = 1; lesson <= 2; lesson++) {
        open_lesson(lesson);
        for (int start = 2; start >= 0; start -= 2) {
            await(start ? "Example 1 of 2" : "Example 2 of 2");
            await("Compare with Do");
            CHECK(is_lit(MIDDLE_C), "lesson %d starts away from middle C", lesson);
            for (int t = 0; t < 4 * LONG && !has_name(); t += 10) board_run(10);
            int pitch = MIDDLE_C + way[start];
            CHECK(is_lit(pitch), "lesson %d shows the wrong key for %d", lesson, pitch);
            struct Progress step = remembered();
            struct Question model;
            compose_example(&model, &step.attempt, start ? 0 : 1);
            int shift = model.band.instruments[model.voice].octave - (lesson - 1);
            CHECK(board.sounding[model.voice][pitch + shift * OCTAVE],
                  "lesson %d plays the wrong register for %d", lesson, pitch);
            await("Hear the way home");
            CHECK(find_label("Any octave works"), "the octave is unexplained");
            for (int i = start; i < 5; i++) {
                pitch = MIDDLE_C + way[i];
                for (int t = 0; t < LONG && !is_lit(pitch); t += 10) board_run(10);
                CHECK(is_lit(pitch) && find_label("Hear the way home"),
                      "lesson %d misses %d on the way home", lesson, pitch);
                check_screen();
            }
        }
        /* Miss Sol on purpose. The correction should point back to the example. */
        int heard = 0;
        for (int i = 0; i < 2 * ALL_DOTS - QUIET_OPENING; i++) {
            struct Question question = await_turn();
            if (pitch_class(question.notes[0].pitch) == PERFECT_FIFTH) {
                heard = question.notes[0].pitch;
                play_wrong_key(&question);
                break;
            }
            play_answer(&question);
        }
        await("Hear the answer");
        for (int t = 0; t < LONG && !board.lit_keys; t += 10) board_run(10);
        CHECK(is_lit(MIDDLE_C + PERFECT_FIFTH),
              "lesson %d corrects Sol %d with lamps %x", lesson, heard, board.lit_keys);
        CHECK(find_label("Any octave works"), "lesson %d correction lacks octave hint", lesson);
        check_screen();
    }
}

/* The first, third and fifth white keys from the lamp work for the bass too. */
static void test_first_white_keys(void)
{
    const int do_key = MIDDLE_C - LOWEST_KEY;
    for (int lesson = 1; lesson <= 2; lesson++) {
        begin_lesson(lesson);
        int n = 1;
        for (int i = 0; i < 20; i++) {
            int paired = i >= 4, first = paired && !(i % 2);
            struct Question question = await_turn();
            int step = question.notes[0].pitch % OCTAVE;
            check_choices(lesson);
            CHECK(question.parts == 1 + paired && !!find_label("1/2") == first &&
                  !!find_label("2/2") == (paired && !first), "lesson %d, part at call %d",
                  lesson, i + 1);
            CHECK(remembered().attempt.passed == n - 1 && !has_passed(),
                  "lesson %d advanced before Q%d", lesson, n);
            CHECK(board.lit_keys == 1U << do_key, "lesson %d Q%d loses Do", lesson, n);
            CHECK(question.note_count == 1 && (step == 0 || step == 4 || step == 7),
                  "lesson %d Q%d asks for more than Do Mi Sol", lesson, n);
            hold_key(do_key + step);
            release_key(do_key + step);
            CHECK(find_label(first ? "Part 1 of 2 right" : "Correct"),
                  "lesson %d Q%d rejects key %d", lesson, n, do_key + step);
            CHECK(remembered().attempt.round == first && dots() == n - first,
                  "lesson %d Q%d wrong saved part or dot", lesson, n);
            check_screen();
            if (!first) n++;
        }
        await("Lesson complete");
        CHECK(remembered().attempt.passed == ALL_DOTS, "lesson %d ended early", lesson);
        board_run(UNREAD);
        press_button(PLAY);
        CHECK(remembered().attempt.lesson == lesson + 1, "stuck in lesson %d", lesson);
        begin_lesson(lesson);
        miss_next();
        CHECK(find_label("Wrong note"), "no written error in lesson %d", lesson);
    }
}

static void test_reference_below(void)
{
    begin(TWO_BASSES);
    struct Question question = await_turn();
    CHECK(!find_label("OCT-1"), "the bass shifts the keyboard");
    hold_button(SEL);
    CHECK(sounds_like_reference(&question), "SEL does not use the bass instrument");
    release_button(SEL);
}

/* Held down, SEL follows the music into another key. */
static void test_reference_in_new_key(void)
{
    begin(ANY_KEY);
    struct Question before = await_turn();
    hold_button(SEL);
    CHECK(sounds_like_reference(&before), "SEL does not sound the first tonic");
    int moves = 0;
    /* Two consecutive signatures can give the same tonic in opposite modes. */
    for (int i = 1; i < ALL_DOTS; i++) {
        play_answer(&before);
        struct Question after = await_turn();
        CHECK(!is_same_key(after.key, before.key), "the key stays at question %d", i + 1);
        moves += after.key.tonic != before.key.tonic;
        CHECK(sounds_like_reference(&after), "SEL lost the tonic at question %d", i + 1);
        before = after;
    }
    CHECK(moves, "SEL was never asked to change pitch");
    release_button(SEL);
    CHECK(!sounding_notes(), "the tonic goes on without SEL");
}

/* The chords before a question contain the tonic. A held SEL does not swallow it. */
static void test_reference_in_introduction(void)
{
    begin(TWO_NOTES);
    hold_button(SEL);
    CHECK(find_label("SEL")->color == QUIET, "SEL is offered while it does nothing");
    for (int time = 0; time < 4 * LONG && !find_label("Compare with Do"); time += 10) {
        CHECK(board.sounding[GUIDE_TRACK][MIDDLE_C] <= 1, "SEL holds a note of the chords");
        board_run(10);
    }
    CHECK(find_label("Compare with Do"), "the tonic has no name");
    await_music();
    CHECK(board.sounding[REFERENCE_TRACK][MIDDLE_C] == 1, "SEL does not sound the tonic");
    CHECK(find_label("SEL")->color == CONTROL, "SEL is not offered");
    release_button(SEL);
}

/* The example of a home note begins and ends with it. By then the reference has had its turn. */
static void test_example_of_home(void)
{
    open_lesson(number_of("Finding the Tonic #1"));
    await("Compare with ");
    for (int time = 0; time < LONG && find_label("Compare with "); time += 10) {
        for (int pitch = 0; pitch < PITCHES; pitch++)
            CHECK(!board.sounding[GUIDE_TRACK][pitch], "the home note comes too soon");
        board_run(10);
    }
    CHECK(sounding_notes() == 1 && board.lit_keys, "the home note is silent or dark");
}

/* Where home is asked for, neither the lamp nor SEL nor the chords before the music tell it. */
static void test_hidden_home(void)
{
    int differences = 0;
    begin(HOME_NOTE);
    for (int i = 0; i < ALL_DOTS; i++) {
        forget_sounds();
        await("Compare with ");
        CHECK(!find_label("Compare with Do") && !find_label("Compare with La"),
              "home gets its name");
        struct Question question = await_music();
        int reference = question.key.tonic, chord_tones = 0;
        CHECK(is_lit(reference), "the reference is dark");
        for (int pitch = 0; pitch < PITCHES; pitch++)
            chord_tones += board.has_sounded[GUIDE_TRACK][pitch];
        CHECK(!chord_tones, "%d notes give the key away", chord_tones);
        CHECK(!find_label("Do") && !find_label("La"), "the reference is called home");
        differences += pitch_class(reference - question.last_key.tonic) != 0;
        answer_next();
    }
    CHECK(differences > ALL_DOTS / 3, "the reference is the home %d times",
          ALL_DOTS - differences);
}

/* The home note that was missed sounds at once. Its key stays lit until the music has come back
 * to it. */
static void test_answer_of_home(void)
{
    begin(HOME_NOTE);
    struct Question question = await_turn();
    int home = question.notes[0].pitch, waited = 0, others = 0, has_returned = 0;
    play_wrong_key(&question);
    for (; !board.lit_keys && waited < LONG; waited += 10) board_run(10);
    CHECK(waited < LONG / 2 && only_sound_is(GUIDE_TRACK, home), "the answer comes after %d",
          waited);
    while (find_label("Hear the answer") && !(has_returned && !sounding_notes())) {
        CHECK(is_lit(home), "the home note is dark while the music plays");
        others += !only_sound_is(GUIDE_TRACK, home) && sounding_notes();
        has_returned = others && only_sound_is(GUIDE_TRACK, home);
        board_run(10);
    }
    CHECK(has_returned, "the music does not come back to its home");
}

/* OCT and MASTER. */

static void test_octave_on_screen(void)
{
    begin(TWO_NOTES);
    press_button(PLAY);
    CHECK(!find_label("OCT"), "the keyboard is shifted");
    press_button(OCTAVE_UP);
    CHECK(find_label("OCT+1"), "the higher octave is not shown");
    for (int i = 0; i < 2; i++) press_button(OCTAVE_DOWN);
    CHECK(find_label("OCT-1"), "the lower octave is not shown");
    check_screen();
}

static void test_octave(void)
{
    board_start(1);
    for (int i = 0; i < 2; i++) press_button(OCTAVE_UP);
    hold_key(0);
    CHECK(only_sound_is(KEYBOARD_TRACK, LOWEST_KEY + OCTAVE), "OCT+ does not add one octave");
    release_key(0);
    for (int i = 0; i < 3; i++) press_button(OCTAVE_DOWN);
    hold_key(0);
    CHECK(only_sound_is(KEYBOARD_TRACK, LOWEST_KEY - OCTAVE), "OCT- does not take one octave");
    release_key(0);
}

static void test_line_in_another_octave(void)
{
    begin(TWO_NOTES);
    struct Question question = await_turn();
    for (int i = 0; i < question.note_count; i++) question.notes[i].pitch += OCTAVE;
    play_answer(&question);
    CHECK(hearts() == FULL_HEARTS && dots() == 1, "a line counts in one octave only");
}

/* Nobody can compare a key with the question that was struck before it began. */
static void test_held_key(void)
{
    begin(TWO_NOTES);
    strike(MIDDLE_C);
    board_run(MOMENT);
    CHECK(board.sounding[KEYBOARD_TRACK][MIDDLE_C], "the key is silent before the question");
    await_music();
    CHECK(!board.sounding[KEYBOARD_TRACK][MIDDLE_C], "the key sounds on in the question");
    let_go(MIDDLE_C);
    CHECK(hearts() == FULL_HEARTS, "a key from before costs a heart");
}

/* A key ends the note that it began, whatever OCT did in between. */
static void test_octave_with_key_down(void)
{
    board_start(1);
    hold_key(0);
    press_button(OCTAVE_UP);
    CHECK(only_sound_is(KEYBOARD_TRACK, LOWEST_KEY), "OCT changes a note that sounds");
    release_key(0);
    CHECK(!sounding_notes(), "the note goes on without its key");
}

/* Two keys can have the same pitch when OCT has come between them. The second one is struck like
 * any other. */
static void test_same_pitch_twice(void)
{
    board_start(1);
    forget_sounds();
    hold_key(OCTAVE);
    press_button(OCTAVE_UP);
    hold_key(0);
    CHECK(board.tone_count == 2, "the second key is not heard");
    CHECK(only_sound_is(KEYBOARD_TRACK, LOWEST_KEY + OCTAVE), "the second key is silent");
    board_run(MOMENT);
    release_key(OCTAVE);
    CHECK(sounding_notes(), "the first key takes the note of the second one away");
    release_key(0);
    CHECK(!sounding_notes(), "the note goes on without its keys");
}

/* The last key of one part is still down when PLAY begins the next one. By then the keyboard may
 * have moved to another octave. */
static void test_key_held_into_next_part(void)
{
    begin(TWO_PARTS);
    struct Question question = await_turn();
    int last = question.note_count - 1;
    for (int i = 0; i < last; i++) play_key(question.notes[i].pitch);
    int key = strike(question.notes[last].pitch);
    hold_button(PLAY);
    CHECK(find_label("Answer anytime"), "PLAY does not begin the second part");
    for (int pitch = 0; pitch < PITCHES; pitch++)
        CHECK(!board.sounding[KEYBOARD_TRACK][pitch], "%d sounds on in the next part", pitch);
    release_button(PLAY);
    release_key(key);
}

/* A band that the LCD has refused is not taken for shown. It follows with the next frame. */
static void test_refused_band(void)
{
    static uint16_t expected[SCREEN_SIZE * SCREEN_SIZE];
    board_start(1);
    turn_knob(SELECT, 1);
    memcpy(expected, board.pixels, sizeof expected);
    board_start(1);
    board.refusals = 1;
    turn_knob(SELECT, 1);
    board_run(MOMENT);
    CHECK(!board.refusals, "the LCD had nothing to refuse");
    CHECK(!memcmp(expected, board.pixels, sizeof expected), "a part of another screen stays");
}

static void test_volume(void)
{
    board_start(1);
    turn_volume(1234);
    CHECK(board.volume == 1234, "MASTER sets the volume to %u", board.volume);
}

/* Words for mistakes. */

static void test_wrong_direction(void)
{
    begin(TWO_NOTES);
    struct Question question = await_turn();
    int first = question.notes[0].pitch, second = question.notes[1].pitch;
    play_key(first);
    play_key(second + (second > first ? -OCTAVE : OCTAVE));
    CHECK(find_label("Wrong direction") && hearts() == 2, "a wrong direction is not explained");
    check_screen();
}

static void test_wrong_bass(void)
{
    begin(TRIAD);
    struct Question question = await_turn();
    CHECK(find_label("Lowest note first"), "nobody says where a chord begins");
    play_key(question.notes[1].pitch);
    board_run(CHORD_TIME);
    CHECK(find_label("Not the lowest") && hearts() == 2, "a wrong lowest note is not explained");
    check_screen();
}

/* The fingers of a chord arrive one after the other, here from the highest to the lowest. */
static void test_chord_at_once(void)
{
    begin(TRIAD);
    struct Question question = await_turn();
    for (int i = question.note_count - 1; i >= 0; i--)
        strike(key_to_show(&question, i, question.octave));
    CHECK(find_label("Correct") && hearts() == FULL_HEARTS, "a chord played at once is wrong");
    for (int i = 0; i < question.note_count; i++)
        let_go(key_to_show(&question, i, question.octave));
    CHECK(dots() == 1 && !sounding_notes(), "a chord played at once is not taken");
    question = await_turn();
    strike(question.notes[1].pitch);
    play_wrong_key(&question);
    CHECK(find_label("Wrong note") && hearts() == 2, "a foreign key waits for the lowest one");
    board_run(CHORD_TIME);
    CHECK(hearts() == 2, "one mistake costs two hearts");
}

/* Cut power on the last permitted read and on the first late read. */
static void test_slow_chord(void)
{
    enum { PASS = 10 };
    for (int late = 0; late <= 1; late++) {
        begin(TRIAD);
        struct Question question = await_turn();
        while (find_label("OCT-1")) press_button(OCTAVE_UP);
        while (find_label("OCT+1")) press_button(OCTAVE_DOWN);
        hold_key(key_to_show(&question, 1, 0) - LOWEST_KEY);
        board_run(CHORD_TIME - PASS + late * PASS);
        hold_key(key_to_show(&question, 0, 0) - LOWEST_KEY);
        CHECK(hearts() == FULL_HEARTS - late, "%d hearts are left when the lowest tone is %s",
              hearts(), late ? "late" : "in time");
        board_start(0);
        struct Attempt saved = remembered().attempt;
        CHECK(saved.misses == late && notes_found(&saved.answer) == (late ? 0 : 2),
              "wrong chord after power loss with bass at %d ms", CHORD_TIME + late * PASS);
        press_button(PLAY);
        await_turn();
        CHECK(hearts() == FULL_HEARTS - late, "the charge changed on resuming the chord");
    }
}

/* A sounded upper tone cannot be withdrawn. The cost is final before the pause. */
enum { TURN_SELECT = BUTTONS };

/* Pause before the shortest tap has ended. Release the note on time even
 * if the finger stays down. A second HOME must never retrigger it. */
static void test_immediate_pause(int button, int chord)
{
    begin_lesson(chord ? 97 : 1);
    struct Question q = await_turn();
    int key = chord ? key_to_show(&q, 1, 0) - LOWEST_KEY : 62 - LOWEST_KEY;
    forget_sounds();
    hold_key(key);
    if (button == TURN_SELECT) turn_knob(SELECT, 1);
    else hold_button(HOME);
    CHECK(only_sound_is(KEYBOARD_TRACK, LOWEST_KEY + key), "wrong key cut off by %d", button);
    CHECK(hearts() == 2 && board.cue == WRONG_CUE, "pause changed the cost");
    if (button == HOME) release_button(HOME);
    press_button(HOME);
    board_run(80);
    CHECK(!sounding_notes() && board.tone_count == 1, "repeated or sustained key on pause");
    int length = board.tones[0].end - board.tones[0].start;
    CHECK(24 <= length && length < 40, "paused tap lasted %d ms", length);
    release_key(key);
}

/* A paused verdict belongs to the attempt that can still be resumed.
 * Turning either dial during the buzzer should also work. */
static void test_mistake_in_list(void)
{
    begin_lesson(2);
    for (int misses = 1; misses <= FULL_HEARTS; misses++) {
        miss_next();
        press_button(HOME);
        CHECK(find_label("Wrong note") && hearts() == FULL_HEARTS - misses,
              "missing cost on pause after miss %d", misses);
        turn_knob(SELECT, 1);
        CHECK(chosen_lesson() == 3 && find_label("Wrong note") && board.cue == WRONG_CUE,
              "selection cut the buzzer short");
        board_run(700);
        CHECK(!find_label("Wrong note") && chosen_lesson() == 3,
              "lesson 3 still shows the cost from 2");
        press_button(HOME);
        int resume = misses < FULL_HEARTS;
        CHECK(chosen_lesson() == 2 && !!find_label("Wrong note") == resume,
              "the paused notice does not match the lesson state");
        if (resume) CHECK(hearts() == FULL_HEARTS - misses, "lost a heart on HOME");
        turn_knob(K1, 1);
        CHECK(chosen_lesson() == 12 && !find_label("Wrong note"),
              "lesson 12 shows another lesson's verdict");
        CHECK(!!find_label("Lose place in ") == resume, "wrong warning for lesson 12");
        press_button(HOME);
        CHECK(remembered().attempt.misses == misses, "browsing changed the saved cost");
        if (resume) press_button(PLAY);
        else CHECK(find_label("Start") && !find_label("Wrong note"), "stale failure on restart");
    }
}

/* Accept a new choice now, even while the previous verdict is audible. */
static void test_play_during_buzzer(void)
{
    enum { RESUME, SELECT_NEXT, AGAIN, LATE };
    for (int route = RESUME; route <= LATE; route++) {
        begin_lesson(2);
        struct Question q = await_turn();
        uint32_t before = board.now;
        play_wrong_key(&q);
        board_run(70);
        if (route == SELECT_NEXT) turn_knob(SELECT, 1);
        else press_button(HOME);
        board_run(route == LATE ? 600 : 80);
        forget_sounds();
        hold_button(PLAY);
        board_run(40);
        release_button(PLAY);
        if (route == AGAIN) {
            press_button(HOME);
            press_button(PLAY);
        }
        CHECK(!chosen_lesson(), "PLAY was lost on route %d", route);
        if (route != SELECT_NEXT)
            CHECK(find_label("Q2/13") && hearts() == 2, "lost the miss on route %d", route);
        uint32_t chosen = board.now;
        if (route != LATE) {
            board_run(630 - (int)(board.now - before));
            CHECK(board.cue == WRONG_CUE && !board.tone_count,
                  "music interrupts the buzzer on route %d", route);
        }
        board_run(150);
        CHECK(board.tone_count, "no music after the buzzer on route %d", route);
        if (!board.tone_count) continue;
        uint32_t delay = board.tones[0].start - (route == LATE ? chosen : before);
        CHECK(route == LATE ? delay == 80 : (delay >= 730 && delay <= 750),
              "route %d: music started after %u ms", route, delay);
    }
}

static void test_leaving_a_chord(int button)
{
    begin(TRIAD);
    struct Question question = await_turn();
    int key = strike(question.notes[1].pitch);
    board_run(90);
    if (button == TURN_SELECT) turn_knob(SELECT, 1);
    else press_button(button);
    if (button != PLAY) CHECK(!sounding_notes(), "a held key sounds on pause");
    CHECK(board.cue == WRONG_CUE && find_label("Not the lowest") && hearts() == 2,
          "lost the cost or buzzer on %d", button);
    check_screen();
    CHECK(remembered().attempt.misses == 1, "a chord was withdrawn with %d", button);
    if (button == TURN_SELECT) {
        CHECK(find_label("Lose place in "), "the mistake hid the change of lesson");
        press_button(HOME);
        CHECK(board.cue == WRONG_CUE && find_label("Not the lowest") && hearts() == 2,
              "HOME cancelled the feedback after SELECT");
        button = HOME;
    }
    release_key(key);
    board_run(2 * CHORD_TIME);
    if (button == HOME) press_button(PLAY);
    question = await_turn();
    CHECK(hearts() == FULL_HEARTS - 1, "wrong cost after button %d", button);
    play_answer(&question);
    CHECK(dots() == 1, "the chord cannot be answered after a pause");
}

static void test_interrupted_chord(void)
{
    for (int bass = 0; bass <= 1; bass++) {
        begin(TRIAD);
        struct Question question = await_turn();
        strike(question.notes[1].pitch);
        board_run(50);
        if (bass) strike(question.notes[0].pitch);
        board_start(0);
        struct Attempt saved = remembered().attempt;
        CHECK(saved.misses == !bass && notes_found(&saved.answer) == 2 * bass,
              "interrupted chord with bass %d has wrong cost", bass);
        press_button(PLAY);
        await_turn();
        CHECK(hearts() == FULL_HEARTS - !bass, "cost changed on resume");
    }
}

/* No button saves a chord whose time is over. */
static void test_leaving_too_late(int button)
{
    begin(TRIAD);
    struct Question question = await_turn();
    int key = strike(question.notes[1].pitch);
    board_run(CHORD_TIME);
    press_button(button);
    release_key(key);
    if (button == HOME) press_button(PLAY);
    await_turn();
    CHECK(hearts() == FULL_HEARTS - 1, "the button %d saves a heart", button);
}

/* Whoever has played a long answer up to a note sees which one it was. */
static void test_marked_mistake(const char *title, int found, int expected)
{
    begin(title);
    struct Question question = await_turn();
    for (int i = 0; i < found; i++) play_key(question.notes[i].pitch);
    play_wrong_key_after(&question, found);
    check_mark(&question, title, found, expected);
}

/* The way through the course. */

static void test_course(void)
{
    board_start(1);
    press_button(PLAY);
    complete_lesson();
    CHECK(find_label("Next lesson"), "the next lesson is not offered");
    press_button(PLAY);
    CHECK(find_label("2") && find_label("Listen first"), "the next lesson does not begin");
    press_button(HOME);
    turn_knob(SELECT, -2);
    press_button(PLAY);
    complete_lesson();
    CHECK(find_label("Lesson complete"), "the course is complete without its lessons");
    CHECK(find_label("Go to 2"), "the row does not go round");
    press_button(PLAY);
    CHECK(find_label("2") && find_label("Listen first"), "the lesson left out does not begin");
}

static void finish_all_but(int left)
{
    struct Progress progress;
    board_start(1);
    progress_load(&progress);
    for (int lesson = 1; lesson <= LESSONS; lesson++) {
        if (lesson == left) continue;
        progress_start_lesson(&progress, lesson, 0);
        progress.attempt.passed = ALL_DOTS;
        progress_finish_lesson(&progress);
    }
    progress_save(&progress);
    board_start(0);
}

static void repeat_lesson(int lesson)
{
    press_button(HOME);
    turn_knob(SELECT, lesson - chosen_lesson());
    press_button(PLAY);
    complete_lesson();
}

static void test_end_of_course(void)
{
    finish_all_but(1);
    CHECK(chosen_lesson() == 1, "the first lesson was skipped");
    press_button(PLAY);
    complete_lesson();
    CHECK(find_label("Course complete") && remembered().bookmark == 2,
          "finishing out of order did not lead to 2");
    repeat_lesson(1);
    CHECK(find_label("Lesson complete") && find_label("Next lesson") &&
          remembered().bookmark == 2, "repeating the first lesson after course completion");
    board_start(0);
    CHECK(chosen_lesson() == 2, "lost bookmark after repeating 1");
    finish_all_but(LESSONS);
    CHECK(chosen_lesson() == LESSONS, "lesson %d comes last", chosen_lesson());
    press_button(PLAY);
    complete_lesson();
    CHECK(find_label("Course complete") && find_label("Go to 1"), "the course does not end");
    check_screen();
    repeat_lesson(LESSONS);
    CHECK(find_label("Lesson complete") && find_label("Go to 1") &&
          remembered().bookmark == 1, "repeating the last lesson after course completion");
    board_start(0);
    CHECK(chosen_lesson() == 1, "lost bookmark after repeating the last lesson");
    press_button(PLAY);
    complete_lesson();
    CHECK(find_label("Lesson complete") && find_label("Next lesson"),
          "a finished course cannot be repeated");
    repeat_lesson(4);
    CHECK(find_label("Go to 2"), "another lesson moves the bookmark of a finished course");
}

static void fail_lesson(void)
{
    for (int i = 0; i < FULL_HEARTS; i++) miss_next();
    await("Lesson failed");
    board_run(UNREAD);
}

/* Only a lesson that is finished for the first time moves the bookmark. A look at another one, a
 * failure and a repetition leave it where it is. */
static void test_bookmark(void)
{
    open_lesson(4);
    complete_lesson();
    press_button(PLAY);
    complete_lesson();
    CHECK(find_label("Next lesson"), "lesson 6 is not offered");
    press_button(HOME);
    CHECK(chosen_lesson() == 6, "the bookmark is at %d", chosen_lesson());
    repeat_lesson(4);
    CHECK(find_label("Go to 6"), "the way back to the bookmark is not offered");
    check_screen();
    press_button(PLAY);
    CHECK(remembered().attempt.lesson == 6 && !chosen_lesson(), "PLAY does not lead to lesson 6");
    press_button(HOME);
    board_start(0);
    CHECK(chosen_lesson() == 6, "repeating a lesson moves the bookmark to %d", chosen_lesson());
    turn_knob(SELECT, 3);
    press_button(PLAY);
    press_button(HOME);
    CHECK(chosen_lesson() == 9, "the list leaves the lesson on the screen");
    press_button(PLAY);
    fail_lesson();
    press_button(HOME);
    CHECK(chosen_lesson() == 9, "the list leaves the lesson that has failed");
    board_start(0);
    CHECK(chosen_lesson() == 9 && find_label("Last 9"), "a failed lesson is lost");
    CHECK(remembered().bookmark == 6, "a failed lesson moves the bookmark");
    repeat_lesson(4);
    board_start(0);
    CHECK(chosen_lesson() == 6 && find_label("Last 4"), "lost the bookmark after leaving 9");
    repeat_lesson(7);
    CHECK(find_label("Next lesson"), "the way does not go on after a new lesson");
    repeat_lesson(6);
    CHECK(find_label("Go to 8"), "the way does not pass over a finished lesson");
    press_button(PLAY);
    CHECK(find_label("8"), "PLAY does not lead to the bookmark");
}

/* The first questions depend on the moment when a lesson begins. */
static void test_first_attempts(void)
{
    enum { STARTS = 8 };
    uint32_t seeds[STARTS];
    for (int i = 0; i < STARTS; i++) {
        board_start(1);
        press_button(PLAY);
        await_turn();
        seeds[i] = remembered().attempt.seed;
        for (int j = 0; j < i; j++) CHECK(seeds[i] != seeds[j], "every learner gets the same");
    }
}

/* What cannot be written is not tried again before something changes. */
static void test_failed_write(void)
{
    begin(TWO_NOTES);
    struct Question question = await_turn();
    int next = board.flash_tries;
    board.bytes_until_power_fails = 0;
    play_key(question.notes[0].pitch);
    board_run(LONG);
    CHECK(board.flash_tries == next + 1, "a write is tried %d times", board.flash_tries - next);
    board.bytes_until_power_fails = -1;
    for (int i = 1; i < question.note_count; i++) play_key(question.notes[i].pitch);
    await_turn();
    CHECK(remembered().attempt.passed == 1, "nothing is written after a failure");
}

int main(void)
{
    test_list();
    test_last_example();
    test_titles();
    test_whole_scale();
    test_warnings();
    test_leaving();
    test_keyboard_in_list();
    test_knobs_in_lesson();
    test_play_button();
    test_skipping_the_answer();
    test_result_after_two_presses();
    test_hearings("Melody Review #1", 2);
    test_hearings("J-pop Melody #1", 1);
    test_last_hearing();
    test_hearings_after_pauses();
    test_answer_after_pause();
    test_introduction_of_replay();
    test_leaving_the_introduction();
    test_second_phrase();
    test_single_attack(1, MELODY);
    test_single_attack(2, BASS);
    test_presentation();
    test_several_examples();
    test_way_home(DEGREES);
    test_way_home(MINOR_DEGREES);
    test_way_home("Lowered Degrees #1");
    test_way_home_after_mistake();
    test_introduction();
    test_introduction_after_skipping();
    test_continuous_song(430);
    test_continuous_song(465);
    test_song();
    test_two_parts();
    test_keys_during_chime();
    test_playing_along();
    test_early_answer();
    test_early_beginning();
    test_wrong_key_at_every_moment();
    test_wrong_key_at_first_note();
    test_wrong_key_in_replay();
    test_pause();
    test_reference();
    test_comparison_hint();
    test_return_to_second_part();
    test_reference_after_restart();
    test_reference_on_return();
    test_direction_hint();
    test_reference_in_introduction();
    test_light_of_reference();
    test_first_lamps();
    test_first_white_keys();
    test_reference_below();
    test_reference_in_new_key();
    test_example_of_home();
    test_hidden_home();
    test_answer_of_home();
    test_octave_on_screen();
    test_octave();
    test_line_in_another_octave();
    test_octave_with_key_down();
    test_held_key();
    test_same_pitch_twice();
    test_key_held_into_next_part();
    test_refused_band();
    test_volume();
    test_wrong_direction();
    test_wrong_bass();
    test_interrupted_chord();
    test_chord_at_once();
    test_slow_chord();
    test_leaving_a_chord(HOME);
    for (int chord = 0; chord <= 1; chord++) {
        test_immediate_pause(HOME, chord);
        test_immediate_pause(TURN_SELECT, chord);
    }
    test_mistake_in_list();
    test_play_during_buzzer();
    test_leaving_a_chord(TURN_SELECT);
    test_leaving_a_chord(PLAY);
    test_leaving_too_late(HOME);
    test_leaving_too_late(PLAY);
    test_marked_mistake("Three Notes #1", 0, 0);
    test_marked_mistake("Three Notes #1", 2, 2);
    test_marked_mistake("Two Seventh Chords #1", 2, 0);
    test_marked_mistake("Two Seventh Chords #1", 5, 1);
    test_course();
    test_end_of_course();
    test_bookmark();
    test_first_attempts();
    test_failed_write();
    return report("panel");
}
