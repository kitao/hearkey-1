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
static int complete;

void view_init(void)
{
    canvas_init();
    complete = 0;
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
    for (int i = 0; i < trainer->question.note_count; i++) now.notes[i] = note_sounds(i);
    for (int i = 0; i < trainer->question.rest_count; i++) now.rests[i] = rest_sounds(i);
    return now;
}

/* The rows of the screen. */
enum {
    TITLE_ROW = 12,
    TITLE_RULE = 50,
    TASK_ROW = 56,
    ANSWER_ROW = 75,
    HINT_ROW = 94,
    REFERENCE_ROW = 113,
    PROGRESS_ROW = 132,
    STATUS_ROW = 151,
    ACTION_RULE = 170,
    ACTION_ROW = 176,
    SELECT_ROW = 195,
    FOOTER_ROW = 213
};

enum { LEFT_EDGE = 12, RIGHT_EDGE = 228, CENTER = 120, HALF_CELL = CELL_WIDTH / 2 };
enum { LINE_HEIGHT = 19 };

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
    canvas_text(CENTER - CELL_WIDTH * (int)strlen(text) / 2, y, color, text);
}

static void draw_numbered(int x, int y, enum Color color, const char *label, int number)
{
    char text[MAX_COLUMNS + 1] = "";
    strcat(text, label);
    append_number(text, number);
    canvas_text(x, y, color, text);
}

/* Leave a cell on either side of the title. The cursor fits on the left. */
static void draw_title(int y, enum Color color, int lesson)
{
    enum { START = LEFT_EDGE + CELL_WIDTH, FIRST_END = RIGHT_EDGE - CELL_WIDTH };
    char number[MAX_COLUMNS + 1] = "", first[MAX_COLUMNS + 1] = "";
    append_number(number, lesson);
    int x = canvas_text(START, y, NUMBER, number) + CELL_WIDTH;
    const char *title = lessons[lesson].title;
    int length = strlen(title), room = (FIRST_END - x) / CELL_WIDTH;
    if (length > room) {
        length = room;
        while (length && title[length] != ' ') length--;
    }
    strncat(first, title, length);
    canvas_text(x, y, color, first);
    if (title[length]) canvas_text(START, y + LINE_HEIGHT, color, title + length + 1);
}

/* A control and what it does. Returns where the text ends. */
static int draw_action(int x, int y, const char *control, int gap, const char *action)
{
    int end = canvas_text(x, y, CONTROL, control);
    return canvas_text(end + gap, y, INK, action);
}

static void draw_play_action(const struct Trainer *trainer, const char *action)
{
    enum Color color = trainer->mode != BROWSING && trainer->play_locked ? QUIET : CONTROL;
    int end = canvas_text(LEFT_EDGE, ACTION_ROW, color, "PLAY");
    canvas_text(end + CELL_WIDTH, ACTION_ROW, INK, action);
}

static void draw_footer(const struct Trainer *trainer)
{
    if (trainer->mode != BROWSING) {
        draw_action(LEFT_EDGE, SELECT_ROW, "SELECT", CELL_WIDTH, "Lesson");
        draw_action(LEFT_EDGE, FOOTER_ROW, "HOME", CELL_WIDTH, "Menu");
        if (signals.unsaved) draw_right(FOOTER_ROW, CAUTION, "Unsaved");
        return;
    }
    int two_dials = COURSE_SIZE > 10;
    int end = draw_action(LEFT_EDGE, SELECT_ROW, "SELECT", HALF_CELL,
                          two_dials ? PLUS_MINUS "1" : PLUS_MINUS "1 lesson");
    if (trainer->cursor != next_lesson(trainer))
        draw_action(two_dials ? end + CELL_WIDTH : LEFT_EDGE, two_dials ? SELECT_ROW : FOOTER_ROW,
                    "HOME", HALF_CELL, "Back");
    if (two_dials)
        draw_action(LEFT_EDGE, FOOTER_ROW, "KNOB 1", HALF_CELL, PLUS_MINUS "10 lessons");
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
        [NOT_LOWEST] = "Not the lowest",
    };
    draw_left(y, CAUTION, names[verdict]);
}

/* The list of lessons. */

static void draw_lesson_entry(const struct Trainer *trainer, int lesson, int y)
{
    int is_chosen = lesson == trainer->cursor;
    if (is_chosen) canvas_text(LEFT_EDGE, y, CONTROL, CURSOR);
    draw_title(y, is_chosen ? INK : FAINT, lesson);
}

