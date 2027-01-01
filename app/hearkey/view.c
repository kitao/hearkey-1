/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "view.h"

#include <string.h>

#include "canvas.h"
#include "names.h"

/* Everything on the LCD that can change while the trainer stays the same. */
struct Signals {
    enum LeadIn lead_in;
    int question, answer, begun;
    int reference, lit, can_sound, unsaved;
    uint8_t notes[MAX_NOTES], rests[MAX_RESTS];
};

static struct Signals signals;
static struct Trainer shown;
static int complete, notice_seen;

void view_init(void)
{
    canvas_init();
    complete = notice_seen = 0;
}

static struct Signals read_signals(const struct Trainer *trainer)
{
    struct Signals now = {
        .lead_in = present_lead_in(),
        .question = has_question_begun(),
        .answer = is_answer_performed(),
        .begun = notes_begun(),
        .reference = has_reference(trainer),
        .lit = is_reference_lit(trainer),
        .can_sound = can_sound_reference(trainer),
        .unsaved = progress_is_unsaved()
    };
    if (SHORT_COURSE) return now;
    for (int i = 0; i < trainer->question.note_count; i++) now.notes[i] = note_sounds(i);
    for (int i = 0; i < trainer->question.rest_count; i++) now.rests[i] = rest_sounds(i);
    return now;
}

/* In the study, the coordinates passed to the Workbench refer to whole
 * character locations. Keep the row numbers here in reading order. */
enum {
    LEFT_EDGE = CELL_WIDTH, RIGHT_EDGE = 19 * CELL_WIDTH, CENTER = 10 * CELL_WIDTH,
    HALF_CELL = CELL_WIDTH / 2, LINE_HEIGHT = SHORT_COURSE ? CELL_HEIGHT : 19,
    TITLE_ROW = SHORT_COURSE ? CELL_HEIGHT : 12,
    TITLE_RULE = SHORT_COURSE ? 3 * CELL_HEIGHT : 50,
    TASK_ROW = 56, ANSWER_ROW = 75, HINT_ROW = 94, REFERENCE_ROW = 113,
    PROGRESS_ROW = SHORT_COURSE ? 3 * CELL_HEIGHT : 132,
    METER_ROW = 4 * CELL_HEIGHT,
    PART_ROW = 5 * CELL_HEIGHT,
    SUBJECT_ROW = 6 * CELL_HEIGHT,
    ERROR_ROW = PART_ROW,
    CONTROL_RULE = 9 * CELL_HEIGHT,
    STATUS_ROW = SHORT_COURSE ? 10 * CELL_HEIGHT : 151,
    SEL_ROW = STATUS_ROW,
    ACTION_RULE = 170,
    ACTION_ROW = SHORT_COURSE ? 11 * CELL_HEIGHT : 176,
    SELECT_ROW = SHORT_COURSE ? 12 * CELL_HEIGHT : 195,
    FOOTER_ROW = SHORT_COURSE ? 13 * CELL_HEIGHT : 213,
    ACTION_COLUMN = LEFT_EDGE + LEGEND_WIDTH + CELL_WIDTH
};

static int centered(int width)
{
    if (SHORT_COURSE) return CENTER - width / (2 * CELL_WIDTH) * CELL_WIDTH;
    return CENTER - width / 2;
}

static void append_number(char *text, int number)
{
    if (number > 9) append_number(text, number / 10);
    strncat(text, &"0123456789"[number % 10], 1);
}

static void draw_left(int y, enum Color color, const char *text)
{
    canvas_text(LEFT_EDGE, y, color, text);
}

static void draw_right(int y, enum Color color, const char *text)
{
    canvas_text(RIGHT_EDGE - CELL_WIDTH * (int)strlen(text), y, color, text);
}

static void draw_centered(int y, enum Color color, const char *text)
{
    canvas_text(centered(CELL_WIDTH * (int)strlen(text)), y, color, text);
}

static void draw_numbered(int x, int y, enum Color color, const char *label, int number)
{
    char text[MAX_COLUMNS + 1] = "";
    strcat(text, label);
    append_number(text, number);
    canvas_text(x, y, color, text);
}

/* The character generator has one enlargement mode: two cells per letter. */
static void draw_focus(int y, enum Color color, const char *text)
{
    int width = canvas_width(text);
    int scale = 2 * width <= RIGHT_EDGE - LEFT_EDGE ? 2 : 1;
    canvas_scaled(centered(width * scale), y, color, text, scale);
}

/* In the study a two-line entry is one block. Its second line starts
 * directly under the subject. Only a returning skill carries a plus. */
static void draw_title(int y, enum Color color, int lesson, int selected, int number_width)
{
    int in_lesson = SHORT_COURSE && y == TITLE_ROW;
    int start = in_lesson ? LEFT_EDGE : LEFT_EDGE + CELL_WIDTH;
    char number[MAX_COLUMNS + 1] = "", first[MAX_COLUMNS + 1] = "";
    append_number(number, lesson);
    if (number_width) start += number_width - canvas_width(number);
    int x = start + canvas_width(number) + CELL_WIDTH;
    const char *title = lessons[lesson].title;
    const char *review = return_title(&lessons[lesson]);
    int right = SHORT_COURSE && !in_lesson ? RIGHT_EDGE : RIGHT_EDGE - CELL_WIDTH;
    int length = strlen(title), room = (right - x) / CELL_WIDTH;
    if (SHORT_COURSE && length > room) {
        int split = 0;
        for (int i = 1; i <= room; i++) {
            int right_length = length - i - 1;
            if (title[i] != ' ' || right_length > room) continue;
            if (!split || distance(i, right_length) <= distance(split, length - split - 1))
                split = i;
        }
        length = split;
    } else if (length > room) {
        length = room;
        while (length && title[length] != ' ') length--;
    }
    if (selected) canvas_text(LEFT_EDGE, y, SHORT_COURSE ? NUMBER : CONTROL, CURSOR);
    canvas_text(start, y, SHORT_COURSE && !in_lesson && !selected ? FAINT : NUMBER, number);
    strncat(first, title, length);
    canvas_text(x, y, color, first);
    if (review) {
        enum Color secondary = SHORT_COURSE ? color : color == INK ? MUTED : FAINT;
        canvas_text(x - (SHORT_COURSE ? 2 * CELL_WIDTH : CELL_WIDTH + HALF_CELL), y + 16, secondary, "+");
        canvas_text(x, y + 16, secondary, review);
    } else if (title[length]) {
        canvas_text(SHORT_COURSE ? x : start, y + (SHORT_COURSE ? 16 : LINE_HEIGHT),
                    color, title + length + 1);
    }
}

