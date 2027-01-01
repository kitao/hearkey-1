/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "learner.h"
#include "rules.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "hearkey/composer.h"
#include "hearkey/judge.h"

/* A storage of its own, so that a look at the record changes nothing in that of the program. */
#define storage_load look_up
#define storage_save write_down
#include "hearkey/storage.c"
#undef storage_load
#undef storage_save

enum { PATIENCE = 90000, LOOK = 10, BETWEEN_KEYS = 30, MARGIN = 12 };

int number_of(const char *title)
{
    int lesson = 1;
    while (lesson < LESSONS && strcmp(lessons[lesson].title, title)) lesson++;
    CHECK(!strcmp(lessons[lesson].title, title), "there is no lesson \"%s\"", title);
    return lesson;
}

void open_lesson(int lesson)
{
    board_start(1);
    turn_knob(K1, (lesson - 1) / 10);
    turn_knob(SELECT, (lesson - 1) % 10);
    press_button(PLAY);
}

void begin_lesson(int lesson)
{
    open_lesson(lesson);
    while (find_label("Example ")) {
        board_run(UNREAD);
        press_button(PLAY);
    }
}

int chosen_lesson(void)
{
    const struct Label *cursor = find_label(CURSOR);
    for (int i = 0; cursor && i < canvas_label_count(); i++) {
        const struct Label *label = &canvas_labels()[i];
        if (label != cursor && label->y == cursor->y) return atoi(label->text);
    }
    return 0;
}

struct Progress remembered(void)
{
    struct Progress progress = {0};
    CHECK(!look_up(&progress, sizeof progress), "nothing is saved");
    return progress;
}

struct Question question_due(void)
{
    struct Question question;
    struct Progress progress = remembered();
    compose(&question, &progress.attempt);
    return question;
}

static int octave_now(void)
{
    return (board.lit_buttons >> OCTAVE_UP & 1) - (board.lit_buttons >> OCTAVE_DOWN & 1);
}

static int key_of(int pitch)
{
    return pitch - LOWEST_KEY - OCTAVE * octave_now();
}

int strike(int pitch)
{
    enum { MOST_STEPS = 2 };
    for (int i = 0; i < MOST_STEPS && key_of(pitch) < 0; i++) press_button(OCTAVE_DOWN);
    for (int i = 0; i < MOST_STEPS && key_of(pitch) >= KEYS; i++) press_button(OCTAVE_UP);
    CHECK(key_of(pitch) >= 0 && key_of(pitch) < KEYS, "no key plays %d", pitch);
    int key = clamp(key_of(pitch), 0, KEYS - 1);
    hold_key(key);
    return key;
}

void let_go(int pitch)
{
    release_key(key_of(pitch));
    board_run(BETWEEN_KEYS);
}

void play_key(int pitch)
{
    strike(pitch);
    let_go(pitch);
}

void play_answer(const struct Question *question)
{
    for (int i = 0; i < question->note_count; i++) play_key(question->notes[i].pitch);
}

void play_wrong_key_after(const struct Question *question, int found)
{
    struct Answer before = {0}, answer;
    int octave = octave_now(), pitch = LOWEST_KEY;
    for (int i = 0; i < found; i++) judge(&before, question, question->notes[i].pitch, octave);
    /* A tone of the chord would wait for the lowest one. */
    for (answer = before; judge(&answer, question, pitch, octave) != WRONG_NOTE; pitch++)
        answer = before;
    play_key(pitch);
}

void play_wrong_key(const struct Question *question)
{
    play_wrong_key_after(question, 0);
}

void check_transposed_return(int lesson, const struct Question *first, const struct Question *again)
{
    CHECK(!is_same_key(first->key, again->key), "no transposition in %d", lesson);
    CHECK(first->task == again->task && first->parts == again->parts &&
          first->is_second_part == again->is_second_part, "wrong part in %d", lesson);
    CHECK(first->note_count == again->note_count, "wrong length in %d", lesson);
    for (int i = 0; i < again->note_count; i++) {
        const struct Note *a = &first->notes[i], *b = &again->notes[i];
        CHECK(a->match == b->match && pitch_class(a->pitch - first->key.tonic) ==
              pitch_class(b->pitch - again->key.tonic), "lost note %d in %d", i, lesson);
        if (i && a->match == FROM_LAST)
            CHECK(a->pitch - a[-1].pitch == b->pitch - b[-1].pitch,
                  "changed interval at note %d in %d", i, lesson);
    }
}

/* The title of the lesson, for the messages of failed checks. */
static const char *heading(void)
{
    return canvas_labels()[0].text;
}

