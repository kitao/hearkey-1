/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "phrase.h"

struct Format read_format(const char *text)
{
    struct Format format = {0};
    while (*text) {
        char part = *text++;
        int count = read_number(&text);
        if (part == 'M') format.melody = count;
        if (part == 'B') format.bass = count;
        if (part == 'K') format.asks_home = 1;
        if (part == 'H' || part == 'W') {
            format.chords = count;
            format.has_links = part == 'W';
            text++;
            format.width = read_number(&text);
        }
        if (*text == '+') text++;
    }
    return format;
}

int has_two_parts(const struct Format *format)
{
    return format->melody && (format->bass || format->chords);
}

int harmony_ways(const struct Subject *subject, int is_minor)
{
    return count_parts(text_in_mode(subject->harmony, is_minor), ';');
}

int line_ways(const struct Subject *subject)
{
    return subject->line ? count_parts(whole_text(subject->line), ';') : 1;
}

/* A progression that leaves no room for a line is soon given up. */
static int draw_over(struct Line *line, const char *text, int way, const struct Harmony *harmony,
                     const struct Outline *outline, int first_note)
{
    enum { TRIES = 200 };
    if (!text) return 1;
    struct Text words = part_of(whole_text(text), ';', way);
    for (int i = 0; i < TRIES; i++) {
        if (draw_line(line, words, harmony, outline, first_note)) return 1;
        /* A fixed start with no legal next step has made no random draw.
         * Only a new harmony or a different starting note can help. */
        if (first_note && line->count <= 1) break;
    }
    return 0;
}

/* The key might have changed and did not. */
static int hides_change(const struct Harmony *harmony)
{
    return harmony->last_change && stays_in_key(harmony);
}

int draw_phrase(struct Phrase *phrase, const struct Subject *subject, const struct Plan *plan)
{
    enum { TRIES = 400, TRIES_WITH_PLAN = 10 };
    static const struct Outline open = {0};
    struct Harmony *harmony = &phrase->harmony;
    struct Text chords = part_of(text_in_mode(subject->harmony, plan->start.is_minor), ';',
                                 plan->harmony_way);
    *phrase = (struct Phrase){.format = read_format(subject->format)};
    for (int i = 0; i < TRIES; i++) {
        /* An outline or a first note may not fit into the chords. Then the phrase is free. */
        int keeps_plan = i < TRIES_WITH_PLAN;
        const struct Outline *line = keeps_plan ? &plan->line : &open;
        const struct Outline *lead = keeps_plan ? &plan->lead : &open;
        int first_note = keeps_plan ? plan->first_note : 0;
        int first_chord = subject->line ? 0 : first_note;
        if (draw_harmony(harmony, chords, plan->start, plan->home, phrase->format.width,
                         first_chord) &&
            !(plan->is_example && hides_change(harmony)) &&
            draw_over(&phrase->line, subject->line, plan->line_way, harmony, line, first_note) &&
            draw_over(&phrase->lead, subject->lead, 0, harmony, lead, 0)) return 1;
    }
    return 0;
}