static void draw_play_action(const struct Trainer *trainer, const char *action)
{
    int locked = trainer->play_locked && trainer->mode != BROWSING;
    enum Color color = locked ? QUIET : CONTROL;
    int end = canvas_control(LEFT_EDGE, ACTION_ROW, color, KEY_PLAY);
    int x = SHORT_COURSE ? ACTION_COLUMN : end + CELL_WIDTH;
    int primary = trainer->mode == BROWSING || trainer->mode == RESULT;
    enum Color ink = locked ? QUIET : primary ? INK : FAINT;
    canvas_text(x, ACTION_ROW, SHORT_COURSE ? ink : INK, action);
}

/* A control and what it does. Returns where the text ends. */
static int draw_action(int x, int y, enum Legend control, int gap, const char *action)
{
    int end = canvas_control(x, y, CONTROL, control);
    int start = SHORT_COURSE && x == LEFT_EDGE ? ACTION_COLUMN : end + gap;
    return canvas_text(start, y, SHORT_COURSE ? FAINT : INK, action);
}

/* The middle column holds either the gesture or the distance. */
static void draw_gesture(int y, enum Legend gesture, enum Color ink, const char *verb)
{
    canvas_control(LEFT_EDGE, y, CONTROL, KEY_PLAY);
    int end = canvas_control(ACTION_COLUMN, y, ink, gesture);
    canvas_text(end + CELL_WIDTH, y, ink, verb);
}

static void draw_step(int y, enum Legend dial)
{
    int single = dial == KEY_SELECT;
    canvas_control(LEFT_EDGE, y, CONTROL, dial);
    int end = canvas_text(ACTION_COLUMN, y, FAINT, single ? PLUS_MINUS "1" : PLUS_MINUS "10");
    canvas_text(end + CELL_WIDTH, y, FAINT, single ? "lesson" : "lessons");
}

static void draw_footer(const struct Trainer *trainer)
{
    int list = trainer->mode == BROWSING;
    if (SHORT_COURSE) {
        canvas_rule(CONTROL_RULE);
        draw_step(SELECT_ROW, KEY_SELECT);
    }
    if (!list) {
        if (!SHORT_COURSE) draw_action(LEFT_EDGE, SELECT_ROW, KEY_SELECT, CELL_WIDTH, "Lesson");
        draw_action(LEFT_EDGE, FOOTER_ROW, KEY_HOME, CELL_WIDTH, SHORT_COURSE ? "Lessons" : "Menu");
        if (!SHORT_COURSE && signals.unsaved) draw_right(FOOTER_ROW, CAUTION, "Unsaved");
    } else if (SHORT_COURSE) {
        draw_step(FOOTER_ROW, KEY_KNOB_1);
    } else {
        int two_dials = COURSE_SIZE > 10;
        int end = draw_action(LEFT_EDGE, SELECT_ROW, KEY_SELECT, HALF_CELL,
                              two_dials ? PLUS_MINUS "1" : PLUS_MINUS "1 lesson");
        if (trainer->cursor != next_lesson(trainer))
            draw_action(two_dials ? end + CELL_WIDTH : LEFT_EDGE, two_dials ? SELECT_ROW : FOOTER_ROW,
                        KEY_HOME, HALF_CELL, "Back");
        if (two_dials)
            draw_action(LEFT_EDGE, FOOTER_ROW, KEY_KNOB_1, HALF_CELL, PLUS_MINUS "10 lessons");
    }
}

static void draw_hearts(const struct Attempt *attempt, int y)
{
    for (int i = 0; i < HEARTS; i++) {
        int x = RIGHT_EDGE - (HEARTS - i) * CELL_WIDTH;
        if (i < hearts_left(attempt)) canvas_text(x, y, LOVE, HEART);
        else canvas_text(x, y, QUIET, EMPTY_HEART);
    }
}

static void draw_mistake(enum Verdict verdict, int y)
{
    static const char *const names[] = {
        [WRONG_NOTE] = "Wrong note",
        [WRONG_DIRECTION] = "Wrong direction",
        [NOT_LOWEST] = SHORT_COURSE ? "Bass first" : "Not the lowest",
    };
    if (SHORT_COURSE && y == ERROR_ROW) draw_centered(y, CAUTION, names[verdict]);
    else draw_left(y, CAUTION, names[verdict]);
}

/* The list of lessons. */

static void draw_lesson_entry(const struct Trainer *trainer, int lesson, int y, int number_width)
{
    int is_chosen = lesson == trainer->cursor;
    draw_title(y, is_chosen ? INK : FAINT, lesson, is_chosen, number_width);
}

static int would_lose_place(const struct Trainer *trainer)
{
    const struct Attempt *attempt = &trainer->progress.attempt;
    return trainer->cursor != attempt->lesson &&
           (is_under_way(attempt) || can_retry_section(&trainer->progress));
}