void await(const char *text)
{
    for (int waited = 0; !find_label(text) && waited < PATIENCE; waited += LOOK) board_run(LOOK);
    CHECK(find_label(text), "%s: \"%s\" does not appear", heading(), text);
}

void await_end_of(const char *text)
{
    for (int waited = 0; find_label(text) && waited < PATIENCE; waited += LOOK) board_run(LOOK);
    CHECK(!find_label(text), "%s: \"%s\" does not go away", heading(), text);
}

struct Question await_music(void)
{
    if (SHORT_COURSE) {
        await(BLANK);
        /* A known part already accepts keys while its cadence plays. */
        await_end_of("Skip");
    } else if (!find_label("Your turn")) await("Answer anytime");
    return question_due();
}

int is_turn(void)
{
    if (board.lit_buttons >> PLAY & 1) return 0;
    if (SHORT_COURSE) return find_label(BLANK) != NULL;
    return find_label("Answer anytime") || find_label("Your turn");
}

struct Question await_turn(void)
{
    for (int waited = 0; !is_turn() && waited < PATIENCE; waited += LOOK) board_run(LOOK);
    CHECK(is_turn(), "%s: the question never ends", heading());
    return question_due();
}

void answer_next(void)
{
    struct Question question = await_turn();
    play_answer(&question);
}

void miss_next(void)
{
    struct Question question = await_turn();
    play_wrong_key(&question);
}

/* The last lesson completes the course. */
int has_passed(void)
{
    return find_label("Lesson complete") || find_label("Course complete");
}

void complete_lesson(void)
{
    enum { MOST_LOOKS = 100000 };
    for (int looks = 0; !has_passed() && looks < MOST_LOOKS; looks++) {
        if (is_turn()) answer_next();
        board_run(LOOK);
    }
    CHECK(has_passed(), "%s does not end", heading());
    board_run(UNREAD);
}

/* Let the actual Workbench start at a failure reached by playing on the test board.
 * Save only the two simulated sectors, with no data from a real browser. */
static void write_position(const char *dir, int lesson, const char *stage, int key)
{
    char name[80];
    snprintf(name, sizeof name, "%s/%d-%s.bin", dir, lesson, stage);
    FILE *file = fopen(name, "wb");
    CHECK(file, "cannot open %s", name);
    if (!file) return;
    size_t bytes = flash_sector(15) - flash_sector(13);
    CHECK(fwrite(flash_sector(13), 1, bytes, file) == bytes, "cannot write %s", name);
    if (key >= 0) CHECK(fputc(key, file) != EOF, "cannot write final key");
    CHECK(!fclose(file), "cannot close %s", name);
}

void save_position(int lesson, const char *stage, int key)
{
    write_position(RECORDS, lesson, stage, key);
}

void save_for_return(int lesson, const char *stage)
{
    write_position(RECORDS "/returns", lesson, stage, -1);
}

void save_final_key(int lesson, const char *stage)
{
    struct Question q = await_music();
    if (q.parts == 2) {
        play_answer(&q);
        q = await_music();
    }
    for (int i = 0; i < q.note_count - 1; i++) play_key(q.notes[i].pitch);
    press_button(HOME);
    struct Attempt attempt = remembered().attempt;
    int last = q.notes[q.note_count - 1].pitch;
    int key = nearest_on_keyboard(last, attempt.answer.octave) - LOWEST_KEY -
              OCTAVE * attempt.answer.octave;
    struct Answer check = attempt.answer;
    CHECK(judge(&check, &q, LOWEST_KEY + OCTAVE * check.octave + key, check.octave) == RIGHT &&
          is_complete(&check, &q), "the saved answer needs more than the last key");
    save_position(lesson, stage, key);
}

static int overlap(const struct Label *a, int right_a, const struct Label *b, int right_b)
{
    return a->text[0] && b->text[0] && a->y < b->y + label_height(b) && b->y < a->y + label_height(a) &&
           a->x < right_b && b->x < right_a;
}

static int has_ink(const struct Label *label, int place)
{
    int step = label_width(label) / (int)strlen(label->text);
    int left = label->x + place * step;
    int color = label->color;
    for (int y = label->y; y < label->y + label_height(label); y++)
        for (int x = left; x < left + step; x++)
            if (board.pixels[y * SCREEN_SIZE + x] == color) return 1;
    return 0;
}

