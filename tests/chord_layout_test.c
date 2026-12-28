/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Compare answers behind the same visible chord groups and listening dashes.
 * Transposing a fixed bass with the named tonic does not make it a new choice.
 */
#include <stdio.h>
#include "check.h"
#include "hearkey/composer.h"

/* Bass and passing notes are single choices. For upper notes, a learner
 * may enter any of them first. Keep the intersection, including voices
 * that move between the bass and an upper part. */
struct Choices {
    uint16_t bass, link, upper, whole, shape;
};

struct Layout {
    uint64_t pattern;
    int occurrences, subject, minor, question;
    int chords;
    struct Choices choices[MAX_NOTES / 2];
    uint16_t last;
};

/* 1 for a bass or link, 2 for an upper note, 3 for a dash. */
static uint64_t pattern_of(const struct Question *q)
{
    uint64_t pattern = 2 + q->key.is_minor;
    int rest = 0;
    for (int i = 0; i < q->note_count; i++) {
        while (rest < q->rest_count && q->rests[rest].at < q->notes[i].at) {
            pattern = 4 * pattern + 3;
            rest++;
        }
        pattern = 4 * pattern + 1 + (q->notes[i].match == TOGETHER);
    }
    for (; rest < q->rest_count; rest++) pattern = 4 * pattern + 3;
    return pattern;
}

static void combine(struct Choices *all, struct Choices next)
{
    all->bass |= next.bass;
    all->link |= next.link;
    all->upper &= next.upper;
    all->whole &= next.whole;
    all->shape &= next.shape;
}

static void record(struct Layout *layout, const struct Question *q)
{
    int chord = 0;
    for (int i = 0; i < q->note_count;) {
        int bass = q->notes[i++].pitch;
        struct Choices notes = {.bass = one_tone(bass - q->key.tonic)};
        while (i < q->note_count && q->notes[i].match == TOGETHER) {
            int pitch = q->notes[i++].pitch;
            notes.upper |= one_tone(pitch - q->key.tonic);
            notes.shape |= one_tone(pitch - bass);
        }
        if (!notes.upper) {
            CHECK(chord, "passing note before the first bass");
            if (chord) layout->choices[chord - 1].link |= notes.bass;
            continue;
        }
        notes.whole = notes.bass | notes.upper;
        if (!layout->occurrences) layout->choices[chord] = notes;
        else combine(&layout->choices[chord], notes);
        chord++;
    }
    CHECK(!layout->occurrences || layout->chords == chord, "chord grouping changed");
    layout->chords = chord;
    layout->occurrences++;
    if (layout->subject == MODULATING_CHORDS)
        layout->last |= one_tone(q->notes[9].pitch - q->last_key.tonic);
}

static int fixed(uint16_t choices, uint16_t possible)
{
    return choices != possible && __builtin_popcount(choices) == 1;
}

static void check_choices(const struct Layout *layouts, int used, int number)
{
    for (int i = 0; i < used; i++) {
        const struct Layout *layout = &layouts[i];
        for (int k = 0; k < layout->chords; k++) {
            struct Choices choice = layout->choices[k], possible = choice;
            for (int j = 0; j < used; j++)
                if (layout->subject == layouts[j].subject && layout->minor == layouts[j].minor &&
                    k < layouts[j].chords)
                    combine(&possible, layouts[j].choices[k]);
            /* A named exercise can itself require a particular interval.
             * Compare what a layout and a visible song position add to
             * the same task and mode. Comparing only within a role would
             * miss roles with just one possible layout. */
            CHECK(!fixed(choice.bass, possible.bass) && !fixed(choice.link, possible.link) &&
                  choice.upper == possible.upper && choice.whole == possible.whole &&
                  choice.shape == possible.shape,
                  "lesson %d song position %d layout %llx chord %d reveals bass %x link %x upper %x whole %x shape %x",
                  number, layout->question, (unsigned long long)layout->pattern, k + 1, choice.bass, choice.link,
                  choice.upper ^ possible.upper, choice.whole ^ possible.whole,
                  choice.shape ^ possible.shape);
        }
        if (layout->subject == MODULATING_CHORDS) {
            CHECK(__builtin_popcount(layout->choices[1].bass) > 1, "%d: second bass fixed", number);
            CHECK((layout->last & (one_tone(7) | one_tone(1))) == (one_tone(7) | one_tone(1)),
                  "%d: the screen gives away the final dominant", number);
        }
    }
}

static int compare(int number)
{
    const struct Lesson *lesson = &lessons[number];
    struct Layout layouts[128] = {0};
    int used = 0;
    int starts = lesson->form ? 512 : 128;
    for (int seed = 1; seed <= starts; seed++) {
        struct Attempt a = attempt_start(number, seed);
        while (!is_finished(&a)) {
            struct Question q;
            compose(&q, &a);
            if (q.task == PLAY_CHORDS) {
                uint64_t pattern = pattern_of(&q);
                int question = lesson->form ? 1 + question_number(&a) : 0;
                int subject = lesson->form ? NO_SUBJECT : subject_in(lesson, slot_due(&a)) - subjects;
                int i = 0;
                while (i < used && (layouts[i].pattern != pattern ||
                       layouts[i].subject != subject || layouts[i].question != question)) i++;
                if (i == used) {
                    CHECK(used < 128, "too many layouts in %d", number);
                    if (used == 128) return used;
                    layouts[used++] = (struct Layout){
                        .pattern = pattern, .subject = subject, .minor = q.key.is_minor,
                        .question = question};
                }
                record(&layouts[i], &q);
            }
            attempt_hear(&a, q.key);
            attempt_pass(&a, q.last_key);
        }
    }
    check_choices(layouts, used, number);
    return used;
}

int main(void)
{
    int total = 0;
    for (int number = 1; number <= LESSONS; number++) {
        const struct Lesson *lesson = &lessons[number];
        for (int slot = 0; slot < QUESTIONS; slot++) {
            if (!format_in(lesson, slot).chords) continue;
            total += compare(number);
            break;
        }
    }
    printf("%d chord layouts including song positions across the course\n", total);
    return report("chord layout");
}
