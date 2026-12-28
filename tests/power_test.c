/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Cut the power before every stroke. Play the keys of the correction lamps in
 * three OCT settings, with one deliberate mistake in each lesson. Keep the
 * initial and final sectors of each part for the Workbench in power_page.py.
 */
#include <stdio.h>
#include <string.h>
#include "groups.h"
#include "learner.h"
#include "rules.h"

enum { GROUPS = 4 };
static FILE *pieces[GROUPS], *records;

static int wrong_key(const struct Question *q, int octave)
{
    struct Answer prefix = remembered().attempt.answer;
    for (int key = 0; key < KEYS; key++) {
        struct Answer copy = prefix;
        if (judge(&copy, q, LOWEST_KEY + key + OCTAVE * octave, octave) == WRONG_NOTE)
            return key;
    }
    CHECK(0, "no wrong key");
    return 0;
}

static int answer_part(int lesson, int number, int round, int miss)
{
    struct Question q = await_turn();
    /* In a review the second round can be a different phrase entirely. */
    int first = round + 1 < q.parts;
    int wrong = miss && !first;
    int passed = dots(), lives = hearts();
    int octave = (lesson + number + round) % 3 - 1;
    uint8_t before[8192];
    CHECK(sizeof before == (size_t)(flash_sector(15) - flash_sector(13)), "wrong sector size");
    memcpy(before, flash_sector(13), sizeof before);
    int keys[MAX_NOTES];
    for (int i = 0; i < q.note_count; i++) {
        board_start(0);
        CHECK(chosen_lesson() == lesson && find_label("Resume"), "lost position %d/%d", lesson, number);
        press_button(PLAY);
        if (!i && octave) press_button(octave > 0 ? OCTAVE_UP : OCTAVE_DOWN);
        CHECK(!!find_label("OCT+1") == (octave == 1) && !!find_label("OCT-1") == (octave == -1),
              "octave changed in %d/%d at %d", lesson, number, i);
        CHECK(dots() == passed && hearts() == lives, "lost score in %d/%d", lesson, number);
        struct Attempt saved = remembered().attempt;
        CHECK(notes_found(&saved.answer) == i && saved.hearings == 1 && saved.round == round,
              "lost answer or hearing in %d/%d at %d", lesson, number, i);
        CHECK(find_label(hearings_left(&saved) ? "Answer anytime" : "Your turn"),
              "wrong hearing offer in %d/%d", lesson, number);
        int low = LOWEST_KEY + OCTAVE * octave;
        keys[i] = wrong && i + 1 == q.note_count ? wrong_key(&q, octave) : key_to_show(&q, i, octave) - low;
        CHECK(keys[i] >= 0 && keys[i] < KEYS, "unplayable lamp in %d/%d", lesson, number);
        play_key(low + keys[i]);
        check_screen();
    }
    CHECK(hearts() == lives - wrong && dots() == passed + (!first && !wrong),
          "wrong result in %d/%d", lesson, number);
    CHECK(find_label(wrong ? "Wrong note" : first ? "Part 1 of 2 right" : "Your answer"),
          "missing verdict in %d/%d", lesson, number);
    fprintf(records, "[%d,%d,%d,%d,%d,%d,[", lesson, number, q.parts, round,
            octave, lessons[lesson].hearings);
    for (int i = 0; i < q.note_count; i++) fprintf(records, "%s%d", i ? "," : "", keys[i]);
    fputs("]]\n", records);
    fwrite(before, 1, sizeof before, records);
    fwrite(flash_sector(13), 1, sizeof before, records);
    return q.parts;
}

static void switch_off(int group, int groups)
{
    records = pieces[group];
    int first = LESSONS * group / groups + 1, last = LESSONS * (group + 1) / groups;
    for (int lesson = first; lesson <= last; lesson++) {
        board.now = 0;
        begin_lesson(lesson);
        for (int n = 1; n <= ALL_DOTS + 1; n++) {
            int miss = n == 1 + lesson % ALL_DOTS;
            int parts = answer_part(lesson, n, 0, miss);
            for (int r = 1; r < parts; r++) answer_part(lesson, n, r, miss);
        }
        board_start(0);
        struct Progress result = remembered();
        CHECK(is_finished_lesson(&result, lesson) && !is_perfect_lesson(&result, lesson) &&
              chosen_lesson() == lesson % LESSONS + 1, "lost completion of %d", lesson);
    }
    CHECK(!fflush(records) && !ferror(records), "cannot write group %d", group);
}

/* Publish one file in lesson order only if every group finished. */
int main(void)
{
    for (int i = 0; i < GROUPS; i++) {
        pieces[i] = tmpfile();
        if (!pieces[i]) return 1;
    }
    if (run_groups("power", GROUPS, switch_off)) return 1;
    records = fopen(RECORDS "/power.tmp", "wb");
    if (!records) return 1;
    for (int i = 0; i < GROUPS; i++) {
        unsigned char buffer[65536];
        if (fseek(pieces[i], 0, SEEK_SET)) return 1;
        size_t n;
        while ((n = fread(buffer, 1, sizeof buffer, pieces[i])))
            if (fwrite(buffer, 1, n, records) != n) return 1;
        if (ferror(pieces[i]) || fclose(pieces[i])) return 1;
    }
    if (fclose(records)) return 1;
    return rename(RECORDS "/power.tmp", RECORDS "/power.bin") != 0;
}
