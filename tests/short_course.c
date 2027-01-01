/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * The shorter course, on the same silent panel as the regular lessons.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "fm1.h"
#include "hearkey/composer.h"
#include "hearkey/cues.h"
#include "learner.h"

static void same_music(int lesson, const struct Question *a, const struct Question *b)
{
    CHECK(a->sound_count == b->sound_count &&
              !memcmp(a->sounds, b->sounds, a->sound_count * sizeof *a->sounds),
          "%d: accompaniment heard a different passage", lesson);
}

/* A player copying one instrument hears none of the LCD markings. Count
 * all its actual attacks, folding a doubled bass into the same chord. */
static void check_by_ear(int lesson, const struct Question *q)
{
    if (q->task == PLAY_HOME) {
        CHECK(!q->hides_home || reference_pitch(q) == MIDDLE_C, "%d: moving comparison", lesson);
        return;
    }
    unsigned matched = 0;
    for (int i = 0; i < q->sound_count; i++) {
        const struct Sound *sound = &q->sounds[i];
        if (sound->voice != q->voice) continue;
        int j = 0;
        for (; j < q->note_count; j++) {
            const struct Note *note = &q->notes[j];
            if (note->at != sound->at || pitch_class(note->pitch - sound->pitch)) continue;
            matched |= 1U << j;
            break;
        }
        CHECK(j < q->note_count, "%d: extra attack on instrument %d at %d", lesson, q->voice, sound->at);
    }
    CHECK(matched == (1U << q->note_count) - 1, "%d: missing target attack", lesson);
}

static void inspect(int lesson, unsigned seed, int wrong)
{
    const struct Lesson *row = &lessons[lesson];
    struct Attempt a = attempt_start(lesson, seed);
    struct Question first = {0}, melody[6] = {0}, previous = {0};
    int calls = 0, focus = 0, pending = -1;
    while (!is_finished(&a) && calls < 32) {
        struct Question q;
        int slot = slot_due(&a);
        compose(&q, &a);
        check_by_ear(lesson, &q);
        CHECK(q.note_count && q.sound_count, "%d: empty passage", lesson);
        if (!calls) {
            first = q;
            if (row->kind == STUDY && subject_count(row) > 1)
                CHECK(!(slot % 2), "%d: review comes first", lesson);
        }
        for (int v = 0; v < VOICES; v++)
            CHECK(q.band.instruments[v].program == first.band.instruments[v].program,
                  "%d: changed instrument", lesson);
        if (lesson <= 14) {
            CHECK(q.sound_count == q.note_count && q.parts == 1, "%d: unexpected backing", lesson);
            for (int i = 0; i < q.sound_count; i++) {
                CHECK(q.sounds[i].voice == q.voice && q.sounds[i].pitch == q.notes[i].pitch,
                      "%d: extra voice", lesson);
                int d = q.notes[i].pitch - reference_pitch(&q);
                if (lesson <= 10) CHECK(d >= 0 && d < OCTAVE, "%d: octave shifted", lesson);
                if (lesson <= 2 || lesson == 7 || lesson == 8)
                    CHECK(d == 0 || d == 4 || d == 7, "%d: unexpected degree", lesson);
            }
        }
        if (lesson <= 30)
            CHECK(q.note_count <= 2 && q.parts == 1, "%d: too many notes", lesson);
        if (row->kind == DUET) {
            CHECK(q.parts == 1 && (q.task == PLAY_MELODY) == !(slot % 2),
                  "%d: wrong part", lesson);
            CHECK(pending < 0 || slot == pending, "%d: interrupted pair", lesson);
            pending = -1;
            if (!(slot % 2)) {
                if (!melody[slot / 2].note_count) {
                    pending = slot + 1;
                    if (slot) CHECK(is_same_key(q.key, melody[slot / 2 - 1].last_key),
                                    "%d: key reset at %d", lesson, slot);
                }
                if (melody[slot / 2].note_count) same_music(lesson, &melody[slot / 2], &q);
                melody[slot / 2] = q;
            } else same_music(lesson, &melody[slot / 2], &q);
        }
        if (a.round) same_music(lesson, &previous, &q);
        previous = q;
        attempt_hear(&a, q.key);
        if (calls++ == wrong) attempt_miss(&a, q.key);
        else {
            if (!a.round && !(slot % 2)) focus++;
            attempt_pass(&a, q.last_key);
        }
    }
    CHECK(is_finished(&a) && (wrong >= 0 || focus == 6), "%d: did not finish", lesson);
}