/* At the default selection, show the alternate gesture or the goal. */
static void draw_list_hint(const struct Trainer *trainer)
{
    const struct Attempt *attempt = &trainer->progress.attempt;
    if (can_resume(trainer)) {
        if (SHORT_COURSE) {
            draw_gesture(STATUS_ROW, GESTURE_HOLD, FAINT, "Restart");
            return;
        }
        int end = canvas_text(LEFT_EDGE, STATUS_ROW, MUTED, "Hold");
        end = canvas_control(end + CELL_WIDTH, STATUS_ROW, CONTROL, KEY_PLAY);
        canvas_text(end + 2 * CELL_WIDTH, STATUS_ROW, MUTED, "Restart");
    } else if (!SHORT_COURSE && would_lose_place(trainer)) {
        draw_numbered(LEFT_EDGE, STATUS_ROW, CAUTION, "Lose place in ", attempt->lesson);
    } else {
        char text[MAX_COLUMNS + 1] = "";
#ifdef HEARKEY_CHECKPOINT_TRIAL
        append_number(text, HEARTS);
        draw_left(STATUS_ROW, MUTED, strcat(text, " hearts per half"));
#else
        int halves = has_checkpoint(trainer->cursor);
        if (halves) {
            append_number(text, CHECKPOINT);
            strcat(text, "+");
        }
        append_number(text, halves ? CHECKPOINT : QUESTIONS);
        int end = canvas_text(LEFT_EDGE, STATUS_ROW, MUTED, strcat(text, SHORT_COURSE && halves ? " right" : " right,"));
        int space = halves && !SHORT_COURSE ? HALF_CELL : CELL_WIDTH;
        text[0] = '\0';
        append_number(text, HEARTS);
        end = canvas_text(end + space, STATUS_ROW, MUTED, text);
        canvas_text(end + space, STATUS_ROW, MUTED, "hearts");
#endif
    }
}

static void draw_list(const struct Trainer *trainer)
{
    enum { HEADING_RULE = SHORT_COURSE ? 2 * CELL_HEIGHT : 31, FIRST_ENTRY = SHORT_COURSE ? 3 * CELL_HEIGHT : 37,
           ENTRY_HEIGHT = SHORT_COURSE ? 2 * CELL_HEIGHT : 37 };
    int notice = SHORT_COURSE && signals.unsaved;
    int unsaved = !SHORT_COURSE && signals.unsaved;
    /* After the buzzer, the cost belongs only beside the lesson we can resume. */
    int show_miss = trainer->paused_miss && (trainer->play_locked || can_resume(trainer));
    int entries = unsaved || show_miss ? 2 : 3;
    int first = clamp(position_of(trainer->cursor) - (entries - 1) / 2, 0, COURSE_SIZE - entries);
    if (notice) draw_left(TITLE_ROW, MUTED, "Progress not saved");
    else if (unsaved) draw_left(TITLE_ROW, CAUTION, "Unsaved");
    else draw_left(TITLE_ROW, SHORT_COURSE ? MUTED : INK, is_paused(trainer) ? "Paused" : "HEARKEY-1");
    const struct Attempt *last = &trainer->progress.attempt;
    if (!notice && trainer->has_lesson) {
        char label[MAX_COLUMNS + 1] = "Last ";
        append_number(label, last->lesson);
        draw_right(TITLE_ROW, SHORT_COURSE ? FAINT : MUTED, label);
    }
    int extra = 0;
    if (unsaved) {
        extra += LINE_HEIGHT;
        draw_left(TITLE_ROW + extra, CAUTION, "Lost on power-off");
    }
    if (show_miss) {
        extra += LINE_HEIGHT;
        draw_mistake(trainer->verdict, TITLE_ROW + extra);
        draw_hearts(last, TITLE_ROW + extra);
    } else if (unsaved) {
        extra += LINE_HEIGHT;
        draw_left(TITLE_ROW + extra, INK, "Keep playing");
    }
    canvas_rule(HEADING_RULE + extra);
    char last_number[MAX_COLUMNS + 1] = "";
    if (SHORT_COURSE) append_number(last_number, lesson_at(first + entries - 1));
    for (int i = 0; i < entries; i++)
        draw_lesson_entry(trainer, lesson_at(first + i), FIRST_ENTRY + extra + i * ENTRY_HEIGHT,
                          canvas_width(last_number));
    if (!SHORT_COURSE) canvas_rule(ACTION_RULE);
    int home = next_lesson(trainer);
    if (SHORT_COURSE && trainer->cursor != home) {
        canvas_control(LEFT_EDGE, STATUS_ROW, CONTROL, KEY_HOME);
        draw_numbered(ACTION_COLUMN, STATUS_ROW, FAINT, "Back to ", home);
        char start[MAX_COLUMNS + 1] = "Start ";
        append_number(start, trainer->cursor);
        draw_play_action(trainer, start);
        return;
    }
    draw_list_hint(trainer);
    int retry = can_retry_section(&trainer->progress) && trainer->cursor == last->lesson;
    if (SHORT_COURSE && can_resume(trainer)) draw_gesture(ACTION_ROW, GESTURE_TAP, INK, "Resume");
    else draw_play_action(trainer, retry ? "Retry last 6" : can_resume(trainer) ? "Resume" : "Start");
}

/* A question. */

static int chord_count(const struct Question *question)
{
    int count = 0;
    for (int i = 0; i < question->note_count; i++)
        count += question->notes[i].match == TOGETHER && question->notes[i - 1].match != TOGETHER;
    return count;
}

/* A bass that moves on under its chord is asked for after it. */
static int has_moving_bass(const struct Question *question)
{
    int last = question->note_count - 1;
    return chord_count(question) && question->notes[last].match != TOGETHER;
}

