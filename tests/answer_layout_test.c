/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Read the correction and then reveal the same music one note at a time.
 */
#include "check.h"
#include "hearkey/composer.h"
#include "hearkey/view.c"

static int lesson;

/* Three figures with matching outer lengths, including 3 + 4 + 3. */
static int spacing(const struct Question *q, const struct Label *labels, int first)
{
    int width[3] = {0}, lengths[3] = {0}, at = 0;
    for (int i = 0; i < q->note_count; i++) {
        if (i && q->notes[i].context != q->notes[i - 1].context) at++;
        if (at >= 3) return 8;
        width[at] += canvas_width(labels[i].text);
        lengths[at]++;
    }
    if (at != 2 || lengths[0] != lengths[2] || lengths[0] < 3 ||
        lengths[1] < lengths[0] || lengths[1] > lengths[0] + 1) return 8;
    int size = lengths[0] + lengths[1];
    for (int gap = 8; gap >= 7; gap--) {
        int room = 216 - 16 - (size - 2) * gap;
        for (int j = 0; j < 2; j++)
            if (width[j] + width[j + 1] <= room) {
                CHECK(first == (j ? lengths[0] : size), "lesson %d: lost group", lesson);
                return gap;
            }
    }
    CHECK(first * 2 == q->note_count, "lesson %d: unbalanced fallback", lesson);
    return 8;
}

/* The heading, cue and octave hint are outside the names of the answer. */
static int read_groups(const struct Trainer *trainer, struct Label groups[MAX_NOTES])
{
    canvas_clear();
    draw_answer(trainer);
    int count = 0;
    for (int i = 0; i < canvas_label_count(); i++) {
        const struct Label *label = &canvas_labels()[i];
        if (label->color != PITCH && label->color != CAUTION) continue;
        CHECK(label->y == 75 || label->y == 94, "lesson %d: a third row", lesson);
        CHECK(label->x >= 12 && label->x + canvas_width(label->text) <= 228,
              "lesson %d: outside the margin", lesson);
        if (count < MAX_NOTES) groups[count++] = *label;
    }
    return count;
}

static void check_answer(struct Trainer *trainer)
{
    struct Question *q = &trainer->question;
    struct Label full[MAX_NOTES], part[MAX_NOTES];
    trainer->mode = EXPLAINING;
    trainer->missed_note = q->note_count - 1;
    signals.question = 1;
    int groups = read_groups(trainer, full);
    if (!groups) {
        CHECK(0, "lesson %d: no answer", lesson);
        return;
    }
    int first = 0;
    while (first < groups && full[first].y == full[0].y) first++;
    if (first < groups) {
        if (groups >= 4)
            CHECK(first >= 2 && groups - first >= 2, "lesson %d: groups %d + %d",
                  lesson, first, groups - first);
        if (groups == 8)
            CHECK(first == 4, "lesson %d: eight notes split after %d", lesson, first);
        if (q->task == PLAY_CHORDS && groups == 6)
            CHECK(first == 2 || first == 4, "lesson %d: bass separated from chord", lesson);
        if (q->task == PLAY_MELODY || q->task == PLAY_BASS) {
            CHECK(groups == q->note_count, "lesson %d: missing pitch", lesson);
            int space = groups == q->note_count ? spacing(q, full, first) : 8;
            for (int i = 1; i < groups; i++) {
                if (i == first) continue;
                int gap = full[i].x - full[i - 1].x - canvas_width(full[i - 1].text);
                int same = q->notes[i - 1].context == q->notes[i].context;
                int row = i < first ? first : groups - first;
                int expected = row <= (groups + 1) / 2 ? 12 : same ? space : 16;
                CHECK(gap == expected, "lesson %d: gap %d before %d", lesson, gap, i);
            }
        }
    }
    trainer->mode = PRESENTING;
    for (int heard = 0; heard <= q->note_count; heard++) {
        signals.begun = heard;
        int visible = read_groups(trainer, part);
        char text[MAX_NAMES_LENGTH] = "", expected[MAX_NAMES_LENGTH];
        write_names(expected, q, heard);
        for (int i = 0; i < visible; i++) {
            CHECK(i < groups && part[i].x == full[i].x && part[i].y == full[i].y,
                  "lesson %d: name %d moves after note %d", lesson, i, heard);
            CHECK(part[i].color == PITCH && full[i].color == (i == groups - 1 ? CAUTION : PITCH),
                  "lesson %d: wrong color", lesson);
            if (i) strcat(text, " ");
            strcat(text, part[i].text);
        }
        CHECK(!strcmp(text, expected), "lesson %d: saw %s instead of %s", lesson, text, expected);
    }
}

int main(void)
{
    static struct Trainer trainer;
    struct Attempt *attempt = &trainer.progress.attempt;
    for (lesson = 1; lesson <= LESSONS; lesson++) {
        *attempt = attempt_start(lesson, 30);
        while (!is_finished(attempt)) {
            compose(&trainer.question, attempt);
            check_answer(&trainer);
            attempt_hear(attempt, trainer.question.key);
            attempt_pass(attempt, trainer.question.last_key);
        }
    }
    return report("answer layout");
}