static void check_list_controls(int lesson, int paused)
{
    const struct Label *one = find_label(PLUS_MINUS "1");
    const struct Label *ten = find_label(PLUS_MINUS "10");
    const struct Label *unit = find_label("lesson");
    const struct Label *units = find_label("lessons");
    int divider = 0;
    for (int i = 0; i < canvas_label_count(); i++) {
        const struct Label *label = canvas_labels() + i;
        if (label->y == 144 && !label->text[0] && label->x == CELL_WIDTH &&
            label_width(label) == 18 * CELL_WIDTH) divider++;
    }
    CHECK(divider == 1, "%d: expected a full divider above the controls", lesson);
    CHECK(one && ten && !strcmp(one->text, PLUS_MINUS "1") &&
          one->x == 72 && one->y == 192 && ten->x == one->x && ten->y == 208,
          "%d: unclear step sizes", lesson);
    CHECK(one && ten && unit && units && !strcmp(unit->text, "lesson") && !strcmp(units->text, "lessons") &&
          unit->x == one->x + label_width(one) + CELL_WIDTH && unit->y == one->y &&
          units->x == ten->x + label_width(ten) + CELL_WIDTH && units->y == ten->y,
          "%d: expected one space before each lesson unit", lesson);
    if (paused) {
        const struct Label *tap = find_label("Tap:"), *hold = find_label("Hold:");
        const struct Label *restart = find_label("Restart"), *resume = find_label("Resume");
        CHECK(hold && tap && hold->legend == GESTURE_HOLD && tap->legend == GESTURE_TAP &&
              hold->x == 72 && hold->y == 160 && tap->x == 72 && tap->y == 176,
              "%d: missing PLAY gesture", lesson);
        CHECK(restart && resume && restart->x == 120 && resume->x == 120 &&
              restart->y == 160 && resume->y == 176 && resume->color == INK && restart->color == FAINT,
              "%d: misaligned PLAY actions", lesson);
    }
}

static void check_destinations(int home, int selected)
{
    char back[24], start[24];
    snprintf(back, sizeof back, "Back to %d", home);
    snprintf(start, sizeof start, "Start %d", selected);
    const struct Label *key = find_label("HOME"), *play = find_label("PLAY");
    const struct Label *a = find_label(back), *b = find_label(start);
    CHECK(key && key->legend == KEY_HOME && key->x == CELL_WIDTH && key->y == 160 &&
          play && play->legend == KEY_PLAY && play->x == CELL_WIDTH && play->y == 176,
          "%d: switches outside the four control rows", selected);
    CHECK(a && b && !strcmp(a->text, back) && !strcmp(b->text, start) &&
          a->x == 72 && a->y == 160 && a->color == FAINT &&
          b->x == 72 && b->y == 176 && b->color == INK && !find_label("Lose place"),
          "%d: expected %s and %s", selected, back, start);
}