static const char *describe_chords(const struct Question *question)
{
    if (has_moving_bass(question)) return "Play each chord";
    return chord_count(question) == 1 ? "Play the chord" : "Play the chords";
}

static const char *describe_task(const struct Question *question)
{
    int is_single = question->note_count == 1;
    switch (question->task) {
    case PLAY_MELODY:
        return is_single ? "Play the note" : "Play the melody";
    case PLAY_BASS: return is_single ? "Play the bass note" : "Play the bass";
    case PLAY_CHORDS: return describe_chords(question);
    default: return "Play the home note";
    }
}

/* What cannot be guessed from the task. */
static const char *choose_hint(const struct Question *question)
{
    if (question->has_line_above) return "Below the top line";
    if (has_moving_bass(question)) return "Then its 2nd bass";
    if (question->task == PLAY_CHORDS) return "Lowest note first";
    if (question->task == PLAY_HOME && !question->hides_home) return "In the last key";
    return "";
}

static void draw_task(const struct Trainer *trainer)
{
    if (trainer->mode == CONFIRMING) {
        draw_left(TASK_ROW, INK, "Your answer");
        return;
    }
    const struct Question *question = &trainer->question;
    char task[MAX_COLUMNS + 1];
    strcpy(task, describe_task(question));
    if (!is_question_open(trainer)) memcpy(task, "Hear", 4);
    draw_left(TASK_ROW, INK, task);
    draw_left(HINT_ROW, MUTED, choose_hint(question));
}

/* The reference is not called home where home is asked for. */
static const char *home_name(const struct Question *question)
{
    return question->key.is_minor ? "La" : "Do";
}

/* The note that SEL plays and that a key shows with its light. */
static void draw_reference(const struct Trainer *trainer)
{
    const struct Question *question = &trainer->question;
    char text[MAX_COLUMNS + 1] = "";
    if (SHORT_COURSE) {
        enum Color color = signals.can_sound ? CONTROL : QUIET;
        canvas_control(LEFT_EDGE, SEL_ROW, color, KEY_SEL);
        if (signals.lit) {
            append_tonic(text, question->key);
            canvas_text(ACTION_COLUMN, SEL_ROW, PITCH, LIT_KEY);
            canvas_text(ACTION_COLUMN + 2 * CELL_WIDTH, SEL_ROW, PITCH, text);
        } else {
            enum Color ink = signals.can_sound ? FAINT : QUIET;
            int end = canvas_text(ACTION_COLUMN, SEL_ROW, ink, "Reference");
            if (!question->hides_home) {
                append_tonic(text, question->key);
                canvas_text(end + CELL_WIDTH, SEL_ROW, ink, text);
            }
        }
        return;
    }
    if (!question->hides_home) strcat(strcat(text, home_name(question)), " = ");
    append_tonic(text, question->key);
    enum Color color = signals.can_sound ? CONTROL : QUIET;
    int end = canvas_text(LEFT_EDGE, REFERENCE_ROW, color, "SEL");
    if (signals.lit)
        canvas_text(end + HALF_CELL, REFERENCE_ROW, PITCH, LIT_KEY);
    canvas_text(end + 2 * CELL_WIDTH, REFERENCE_ROW, PITCH, text);
    if (trainer->octave)
        draw_right(REFERENCE_ROW, MUTED, trainer->octave < 0 ? "OCT-1" : "OCT+1");
}

/* Lay out the complete line once. Its size and gaps cannot depend on
 * the number of keys already found or on the current playhead. */
struct Mark {
    int left, gaps, boundaries;
    enum Color color;
    const char *symbol;
};

static void draw_blanks(const struct Trainer *trainer)
{
    const struct Question *q = &trainer->question;
    struct Mark marks[MAX_NOTES + MAX_RESTS];
    int chords = chord_count(q), found = notes_found(&trainer->progress.attempt.answer);
    int width = 0, count = 0, rest = 0, gaps = 0, boundaries = 0;
    if (!SHORT_COURSE && trainer->mode != CONFIRMING && !trainer->silent_resume && is_single_note(q))
        draw_right(ANSWER_ROW, MUTED, "Same instrument");
    for (int i = 0; i <= q->note_count; i++) {
        int end = i == q->note_count ? UINT8_MAX : q->notes[i].at;
        int before = rest;
        while (rest < q->rest_count && q->rests[rest].at < end) {
            enum Color color = SHORT_COURSE ? NUMBER : signals.rests[rest] ? PITCH : QUIET;
            if (SHORT_COURSE && i && rest == before) gaps++;
            marks[count++] = (struct Mark){width, gaps, boundaries, color, REST};
            rest++;
            width += canvas_width(REST);
        }
        if (i == q->note_count) break;
        if (rest > before || (i && chords && q->notes[i].match != TOGETHER)) {
            if (!SHORT_COURSE) width += HALF_CELL;
            else if (rest > before) gaps++;
            else boundaries++;
        }
        int accepted = trainer->mode == CONFIRMING || i < found;
        enum Color color = accepted ? ACCENT : signals.notes[i] ? PITCH : i == found ? (SHORT_COURSE ? NUMBER : INK) : QUIET;
        marks[count++] = (struct Mark){width, gaps, boundaries, color, accepted || signals.notes[i] ? NOTE : BLANK};
        width += CELL_WIDTH;
    }
    /* Preserve the spaces between chords. Only if the line would overflow,
     * a pair of consecutive listening chords uses the double pulse glyph. */
    int room = RIGHT_EDGE - LEFT_EDGE;
    int required = width + boundaries * CELL_WIDTH;
    if (SHORT_COURSE && required > room) {
        int packed = 0;
        for (int i = 0; i < count; i++) {
            struct Mark mark = marks[i];
            mark.left = packed * CELL_WIDTH;
            if (mark.symbol[0] == REST[0] && i + 1 < count && marks[i + 1].symbol[0] == REST[0]) {
                mark.symbol = REST_PAIR;
                i++;
            }
            marks[packed++] = mark;
        }
        count = packed;
        required = (count + boundaries) * CELL_WIDTH;
    }
    int gap = required + gaps * CELL_WIDTH <= room ? CELL_WIDTH : 0;
    int span = required + gaps * gap;
    int x = SHORT_COURSE ? centered(span) : LEFT_EDGE;
    int y = SHORT_COURSE ? CONTROL_RULE - CELL_HEIGHT : ANSWER_ROW;
    if (SHORT_COURSE && *degree_choices(&lessons[trainer->progress.attempt.lesson])) {
        /* A bare box below a pitch looks like a cursor. Center the count
         * with its boxes, giving any spare column to the right margin. */
        int done = trainer->mode == CONFIRMING;
        char label[MAX_COLUMNS + 1] = "";
        if (!done) strcpy(label, "Play ");
        append_number(label, q->note_count);
        strcat(label, q->note_count == 1 ? " note" : " notes");
        if (done) strcat(label, " done");
        int total = canvas_width(label) + CELL_WIDTH + span;
        int left = LEFT_EDGE + (room - total) / (2 * CELL_WIDTH) * CELL_WIDTH;
        x = canvas_text(left, y, MUTED, label) + CELL_WIDTH;
    }
    for (int i = 0; i < count; i++) {
        int left = marks[i].left + marks[i].boundaries * CELL_WIDTH + marks[i].gaps * gap;
        canvas_text(x + left, y, marks[i].color, marks[i].symbol);
    }
}

