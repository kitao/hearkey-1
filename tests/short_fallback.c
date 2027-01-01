/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Exhaust the finite inputs of the checked part of the redraw sequence. */
#include <stdio.h>
#include "check.h"
#include "hearkey/composer.c"

int main(void)
{
    int cases = 0, longest = 0;
    for (int n = 1; n <= LESSONS; n++) {
        const struct Lesson *lesson = &lessons[n];
        if (lesson->kind != STUDY && lesson->kind != SOLO) continue;
        for (int s = 0; s < QUESTIONS; s++) {
            const struct Subject *subject = subject_in(lesson, s);
            struct Place place = {.lesson = lesson, .example = NONE, .turn.slot = s,
                                  .note_plan = subject->note_plan};
            int required = practice(&place);
            if (!required) continue;
            int pair = required == UNISON || required == -UNISON;
            int count = pair ? strlen(degree_choices(lesson)) : 1;
            for (int minor = 0; minor <= 1; minor++) {
                if (!(subject->modes & (minor ? MINOR_KEYS : MAJOR_KEYS))) continue;
                for (int first = 1; first <= count; first++) {
                    struct Phrase phrase;
                    int draws = redraw_contrast(&phrase, &place, key_on(0, minor),
                                                pair ? first : 0, required, VARIED_DRAWS);
                    CHECK(draws > VARIED_DRAWS, "L%d slot %d minor %d start %d", n, s, minor, first);
                    if (draws > longest) longest = draws;
                    cases++;
                }
            }
        }
    }
    printf("%d checked inputs, at most %d of %d fallback draws\n", cases, longest - VARIED_DRAWS,
           CHECKED_DRAWS);
    CHECK(cases > 0, "no protected contrasts");
    return report("checked contrast draws");
}