static void on_panel(int lesson, int *tasks)
{
    board_start(1);
    turn_knob(K1, (lesson - 1) / 10);
    turn_knob(SELECT, (lesson - 1) % 10);
    check_screen();
    check_list_controls(lesson, 0);
    if (lesson != 1) check_destinations(1, lesson);
    const struct Label *heading = find_label("HEARKEY-1");
    CHECK(heading && heading->x == 12 && heading->y == 16 && heading->color == MUTED &&
          label_width(heading) == 9 * CELL_WIDTH && label_height(heading) == CELL_HEIGHT,
          "%d: instrument name outside the text grid", lesson);
    const struct Label *start = find_label("Start");
    CHECK(start && start->color == INK && find_label(CURSOR) && find_label(CURSOR)->color == NUMBER,
          "%d: no clear selection and first action", lesson);
    int right = 0, numbers = 0;
    for (int i = 0; i < canvas_label_count(); i++) {
        const struct Label *label = canvas_labels() + i;
        if (label->y < 48 || label->y >= 144 || !label->text[0] ||
            label->text[strspn(label->text, "0123456789")]) continue;
        int edge = label->x + label_width(label);
        CHECK(label->color == (atoi(label->text) == lesson ? NUMBER : FAINT),
              "%d: neighboring number looks selected", lesson);
        CHECK(!right || right == edge, "%d: uneven number column", lesson);
        right = edge;
        numbers++;
    }
    CHECK(numbers == 3, "%d: missing lesson numbers", lesson);
    const struct Lesson *row = &lessons[lesson];
    if (row->kind == STUDY && subject_count(row) == 2) {
        const char *review = return_title(row);
        const struct Label *title = find_label(row->title);
        const struct Label *second = review ? find_label(review) : NULL;
        CHECK(review && *review && title && find_label("+") && second &&
              title->x == second->x && second->y == title->y + 16,
              "%d: incomplete or misaligned title", lesson);
    }
    press_button(PLAY);
    CHECK(!find_label("Example "), "%d: automatic example", lesson);
    check_screen();
    int responses = 0;
    while (!has_passed() && responses < 24) {
        struct Question q = await_music();
        check_screen();
        tasks[q.task]++;
        board.cue = NO_CUE;
        play_answer(&q);
        CHECK(board.cue == CORRECT_CUE, "%d: no chime after response %d", lesson, responses);
        check_screen();
        responses++;
        board_run(1010);
        forget_sounds();
    }
    CHECK(has_passed(), "%d: no result", lesson);
    save_for_return(lesson, "perfect");
    check_screen();
}

static void retry(int lesson)
{
    open_lesson(lesson);
    for (int i = 0; i < 3; i++) {
        struct Question q = await_music();
        if (i == 1) {
            press_button(HOME);
            check_screen();
            check_list_controls(lesson, 1);
            save_for_return(lesson, "paused");
            turn_knob(SELECT, 1);
            check_screen();
            check_list_controls(lesson, 0);
            check_destinations(lesson, lesson % COURSE_SIZE + 1);
            press_button(HOME);
            check_list_controls(lesson, 1);
            press_button(PLAY);
            struct Question resumed = await_music();
            same_music(lesson, &q, &resumed);
        }
        play_wrong_key(&q);
        CHECK(hearts() == 2-i, "%d: lost heart", lesson);
        check_screen();
    }
    await("Try again");
    CHECK(find_label("0 right"), "%d: incorrect credit on early failure", lesson);
    check_screen();
    save_for_return(lesson, "failed");
    board_run(700);
    press_button(PLAY);
    struct Question again = await_music();
    CHECK(hearts() == 3 && dots() == 0, "%d: bad restart", lesson);
    press_button(HOME);
    board_start(0);
    CHECK(chosen_lesson() == lesson, "%d: wrong bookmark", lesson);
    press_button(PLAY);
    struct Question resumed = await_music();
    same_music(lesson, &again, &resumed);
    play_answer(&resumed);
    CHECK(board.cue == CORRECT_CUE, "%d: missed resumed input", lesson);
}