/* The place of the missed note or chord in the answer, counted from 0. */
static int find_mistake(const struct Trainer *trainer)
{
    int place = 0;
    for (int i = 1; i <= trainer->missed_note; i++)
        place += trainer->question.notes[i].match != TOGETHER;
    return place;
}

struct NameRows {
    int split, gap;
};

/* Only the longer row tightens to keep two passages together. */
static int name_gap(const struct Question *q, struct NameRows rows, int place)
{
    if (SHORT_COURSE || rows.split == NONE || q->task == PLAY_CHORDS) return CELL_WIDTH;
    int count = q->note_count;
    int row = place < rows.split ? rows.split : count - rows.split;
    if (row <= (count + 1) / 2) return CELL_WIDTH;
    return q->notes[place - 1].context == q->notes[place].context ? rows.gap : 16;
}

static int rows_fit(const struct Question *q, struct NameRows rows, int left, int right)
{
    int width[] = {left * CELL_WIDTH, right * CELL_WIDTH};
    if (q->task != PLAY_CHORDS)
        for (int i = 1; i < q->note_count; i++)
            if (i != rows.split) width[i > rows.split] += name_gap(q, rows, i) - CELL_WIDTH;
    return width[0] <= RIGHT_EDGE - LEFT_EDGE && width[1] <= RIGHT_EDGE - LEFT_EDGE;
}

/* Prefer a whole passage and at least a rounded third of the notes on each row.
 * A chord and its moving bass belong on the same row when they fit. */
static struct NameRows second_row(const struct Question *q, const char *names)
{
    struct NameRows best = {NONE, 8};
    int length = strlen(names);
    if (length * CELL_WIDTH <= RIGHT_EDGE - LEFT_EDGE) return best;
    int minimum = (q->note_count + 1) / 3;
    int score = 2 * MAX_NOTES, place = 0;
    const char *next = names;
    for (int i = 1; i < q->note_count; i++) {
        if (q->notes[i].match == TOGETHER) continue;
        next = strchr(next, ' ') + 1;
        struct NameRows rows = {++place, 8};
        int offset = next - names;
        int difference = distance(i, q->note_count - i);
        int passage = q->task != PLAY_CHORDS && i >= minimum && q->note_count - i >= minimum &&
                      q->notes[i - 1].context != q->notes[i].context;
        if (!rows_fit(q, rows, offset - 1, length - offset)) {
            if (SHORT_COURSE || !passage) continue;
            rows.gap = 7;
            if (!rows_fit(q, rows, offset - 1, length - offset)) continue;
        }
        if (q->task == PLAY_CHORDS) {
            int chord = i + 1 < q->note_count && q->notes[i + 1].match == TOGETHER;
            if (!chord) difference += MAX_NOTES;
        } else if (passage) difference -= rows.gap == 8 ? 2 * MAX_NOTES : MAX_NOTES;
        if (difference <= score) {
            score = difference;
            best = rows;
        }
    }
    return best;
}

/* Lay out the whole answer before revealing the first note. A chord
 * that grows one note at a time must never jump to the next line. */
static void draw_names(const struct Question *question, int count, int mistake, int bass_first)
{
    if (!count) return;
    char text[MAX_NAMES_LENGTH];
    write_names(text, question, question->note_count);
    struct NameRows rows = second_row(question, text);
    if (count < question->note_count) write_names(text, question, count);
    const char *names = text;
    int x = LEFT_EDGE, y = SHORT_COURSE ? 7 * CELL_HEIGHT : ANSWER_ROW;
    int single = SHORT_COURSE && rows.split == NONE;
    int room = RIGHT_EDGE - LEFT_EDGE;
    int gap = bass_first && single && canvas_width(text) + CELL_WIDTH <= room ? CELL_WIDTH : 0;
    int width_needed = canvas_width(text) + gap;
    int scale = single && width_needed * 2 <= room ? 2 : 1;
    if (single) x = centered(width_needed * scale);
    for (int place = 0; *names; place++) {
        char name[MAX_COLUMNS + 1] = "";
        strncat(name, names, strcspn(names, " "));
        int width = canvas_width(name) * scale;
        if (place == rows.split) {
            x = LEFT_EDGE;
            y += LINE_HEIGHT;
        } else if (place) {
            x += name_gap(question, rows, place) * scale;
        }
        if (place == mistake && bass_first) {
            int cut = 1 + (name[1] == '~' || name[1] == '#');
            char low[3] = "";
            strncat(low, name, cut);
            int end = canvas_scaled(x, y, CAUTION, low, scale);
            canvas_scaled(end + gap * scale, y, PITCH, name + cut, scale);
            width += gap * scale;
        } else canvas_scaled(x, y, place == mistake ? CAUTION : PITCH, name, scale);
        x += width;
        names += strlen(name);
        names += *names == ' ';
    }
}