/* What a tap on PLAY would leave out, or what it would cost. */
static void draw_list_hint(const struct Trainer *trainer)
{
    const struct Attempt *attempt = &trainer->progress.attempt;
    if (can_resume(trainer)) {
        int end = canvas_text(LEFT_EDGE, STATUS_ROW, MUTED, "Hold");
        end = canvas_text(end + CELL_WIDTH, STATUS_ROW, CONTROL, "PLAY");
        canvas_text(end + 2 * CELL_WIDTH, STATUS_ROW, MUTED, "Restart");
    } else if (is_under_way(attempt) ||
               (can_retry_section(&trainer->progress) && trainer->cursor != attempt->lesson)) {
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
        int end = canvas_text(LEFT_EDGE, STATUS_ROW, MUTED, strcat(text, " right,"));
        int space = halves ? HALF_CELL : CELL_WIDTH;
        text[0] = '\0';
        append_number(text, HEARTS);
        end = canvas_text(end + space, STATUS_ROW, MUTED, text);
        canvas_text(end + space, STATUS_ROW, MUTED, "hearts");
#endif
    }
}

static void draw_list(const struct Trainer *trainer)
{
    enum { HEADING_RULE = 31, FIRST_ENTRY = 37, ENTRY_HEIGHT = 37 };
    int unsaved = signals.unsaved;
    /* After the buzzer, the cost belongs only beside the lesson we can resume. */
    int show_miss = trainer->paused_miss && (trainer->play_locked || can_resume(trainer));
    int entries = unsaved || show_miss ? 2 : 3;
    int first = clamp(position_of(trainer->cursor) - (entries - 1) / 2, 0, COURSE_SIZE - entries);
    if (unsaved) draw_left(TITLE_ROW, CAUTION, "Unsaved");
    else draw_left(TITLE_ROW, INK, is_paused(trainer) ? "Paused" : "HEARKEY-1");
    const struct Attempt *last = &trainer->progress.attempt;
    if (trainer->has_lesson) {
        char label[MAX_COLUMNS + 1] = "Last ";
        append_number(label, last->lesson);
        draw_right(TITLE_ROW, MUTED, label);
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
    for (int i = 0; i < entries; i++)
        draw_lesson_entry(trainer, lesson_at(first + i), FIRST_ENTRY + extra + i * ENTRY_HEIGHT);
    canvas_rule(ACTION_RULE);
    int retry = can_retry_section(&trainer->progress) && trainer->cursor == last->lesson;
    draw_play_action(trainer, retry ? "Retry last 6" : can_resume(trainer) ? "Resume" : "Start");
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
    case PLAY_MELODY: return is_single ? "Play the note" : "Play the melody";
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

/* A note for every key that was right and a blank for every one to come. A blank turns into a
 * note while the example plays what belongs there. */
static int draw_blank(const struct Trainer *trainer, int x, int i)
{
    int is_over = trainer->mode == CONFIRMING;
    int found = notes_found(&trainer->progress.attempt.answer);
    if (is_over || i < found) return canvas_text(x, ANSWER_ROW, ACCENT, NOTE);
    if (signals.notes[i]) return canvas_text(x, ANSWER_ROW, PITCH, NOTE);
    return canvas_text(x, ANSWER_ROW, i == found ? INK : QUIET, BLANK);
}

/* The chords that are only heard from one note to play to the next. */
static int draw_rests(const struct Question *question, int x, int *rest, int end)
{
    for (; *rest < question->rest_count && question->rests[*rest].at < end; ++*rest)
        x = canvas_text(x, ANSWER_ROW, signals.rests[*rest] ? PITCH : QUIET, REST);
    return x;
}

/* The row follows the music. Chords stand apart from each other, and one that is only heard has a
 * dash. */
static void draw_blanks(const struct Trainer *trainer)
{
    const struct Question *question = &trainer->question;
    int has_chords = chord_count(question), x = LEFT_EDGE, rest = 0;
    if (trainer->mode != CONFIRMING && !trainer->silent_resume && is_single_note(question))
        draw_right(ANSWER_ROW, MUTED, "Same instrument");
    for (int i = 0; i < question->note_count; i++) {
        const struct Note *note = &question->notes[i];
        int end = draw_rests(question, x, &rest, note->at);
        int is_apart = end > x || (i && has_chords && note->match != TOGETHER);
        x = draw_blank(trainer, end + (is_apart ? HALF_CELL : 0), i);
    }
    draw_rests(question, x, &rest, UINT8_MAX);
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
    if (rows.split == NONE || q->task == PLAY_CHORDS) return CELL_WIDTH;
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
            if (!passage) continue;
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
static void draw_names(const struct Question *question, int count, int mistake)
{
    if (!count) return;
    char text[MAX_NAMES_LENGTH];
    write_names(text, question, question->note_count);
    struct NameRows rows = second_row(question, text);
    if (count < question->note_count) write_names(text, question, count);
    const char *names = text;
    int x = LEFT_EDGE, y = ANSWER_ROW;
    for (int place = 0; *names; place++) {
        char name[MAX_COLUMNS + 1] = "";
        strncat(name, names, strcspn(names, " "));
        int width = CELL_WIDTH * (int)strlen(name);
        if (place == rows.split) {
            x = LEFT_EDGE;
            y += LINE_HEIGHT;
        } else if (place) x += name_gap(question, rows, place);
        canvas_text(x, y, place == mistake ? CAUTION : PITCH, name);
        x += width;
        names += strlen(name);
        names += *names == ' ';
    }
}

/* Name every note, but say when only the passage around the mistake sounds. */
static const char *answer_heading(const struct Trainer *trainer)
{
    if (trainer->mode == RETURNING) return "Hear the way home";
    const struct Question *question = &trainer->question;
    if (question->note_count > 1) {
        const struct Note *missed = &question->notes[trainer->missed_note];
        if (question->notes[0].at < missed->context ||
            question->notes[question->note_count - 1].at >= missed->until)
            return "Hear an excerpt";
    }
    return "Hear the answer";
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
        draw_left(TASK_ROW, INK, answer_heading(trainer));
        if (trainer->mode == RETURNING || is_single_note(&trainer->question))
            draw_left(trainer->mode == RETURNING ? REFERENCE_ROW : HINT_ROW, MUTED,
                      "Any octave works");
    }
    draw_names(&trainer->question, count, trainer->mode == EXPLAINING ? find_mistake(trainer) : NONE);
}

static void draw_dots(const struct Attempt *attempt)
{
    int width = canvas_width(DOT);
    int start = RIGHT_EDGE - HEARTS * CELL_WIDTH - HALF_CELL - QUESTIONS * width;
    for (int i = 0; i < QUESTIONS; i++) {
        int x = start + i * width;
        if (i < attempt->passed) canvas_text(x, PROGRESS_ROW, ACCENT, DOT);
        else if (i == attempt->passed) canvas_text(x, PROGRESS_ROW, INK, RING);
        else canvas_text(x, PROGRESS_ROW, QUIET, SMALL_DOT);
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
    if (lead_in == KEY_AND_REFERENCE) {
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
    draw_left(PROGRESS_ROW, INK, text);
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
        draw_dots(attempt);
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
    enum { VERDICT_ROW = 85, PERFECT_ROW = 110 };
    const struct Attempt *attempt = &progress->attempt;
    if (is_failed(attempt)) {
        int retry = can_retry_section(progress);
        draw_centered(VERDICT_ROW, CAUTION, retry ? "Section failed" : "Lesson failed");
        draw_dots(attempt);
        draw_play_action(trainer, retry ? "Retry last 6" : "Try again");
    } else {
        draw_centered(VERDICT_ROW, ACCENT,
                      trainer->completed_course ? "Course complete" : "Lesson complete");
        if (is_spotless(attempt))
            draw_centered(PERFECT_ROW, LOVE, "Perfect");
        draw_hearts(attempt, PROGRESS_ROW);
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
    draw_title(TITLE_ROW, INK, trainer->progress.attempt.lesson);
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
    case BROWSING: draw_list_hint(trainer); break;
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
    int names_key = signals.lead_in == KEY_AND_REFERENCE && !signals.lit;
    if (is_question_open(trainer) || (trainer->mode == LEADING_IN && !names_key)) draw_part(trainer);
}

void view_draw(const struct Trainer *trainer)
{
    struct Signals now = read_signals(trainer);
    if (complete && !memcmp(&signals, &now, sizeof now) &&
        !memcmp(&shown, trainer, sizeof shown)) return;
    signals = now;
    shown = *trainer;
    canvas_clear();
    if (trainer->mode == BROWSING) draw_list(trainer);
    else draw_lesson(trainer);
    draw_status(trainer);
    draw_footer(trainer);
    complete = canvas_show();
}