static void late_failure(int lesson)
{
    open_lesson(lesson);
    for (int i = 0; i < 2; i++) {
        struct Question q = await_music();
        play_wrong_key(&q);
    }
    for (int i = 0; i < 2 * CHECKPOINT && dots() < CHECKPOINT; i++) {
        struct Question q = await_music();
        play_answer(&q);
        forget_sounds();
    }
    CHECK(dots() == CHECKPOINT && hearts() == 1, "%d: checkpoint not reached", lesson);
    struct Question q = await_music();
    play_wrong_key(&q);
    int keep = has_checkpoint(lesson);
    await(keep ? "Retry" : "Try again");
    CHECK(find_label("6 right"), "%d: lost credit at checkpoint", lesson);
    if (keep) CHECK(find_label("Retry last 6"), "%d: retry scope missing", lesson);
    check_screen();
    save_for_return(lesson, "late");
    board_start(0);
    CHECK(chosen_lesson() == lesson, "%d: failed lesson lost on boot", lesson);
    press_button(PLAY);
    CHECK(dots() == (keep ? CHECKPOINT : 0) && hearts() == HEARTS, "%d: bad checkpoint", lesson);
    complete_lesson();
    CHECK(has_passed(), "%d: did not recover", lesson);
    save_for_return(lesson, "retried");
}

/* Answer during playback, including the eighth success. After the finger
 * comes up, no previous question may carry into the next question. */
static void quick_answers(void)
{
    open_lesson(1);
    for (int count = 1; count <= QUESTIONS; count++) {
        struct Question q = await_music();
        board_run(100);
        CHECK(sounding_notes() == 1, "question %d: overlapping attacks", count);
        board.cue = NO_CUE;
        play_answer(&q);
        CHECK(board.cue == CORRECT_CUE && dots() == count, "question %d: no credit", count);
        CHECK(!sounding_notes(), "question %d: lingering note", count);
    }
    await("Lesson complete");
}

static void skip_confirmation(void)
{
    open_lesson(1);
    struct Question q = await_turn();
    play_answer(&q);
    forget_sounds();
    board_run(50);
    press_button(PLAY);
    board_run(80);
    press_button(PLAY);
    CHECK(board.cue == CORRECT_CUE && !board.tone_count && dots() == 1,
          "early skip cut the chime or started another question");
    board_run(230);
    CHECK(find_label("Skip") && !find_label(BLANK) && dots() == 1,
          "skip did not advance to the next introduction");
    board_run(120);
    CHECK(board.tone_count == 4 && board.tones[0].track == GUIDE_TRACK,
          "skip removed the next introduction");
    q = await_turn();
    play_answer(&q);
    press_button(HOME);
    CHECK(board.cue == NO_CUE && chosen_lesson() == 1 && remembered().attempt.passed == 2,
          "leaving during the chime lost credit or failed to stop");
}

static void introduction(void)
{
    board.now = 0;
    open_lesson(1);
    board_run(2000);
    uint32_t home = 1U << (MIDDLE_C - LOWEST_KEY);
    CHECK(!board.lit_keys, "choices during introduction");
    const struct Label *choices = find_label("C E G");
    CHECK(choices && choices->color == PITCH && choices->x == 60 && choices->y == 96 && choices->scale == 2,
          "opening choices outside their two character rows");
    uint16_t subject[32 * SCREEN_SIZE];
    memcpy(subject, board.pixels + 96 * SCREEN_SIZE, sizeof subject);
    /* Measure all four bands, including the space between count and meter. */
    for (int y = 48; y < 152; y++) {
        int occupied = y < 62 || (y >= 70 && y < 76) || (y >= 96 && y < 124) || y >= 150;
        int x = 0;
        while (x < SCREEN_SIZE && board.pixels[y * SCREEN_SIZE + x] == PAPER) x++;
        CHECK((x != SCREEN_SIZE) == occupied, "unexpected opening spacing at y=%d", y);
    }
    await(BLANK);
    CHECK(!memcmp(subject, board.pixels + 96 * SCREEN_SIZE, sizeof subject),
          "choices moved when the first response opened");
    CHECK(board.now < 3200 && board.lit_keys == (home | home << 4 | home << 7), "late opening or revealing lamps");
    CHECK(find_label("C E G") && find_label("Reference") && !find_label("Do "), "unclear first task");
}

/* All the tones before the answer are chords. The first isolated attack
 * must be graded, even when the correct pitch happens to be Do. */