/* Name every note, but say when only a fragment sounds. */
static int plays_excerpt(const struct Trainer *trainer)
{
    const struct Question *question = &trainer->question;
    if (question->note_count > 1) {
        const struct Note *missed = &question->notes[trainer->missed_note];
        if (question->notes[0].at < missed->context ||
            question->notes[question->note_count - 1].at >= missed->until)
            return 1;
    }
    return 0;
}

static void draw_answer(const struct Trainer *trainer)
{
    int count = trainer->mode == EXPLAINING
                    ? (signals.question ? trainer->question.note_count : 0) : signals.begun;
    if (trainer->mode == PRESENTING) {
        int total = example_count(&lessons[trainer->progress.attempt.lesson]);
        char text[MAX_COLUMNS + 1] = "Example ";
        append_number(text, total - trainer->examples_left);
        strcat(text, " of ");
        append_number(text, total);
        draw_left(TASK_ROW, INK, text);
        const struct Question *question = &trainer->question;
        if (question->note_count == 1) {
            if (question->task == PLAY_BASS) draw_left(HINT_ROW, MUTED, "Hear the bass note");
            if (question->task == PLAY_MELODY) draw_left(HINT_ROW, MUTED, "Hear the melody");
        }
        if (question->note_count == 2 && question->notes[1].match == FROM_LAST)
            draw_left(HINT_ROW, MUTED, "Notes + direction");
    } else {
        draw_left(TASK_ROW, INK, trainer->mode == RETURNING ? "Hear the way home" :
                  plays_excerpt(trainer) ? "Hear an excerpt" : "Hear the answer");
        if (trainer->mode == RETURNING || is_single_note(&trainer->question))
            draw_left(trainer->mode == RETURNING ? REFERENCE_ROW : HINT_ROW, MUTED,
                      "Any octave works");
    }
    draw_names(&trainer->question, count, trainer->mode == EXPLAINING ? find_mistake(trainer) : NONE, 0);
}

static void draw_dots(const struct Attempt *attempt, int y)
{
    int width = canvas_width(DOT);
    int start = SHORT_COURSE ? centered(QUESTIONS * width) :
                RIGHT_EDGE - HEARTS * CELL_WIDTH - HALF_CELL - QUESTIONS * width;
    for (int i = 0; i < QUESTIONS; i++) {
        int x = start + i * width;
        if (i < attempt->passed) canvas_text(x, y, ACCENT, DOT);
        else if (i == attempt->passed) canvas_text(x, y, SHORT_COURSE ? NUMBER : INK, RING);
        else canvas_text(x, y, QUIET, SMALL_DOT);
    }
}

/* Keep the comparison by SEL unless the example or a task needs that row. */
static int comparison_is_hint(const struct Trainer *trainer)
{
    return !signals.answer && trainer->mode != CONFIRMING && !*choose_hint(&trainer->question);
}

static void draw_comparison(const struct Question *question, int y, enum Color color)
{
    char note[MAX_COLUMNS + 1] = "";
    if (question->hides_home) append_tonic(note, question->key);
    else strcpy(note, home_name(question));
    if (y == STATUS_ROW && question->parts > 1) {
        int end = canvas_text(LEFT_EDGE, y, color, "Compare");
        end = canvas_text(end + HALF_CELL, y, color, "with");
        canvas_text(end + HALF_CELL, y, color, note);
    } else {
        char text[MAX_COLUMNS + 1] = "Compare with ";
        draw_left(y, color, strcat(text, note));
    }
}

/* Keys do not count yet. The reference gets its name as soon as it is due. */
static void draw_lead_in_status(const struct Trainer *trainer)
{
    const struct Question *question = &trainer->question;
    enum LeadIn lead_in = signals.lead_in;
    char text[MAX_COLUMNS + 1] = "";
    if (lead_in == NO_LEAD_IN) return;
    if (signals.lit && !comparison_is_hint(trainer)) {
        draw_comparison(question, STATUS_ROW, INK);
        return;
    }
    /* With no chords before the reference, a second instruction would
     * last only as long as the keyboard takes to settle. */
    if (!signals.lit && (lead_in == FIRST_REFERENCE || lead_in == REFERENCE)) return;
    if (lead_in == KEY_AND_REFERENCE || lead_in == NEW_CHORDS) {
        strcat(text, "New key: ");
        append_key(text, question->key);
    } else {
        strcat(text, "Listen first");
    }
    draw_left(STATUS_ROW, INK, text);
}

/* What a tap on PLAY does now. */
static const char *play_action(const struct Trainer *trainer)
{
    if (!is_question_open(trainer)) return "Skip";
    return hearings_left(&trainer->progress.attempt) == 1 ? "One more time" : "Hear again";
}

/* A miss adds a presentation. The current one keeps its number until the next lead-in. */
static void draw_count(const struct Trainer *trainer)
{
    const struct Attempt *attempt = &trainer->progress.attempt;
    int missed = trainer->mode == EXPLAINING;
    int completed = (trainer->mode == CONFIRMING || trainer->mode == RETURNING) &&
                    !attempt->round && attempt->passed;
    int number = question_number(attempt) + 1 - missed - completed;
    char text[MAX_COLUMNS + 1] = "Q";
    append_number(text, number);
    strcat(text, "/");
    append_number(text, QUESTIONS + attempt->misses - missed);
    draw_left(PROGRESS_ROW, SHORT_COURSE ? MUTED : INK, text);
}