static void check_label(const struct Label *label, int right)
{
    if (!label->text[0]) return;
    int inside = label->x >= MARGIN && right <= SCREEN_SIZE - MARGIN && label->y >= 0 &&
                 label->y + label_height(label) <= SCREEN_SIZE;
    CHECK(inside, "%s: \"%s\" leaves the margins", heading(), label->text);
    if (!inside) return;
    if (label->legend) {
        int dots = 0;
        const uint16_t *key = board.pixels + label->y * SCREEN_SIZE + label->x;
        int dial = label->legend == KEY_SELECT || label->legend == KEY_KNOB_1;
        int gesture = label->legend == GESTURE_HOLD || label->legend == GESTURE_TAP;
        if (label->legend == UNSAVED) {
            CHECK(right - label->x == 60 && label->color == CAUTION, "warning outside five cells");
            unsigned occupied = 0;
            for (int y = 0; y < 16; y += 2)
                for (int x = 0; x < 60; x += 2)
                    if (key[y * SCREEN_SIZE + x] == CAUTION) occupied |= 1U << (x / 2);
            CHECK(occupied == 0x1dddddee, "missing warning glyphs, got %x", occupied);
            return;
        }
        int button = !dial && !gesture;
        CHECK(right - label->x == (gesture ? 36 : 48), "%s: wrong width of %s", heading(), label->text);
        int offset = dial ? 9 : label->legend == KEY_SEL ? 6 : 4;
        if (gesture) offset = label->legend == GESTURE_HOLD ? 1 : 3;
        unsigned columns = 0, rows[4] = {0};
        int color = label->color;
#ifdef HEARKEY_SHORT_COURSE
        if (button) color = color == QUIET ? LOCKED_FACE : BUTTON_FACE;
#endif
        for (int y = 0; y < 16; y += 2)
            for (int x = 0; x < right - label->x; x += 2) {
                int pixel = key[y * SCREEN_SIZE + x];
                CHECK(pixel == color || pixel == PAPER, "%s: wrong ink on %s", heading(), label->text);
                if (dial && x < 18) {
                    static const char *const face[] = {
                        "..###....", ".####....", "####.##..", "###.###..",
                        "#######..", ".#####...", "..###....", "........."
                    };
                    CHECK(pixel == (face[y/2][x/2] == '#' ? color : PAPER),
                          "%s: missing dial or pointer on %s", heading(), label->text);
                    continue;
                }
                if (button && (!y || y >= 12 || !x || x == 46)) {
                    int corner = (!x || x == 46) && (!y || y == 12);
                    CHECK(pixel == (corner || y == 14 ? PAPER : color),
                          "%s: broken button edge on %s", heading(), label->text);
                }
                if (!button ? pixel != PAPER : (x && x < 46 && y < 14 && pixel == PAPER)) {
                    int col = x / 2 - offset;
                    CHECK(col >= 0 && col < 15, "%s: off-center %s", heading(), label->text);
                    if (col >= 0 && col < 15) {
                        columns |= 1U << col;
                        rows[col / 4] |= 1U << (y / 2);
                    }
                }
                dots += pixel != PAPER;
            }
        if (button) dots = 24 * 7 - 4 - dots;
        CHECK(dots > 20 && dots < 72, "%s: missing letters on %s", heading(), label->text);
        int letters = label->legend == KEY_SEL || label->legend == GESTURE_TAP ? 3 : 4;
        unsigned expected = letters == 3 ? 0x777 : label->legend == KEY_KNOB_1 ? 0x6ef7 : 0x7777;
        CHECK(columns == expected, "%s: uneven lettering %s", heading(), label->text);
        for (int i = 0; i < letters; i++)
            CHECK(rows[i] == 0x3e, "%s: uneven baseline in %s", heading(), label->text);
        return;
    }
    for (int i = 0; label->text[i]; i++)
        CHECK(label->text[i] == ' ' || has_ink(label, i), "%s: %d of \"%s\" is not drawn",
              heading(), i, label->text);
}