static void solo_entry(int lesson)
{
    open_lesson(lesson);
    CHECK(!find_label("Listen first") && !find_label(BLANK), "%d: premature prompt", lesson);
    check_screen();
    struct Question q = await_turn();
    CHECK(board.tone_count == 12 + q.note_count, "%d: unexpected reference", lesson);
    for (int i = 0; i < 12; i++)
        CHECK(board.tones[i].track == GUIDE_TRACK &&
              board.tones[i].start == board.tones[i / 4 * 4].start,
              "%d: single attack before target", lesson);
    hold_button(SEL);
    board_run(120);
    int sent = reference_pitch(&q) + OCTAVE * q.band.instruments[q.voice].octave;
    CHECK(sounding_notes() == 1 && board.sounding[REFERENCE_TRACK][sent],
          "%d: no optional Do", lesson);
    release_button(SEL);
    board_run(120);
    CHECK(!sounding_notes() && hearts() == HEARTS && !dots(), "%d: SEL changed score", lesson);
    forget_sounds();
    press_button(PLAY);
    struct Question repeat = await_turn();
    same_music(lesson, &q, &repeat);
    CHECK(board.tone_count == q.note_count, "%d: extra note on replay", lesson);
    play_answer(&q);
    forget_sounds();
    struct Question next = await_turn();
    CHECK(dots() == 1 && board.tone_count == 12 + next.note_count,
          "%d: missing chords between questions", lesson);
    press_button(HOME);
    forget_sounds();
    press_button(PLAY);
    struct Question resumed = await_turn();
    same_music(lesson, &next, &resumed);
    CHECK(board.tone_count == 12 + next.note_count && board.tones[0].track == GUIDE_TRACK &&
          board.tones[12].start - board.tones[0].start >= 2990,
          "%d: resume must establish the key before the solo", lesson);
}

static void protected_start(void)
{
    for (int n = 1; n <= LESSONS; n++) {
        open_lesson(n);
        struct Question q = question_due();
        board_run(300);
        const struct Label *play = find_label("PLAY");
        CHECK(play && play->color == QUIET && !find_label(BLANK),
              "%d: PLAY or answer enabled during guard", n);
        press_button(PLAY);
        board_run(350);
        play = find_label("PLAY");
        CHECK(play && play->color == CONTROL, "%d: PLAY still locked", n);
        if (q.hides_home) {
            CHECK(find_label(BLANK) && board.tone_count && board.tones[0].track != GUIDE_TRACK,
                  "%d: hidden key revealed or delayed", n);
        } else {
            CHECK(!find_label(BLANK) && board.tone_count == 4 && find_label("Skip"),
                  "%d: premature press cancelled the introduction", n);
        }
    }
}

static void early_key(void)
{
    static uint16_t first[SCREEN_SIZE * SCREEN_SIZE];
    const int choices = 1 | (1 << MAJOR_THIRD) | (1 << PERFECT_FIFTH);
    int heard = 0;
    for (int i = 0; i < 48 && heard != choices; i++) {
        open_lesson(1);
        board_run(2600);
        int key = MIDDLE_C - LOWEST_KEY;
        hold_key(key);
        struct Question q = await_music();
        board_run(100);
        CHECK(hearts() == HEARTS && !dots() && sounding_notes() == 1,
              "held key crossed into the question");
        release_key(key);
        board_run(100);
        CHECK(find_label("Play 1 note") && find_label(BLANK), "missing single-note response");
        if (!i) memcpy(first, board.pixels, sizeof first);
        CHECK(!memcmp(first, board.pixels, sizeof first), "first display depends on the pitch");
        heard |= 1 << pitch_class(q.notes[0].pitch - MIDDLE_C);
        play_answer(&q);
        CHECK(hearts() == HEARTS && dots() == 1, "first fresh attack lost");
    }
    CHECK(heard == choices, "first response did not cover C, E and G");
    open_lesson(1);
    board_run(700);
    press_button(PLAY);
    forget_sounds();
    await_turn();
    CHECK(board.tone_count == 1 && !dots() && hearts() == HEARTS, "skip added a note");
}