static void draw_question(const struct Trainer *trainer)
{
    if (signals.answer) {
        draw_answer(trainer);
    } else {
        draw_task(trainer);
        draw_blanks(trainer);
        if (signals.lit && comparison_is_hint(trainer))
            draw_comparison(&trainer->question, HINT_ROW, MUTED);
    }
    if (signals.reference) draw_reference(trainer);
    else if (trainer->mode == EXPLAINING && !is_failed(&trainer->progress.attempt))
        draw_left(REFERENCE_ROW, MUTED, "Adds 1 question");
    const struct Attempt *attempt = &trainer->progress.attempt;
    if (trainer->mode == PRESENTING || (trainer->mode == RETURNING && !attempt->passed)) {
        char text[MAX_COLUMNS + 1] = "Get ";
        append_number(text, QUESTIONS);
        draw_left(PROGRESS_ROW, INK, strcat(text, " right"));
    } else {
        draw_count(trainer);
        draw_dots(attempt, PROGRESS_ROW);
    }
    draw_hearts(&trainer->progress.attempt, PROGRESS_ROW);
    if (can_press_play(trainer)) draw_play_action(trainer, play_action(trainer));
    else draw_left(ACTION_ROW, MUTED, "No more hearings");
}

/* The end of a lesson. */

/* After an old lesson was repeated, the way leads back to the bookmark. */
static void draw_way_on(const struct Trainer *trainer)
{
    const struct Progress *progress = &trainer->progress;
    int lesson = progress->bookmark;
    char text[MAX_COLUMNS + 1] = "Go to ";
    append_number(text, lesson);
    int next = position_of(lesson) == position_of(progress->attempt.lesson) + 1;
    draw_play_action(trainer, next ? "Next lesson" : text);
}

static void draw_result(const struct Trainer *trainer)
{
    const struct Progress *progress = &trainer->progress;
    enum { VERDICT_ROW = SHORT_COURSE ? PART_ROW : 85, PERFECT_ROW = SHORT_COURSE ? 7 * CELL_HEIGHT : 110 };
    const struct Attempt *attempt = &progress->attempt;
    if (is_failed(attempt)) {
        int retry = can_retry_section(progress);
        draw_centered(VERDICT_ROW, CAUTION, retry ? "Section failed" : "Lesson failed");
        if (SHORT_COURSE) {
            char progress_text[MAX_COLUMNS + 1] = "";
            append_number(progress_text, attempt->passed);
            draw_centered(PERFECT_ROW, MUTED, strcat(progress_text, " right"));
        } else draw_dots(attempt, PROGRESS_ROW);
        draw_play_action(trainer, retry ? "Retry last 6" : "Try again");
    } else {
        draw_centered(VERDICT_ROW, ACCENT,
                      trainer->completed_course ? "Course complete" : "Lesson complete");
        if (is_spotless(attempt)) {
            if (SHORT_COURSE) draw_focus(PERFECT_ROW, INK, "Perfect");
            else draw_centered(PERFECT_ROW, LOVE, "Perfect");
        }
        if (!SHORT_COURSE) draw_hearts(attempt, PROGRESS_ROW);
        else if (!is_spotless(attempt)) {
            for (int i = 0; i < hearts_left(attempt); i++)
                canvas_text(centered(hearts_left(attempt) * CELL_WIDTH) + i * CELL_WIDTH,
                            PERFECT_ROW, LOVE, HEART);
        }
        draw_way_on(trainer);
    }
}

/* These names describe the lesson. None follows the note that sounds. */
static void draw_choices(const struct Trainer *trainer)
{
    const struct Lesson *lesson = &lessons[trainer->progress.attempt.lesson];
    const char *choices = degree_choices(lesson);
    if (strlen(choices) == STEPS_PER_OCTAVE) {
        draw_right(TITLE_ROW + LINE_HEIGHT, MUTED, "All 7 notes");
        return;
    }
    int minor = trainer->question.key.is_minor;
    int x = RIGHT_EDGE + HALF_CELL;
    for (const char *p = choices; *p; p++)
        x -= canvas_width(syllable(*p - '1', minor)) + HALF_CELL;
    for (const char *p = choices; *p; p++)
        x = canvas_text(x, TITLE_ROW + LINE_HEIGHT, MUTED, syllable(*p - '1', minor)) + HALF_CELL;
}

static void draw_lesson(const struct Trainer *trainer)
{
    draw_title(TITLE_ROW, INK, trainer->progress.attempt.lesson, 0, 0);
    canvas_rule(TITLE_RULE);
    canvas_rule(ACTION_RULE);
    if (trainer->mode == RESULT) draw_result(trainer);
    else {
        draw_choices(trainer);
        draw_question(trainer);
    }
}

/* The dot turns green after the last part of a question. */
static void draw_confirmation(const struct Trainer *trainer)
{
    const struct Attempt *attempt = &trainer->progress.attempt;
    char text[MAX_COLUMNS + 1] = "Correct";
    if (!attempt->round && attempt->passed == CHECKPOINT && has_checkpoint(attempt->lesson))
        strcpy(text, "First 6 complete");
    if (attempt->round) {
        strcpy(text, "Part ");
        append_number(text, attempt->round);
        strcat(text, " of ");
        append_number(text, trainer->question.parts);
        strcat(text, " right");
    }
    draw_left(STATUS_ROW, ACCENT, text);
}