void check_screen(void)
{
    const struct Label *labels = canvas_labels();
    int count = canvas_label_count(), right[MAX_LABELS];
    if (SHORT_COURSE) {
        for (int y = 0; y < SCREEN_SIZE; y++)
            CHECK(board.pixels[y * SCREEN_SIZE] == PAPER &&
                  board.pixels[(y + 1) * SCREEN_SIZE - 1] == PAPER,
                  "%s: LCD ground changes at row %d", heading(), y);
    }
    CHECK(count < MAX_LABELS, "%s: the screen is full", heading());
    for (int i = 0; i < count; i++) {
        const struct Label *label = &labels[i];
        right[i] = label->x + label_width(label);
        check_label(label, right[i]);
        if (SHORT_COURSE)
            CHECK(label->x % 12 == 0 && label->y % 16 == 0 && right[i] % 12 == 0 &&
                  label_height(label) % 16 == 0,
                  "%s: %s off the character grid at %d,%d", heading(), label->text, label->x, label->y);
        if (SHORT_COURSE && label->legend && label->x == MARGIN)
            CHECK(i + 1 < count && labels[i + 1].y == label->y &&
                  labels[i + 1].x == MARGIN + LEGEND_WIDTH + CELL_WIDTH,
                  "%s: %s action outside its column", heading(), label->text);
        if (SHORT_COURSE && !strcmp(label->text, "PLAY") && label->x == MARGIN)
            CHECK(label->legend == KEY_PLAY && (label->y == 176 ||
                  (label->y == 160 && i + 1 < count && labels[i + 1].legend == GESTURE_HOLD)),
                  "%s: PLAY moved", heading());
        if (SHORT_COURSE && label->text[0]) {
            for (int j = 0; j < count; j++) {
                if (labels[j].text[0]) continue;
                int rule = labels[j].y;
                CHECK(label->y >= rule + CELL_HEIGHT || label->y + label_height(label) <= rule ||
                      label->x >= labels[j].x + label_width(&labels[j]) + CELL_WIDTH || right[i] + CELL_WIDTH <= labels[j].x,
                      "%s: %s crowds divider at %d", heading(), label->text, rule);
            }
        }
        for (int j = 0; j < i; j++)
            CHECK(!overlap(label, right[i], &labels[j], right[j]),
                  "%s: \"%s\" covers \"%s\"", heading(),
                  label->text, labels[j].text);
    }
}

static int count_pictures(const char *picture, enum Color color)
{
    int count = 0;
    for (int i = 0; i < canvas_label_count(); i++) {
        const struct Label *label = &canvas_labels()[i];
        if (label->color == color && !strcmp(label->text, picture)) count++;
    }
    return count;
}

int hearts(void)
{
    return count_pictures(HEART, LOVE);
}

int dots(void)
{
    return count_pictures(DOT, ACCENT);
}

int rings(void)
{
    return count_pictures(RING, SHORT_COURSE ? NUMBER : INK);
}

int empty_dots(void)
{
    return count_pictures(SMALL_DOT, QUIET);
}

/* Among the pictures of one kind. */
static unsigned find_lit(const char *dark, const char *lit)
{
    unsigned places = 0;
    for (int i = 0, place = 0; i < canvas_label_count(); i++) {
        const struct Label *label = &canvas_labels()[i];
        int is_lit = !strcmp(label->text, lit);
        if (is_lit && label->color == PITCH) places |= 1U << place;
        place += is_lit || !strcmp(label->text, dark);
    }
    return places;
}

unsigned lit_blanks(void)
{
    return find_lit(BLANK, NOTE);
}

unsigned lit_rests(void)
{
    return find_lit(REST, REST);
}

/* Semitones above C or above Do. */
static int read_name(const char **text)
{
    static const struct {
        const char *name;
        int semitones;
    } names[] = {{"Do", 0}, {"Re", 2}, {"Mi", 4}, {"Fa", 5}, {"Sol", 7}, {"La", 9}, {"Ti", 11},
                 {"C", 0}, {"D", 2}, {"E", 4}, {"F", 5}, {"G", 7}, {"A", 9}, {"B", 11}};
    for (int i = 0; i < (int)(sizeof names / sizeof *names); i++) {
        int length = strlen(names[i].name);
        if (strncmp(*text, names[i].name, length)) continue;
        *text += length;
        int semitones = names[i].semitones;
        if (**text == '#' || **text == '~') semitones += *(*text)++ == '#' ? 1 : -1;
        return semitones;
    }
    CHECK(0, "%s: nobody can read \"%s\"", heading(), *text);
    *text += strlen(*text);
    return 0;
}

/* The names of the answer stand above the middle, one label for each note or chord. */
static int is_name(const struct Label *label)
{
    enum { MIDDLE = 113 };
    if (SHORT_COURSE) return label->y >= 112 && label->y < 144 &&
                             (label->color == PITCH || label->color == CAUTION);
    return label->y < MIDDLE && (label->color == PITCH || label->color == CAUTION);
}

int marked_name(void)
{
    for (int i = 0, place = 0; i < canvas_label_count(); i++) {
        const struct Label *label = &canvas_labels()[i];
        if (is_name(label) && label->color == CAUTION) return place;
        place += is_name(label);
    }
    return -1;
}

int read_names(const struct Question *question, int classes[MAX_NOTES])
{
    struct Key key = question->key;
    int home = !SHORT_COURSE && question->is_sung ? (key.is_minor ? relative_key(key) : key).tonic : 0;
    int count = 0;
    for (int i = 0; i < canvas_label_count(); i++) {
        const struct Label *label = &canvas_labels()[i];
        const char *text = label->text;
        if (!is_name(label)) continue;
        while (*text && count < MAX_NOTES)
            if (*text == ' ') text++;
            else classes[count++] = pitch_class(home + read_name(&text));
    }
    return count;
}