static void storage_warning(void)
{
    board_start(1);
    for (int sector = 13; sector <= 14; sector++)
        memset(flash_sector(sector), 0x56, FM1_FLASH_SECTOR_BYTES);
    board_start(0);
    press_button(PLAY);
    for (int i = 0; i < HEARTS; i++) {
        await("Replay");
        CHECK(progress_is_unsaved() && find_label("Lessons") &&
              !find_label("Unsaved") && !find_label("Progress not saved"),
              "a failed save changed the lesson controls");
        check_screen();
        play_key(62); /* D is outside C E G. No save exists to read back. */
        check_screen();
        if (!i) {
            press_button(HOME);
            CHECK(find_label("Progress not saved") && find_label("Wrong note") && hearts() == 2,
                  "warning hides the correction");
            check_screen();
            board_run(1000);
            press_button(PLAY);
        }
    }
    await("Try again");
    CHECK(progress_is_unsaved() && !board.flash_erases && !board.flash_writes,
          "occupied sectors must be protected");
    check_screen();
    /* Compare the whole panel below the heading with an ordinary pause. */
    board_start(1);
    turn_knob(SELECT, 1);
    press_button(PLAY);
    await("Replay");
    press_button(HOME);
    static uint16_t paused[SCREEN_SIZE * SCREEN_SIZE];
    memcpy(paused, board.pixels, sizeof paused);
    board_start(1);
    turn_knob(SELECT, 1);
    board.bytes_until_power_fails = 0;
    press_button(PLAY);
    await("Replay");
    press_button(HOME);
    const struct Label *notice = find_label("Progress not saved");
    CHECK(notice && notice->x == CELL_WIDTH && notice->y == CELL_HEIGHT && notice->color == MUTED &&
          !find_label("Last ") && find_label("Resume") && find_label("Restart"),
          "a save error competed with navigation");
    int start = 2 * CELL_HEIGHT * SCREEN_SIZE;
    CHECK(!memcmp(paused + start, board.pixels + start, sizeof paused - start * sizeof *paused),
          "the warning displaced the divider, lessons or controls");
    check_screen();
    int tries = board.flash_tries;
    turn_knob(SELECT, 1);
    CHECK(progress_is_unsaved() && !find_label("Progress not saved") && find_label("Last 2") &&
          find_label("Back to 2") && board.flash_tries == tries, "browsing after a failure");
    turn_knob(SELECT, -1);
    press_button(PLAY);
    await("Replay");
    board.bytes_until_power_fails = -1;
    press_button(HOME);
    CHECK(!progress_is_unsaved() && find_label("Paused") && board.flash_writes,
          "no recovery on returning to the lesson list");
    board.bytes_until_power_fails = 0;
    press_button(PLAY);
    await("Replay");
    play_key(62);
    press_button(HOME);
    CHECK(find_label("Progress not saved") && find_label("Wrong note") && hearts() == 2,
          "new failure after recovery went unreported");
    check_screen();
    board_start(0);
    CHECK(find_label("Last 2") && find_label("Resume"), "pause lost on restart");
    check_screen();
}

int main(void)
{
    storage_warning();
    introduction();
    protected_start();
    quick_answers();
    skip_confirmation();
    early_key();
    for (int n = 1; n <= 14; n++) solo_entry(n);
    int tasks[4] = {0};
    for (int n = 1; n <= LESSONS; n++) {
        for (int j = 1; j < n; j++)
            CHECK(strcmp(lessons[j].title, lessons[n].title), "%d and %d: identical titles", j, n);
        for (int s = 0; s < 24; s++) inspect(n, s + 1, s % 13 - 1);
        on_panel(n, tasks);
        retry(n);
        late_failure(n);
    }
    printf("Melody %d, bass %d, chords %d, tonic %d\n", tasks[0], tasks[1], tasks[2], tasks[3]);
    CHECK(tasks[PLAY_MELODY] == 1086 && tasks[PLAY_BASS] == 417 &&
          tasks[PLAY_CHORDS] == 789 && tasks[PLAY_HOME] == 120, "wrong response counts");
    return report("short course");
}