/* The part of the question that is due, if there are several. */
static void draw_part(const struct Trainer *trainer)
{
    int parts = trainer->question.parts;
    char text[MAX_COLUMNS + 1] = "";
    append_number(text, trainer->progress.attempt.round + 1);
    strcat(text, "/");
    append_number(text, parts);
    if (parts > 1) draw_right(STATUS_ROW, MUTED, text);
}

/* One row of every screen tells what goes on. */
static void draw_status(const struct Trainer *trainer)
{
    switch (trainer->mode) {
    case BROWSING: break;
    case PRESENTING:
        if (signals.lead_in) draw_lead_in_status(trainer);
        else draw_left(STATUS_ROW, INK, "Listen first");
        break;
    case LEADING_IN:
    case LISTENING:
    case ANSWERING:
        if (trainer->silent_resume) draw_left(STATUS_ROW, INK, "Your turn");
        else if (is_question_open(trainer)) draw_left(STATUS_ROW, INK, "Answer anytime");
        else draw_lead_in_status(trainer);
        break;
    case RETURNING:
        if (!trainer->progress.attempt.passed) draw_left(STATUS_ROW, INK, "Listen first");
        else draw_confirmation(trainer);
        break;
    case CONFIRMING: draw_confirmation(trainer); break;
    case EXPLAINING: draw_mistake(trainer->verdict, STATUS_ROW); break;
    case RESULT: break;
    }
    /* A change of key on the way to a new question can take the full row.
     * A resumed part has room for its number from the start. */
    int names_key = (signals.lead_in == KEY_AND_REFERENCE || signals.lead_in == NEW_CHORDS) &&
                    !signals.lit;
    if (is_question_open(trainer) || (trainer->mode == LEADING_IN && !names_key)) draw_part(trainer);
}

/* The short course has no examples, automatic comparison or moving
 * prompts. A single caption describes the whole response. */
static void draw_subject(const struct Trainer *trainer)
{
    const struct Question *q = &trainer->question;
    const char *part;
    switch (q->task) {
    case PLAY_CHORDS: part = has_moving_bass(q) ? "Chords & bass" : "Chords"; break;
    case PLAY_MELODY: part = q->has_line_above ? "Inner melody" : "Melody"; break;
    case PLAY_BASS: part = "Bass"; break;
    default: part = q->hides_home ? "Tonic" : "Final tonic"; break;
    }
    const char *choices = degree_choices(&lessons[trainer->progress.attempt.lesson]);
    if (*choices) {
        char names[MAX_NAMES_LENGTH] = "";
        for (const char *p = choices; *p; p++) {
            if (p != choices) strcat(names, " ");
            append_degree(names, q->key, *p - '1');
        }
        draw_focus(SUBJECT_ROW, PITCH, names);
        return;
    }
    if (q->parts > 1) {
        char fraction[MAX_COLUMNS + 1] = "Part ";
        append_number(fraction, q->is_second_part + 1);
        strcat(fraction, "/");
        append_number(fraction, q->parts);
        draw_centered(PART_ROW, MUTED, fraction);
    }
    draw_focus(SUBJECT_ROW, INK, part);
}

static void draw_study(const struct Trainer *trainer)
{
    const struct Attempt *attempt = &trainer->progress.attempt;
    draw_title(TITLE_ROW, FAINT, attempt->lesson, 0, 0);
    if (trainer->mode == RESULT) {
        canvas_rule(TITLE_RULE);
        draw_result(trainer);
        return;
    }
    draw_count(trainer);
    draw_dots(attempt, METER_ROW);
    draw_hearts(attempt, PROGRESS_ROW);
    if (trainer->octave)
        draw_centered(PROGRESS_ROW, MUTED, trainer->octave < 0 ? "OCT-1" : "OCT+1");
    if (trainer->mode == EXPLAINING) {
        draw_mistake(trainer->verdict, ERROR_ROW);
        if (signals.question) {
            draw_centered(ERROR_ROW + CELL_HEIGHT, MUTED, "Answer");
            draw_names(&trainer->question, trainer->question.note_count, find_mistake(trainer),
                       trainer->verdict == NOT_LOWEST);
        }
    } else {
        draw_subject(trainer);
        if (is_question_open(trainer) || trainer->mode == CONFIRMING) draw_blanks(trainer);
    }
    draw_reference(trainer);
    if (!can_press_play(trainer)) {
        canvas_control(LEFT_EDGE, ACTION_ROW, QUIET, KEY_PLAY);
        canvas_text(ACTION_COLUMN, ACTION_ROW, QUIET, "No replays");
    } else if (trainer->mode == EXPLAINING && plays_excerpt(trainer))
        draw_play_action(trainer, "Skip excerpt");
    else if (signals.lead_in || !is_question_open(trainer)) draw_play_action(trainer, "Skip");
    else draw_play_action(trainer, hearings_left(attempt) == 1 ? "Last replay" : "Replay");
}

void view_draw(const struct Trainer *trainer)
{
    struct Signals now = read_signals(trainer);
    if (SHORT_COURSE) {
        /* Show a failure once, when back in the list. Navigation needs
         * the ordinary heading again, even if storage is still busy. */
        if (!now.unsaved) notice_seen = 0;
        else if (complete && signals.unsaved &&
                 (trainer->mode != BROWSING || trainer->cursor != shown.cursor))
            notice_seen = 1;
        now.unsaved = now.unsaved && !notice_seen && trainer->mode == BROWSING;
    }
    if (complete && !memcmp(&signals, &now, sizeof now) &&
        !memcmp(&shown, trainer, sizeof shown)) return;
    signals = now;
    shown = *trainer;
    canvas_clear();
    if (trainer->mode == BROWSING) draw_list(trainer);
    else if (SHORT_COURSE) draw_study(trainer);
    else {
        draw_lesson(trainer);
        draw_status(trainer);
    }
    draw_footer(trainer);
    complete = canvas_show();
}
