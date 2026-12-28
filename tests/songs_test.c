/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Hear the intended changes in the last songs, including how a minor key ends.
 */
#include <string.h>
#include "check.h"
#include "hearkey/lesson.h"
#include "hearkey/composer.h"

static int outside(const struct Phrase *phrase)
{
    const struct Line *line = &phrase->line;
    for (int i = 0; i < line->count; i++) {
        struct Key key = phrase->harmony.cells[line->cells[i]].key;
        if (!has_tone(scale_of(key), line->pitches[i])) return 1;
    }
    return 0;
}

static void check_minor(int number, const struct Form *form, int changing)
{
    const struct Lesson *lesson = &lessons[number];
    CHECK(lesson->form == form && form->mode == MINOR_KEYS, "wrong form in %d", number);
    for (int seed = 0; seed < 48; seed++) {
        struct Key home = key_on(0, 1), key = home;
        int leading = 0;
        for (int i = 0; i < PHRASES; i++) {
            struct Phrase p;
            struct Plan plan = {.start = key, .home = home};
            int drawn = draw_song_phrase(&p, form, lesson->format, i, seed, 256 + i, &plan);
            CHECK(drawn, "%d seed %d phrase %d cannot be drawn", number, seed, i + 1);
            if (!drawn) return;
            const struct Harmony *h = &p.harmony;
            CHECK(is_same_key(h->cells[0].key, key), "lost the key in %d", number);
            CHECK(!changing || (!is_same_key(key, h->last_key) && outside(&p)),
                  "%d seed %d phrase %d lacks a change or outside note", number, seed, i + 1);
            for (int j = 0; j < h->count; j++) {
                const struct Cell *c = &h->cells[j];
                CHECK(c->key.is_minor, "lost the minor mode in %d", number);
                int root = pitch_class(c->chord.root - c->key.tonic);
                int third = pitch_class(c->chord.third - c->key.tonic);
                if (root == PERFECT_FIFTH && third == MAJOR_SEVENTH) leading++;
            }
            key = h->last_key;
            if (i == PHRASES - 1) {
                const struct Chord *end = &h->cells[h->count - 1].chord;
                CHECK(end->root == pitch_class(key.tonic) &&
                      pitch_class(end->third - key.tonic) == MINOR_THIRD,
                      "no minor tonic at the end of %d", number);
            }
        }
        CHECK(leading, "no leading tone in %d", number);
        if (form == &pop_minor) {
            int lift = pitch_class(key.tonic - home.tonic);
            CHECK(lift >= 1 && lift <= 3, "no chorus lift in %d", number);
        } else CHECK(is_same_key(key, home), "no return home in %d", number);
    }
}

/* A three-note answer cannot establish that the listener heard the lowered fifth.
 * Check both parts after orchestration, in the key actually played. */
static void check_jazz_sound(void)
{
    for (int seed = 1; seed <= 48; seed++) {
        struct Attempt a = attempt_start(460, seed);
        for (int i = 0; i < PHRASES * 2; i++) {
            struct Question q;
            compose(&q, &a);
            CHECK(q.note_count == (i % 2 ? 9 : 6), "answer length in part %d", i);
            int heard = 0;
            for (int j = 0; j < q.sound_count; j++) {
                const struct Sound *bass = &q.sounds[j];
                if (bass->voice != CHORDS) continue;
                uint16_t tones = one_tone(0);
                for (int k = 0; k < q.sound_count; k++) {
                    const struct Sound *s = &q.sounds[k];
                    if (s->voice != CHORDS || s->at != bass->at) continue;
                    if (s->pitch < bass->pitch) {
                        tones = 0;
                        break;
                    }
                    tones |= one_tone(s->pitch - bass->pitch);
                }
                if (tones == (one_tone(0) | one_tone(3) | one_tone(6) | one_tone(10))) heard++;
            }
            CHECK(heard, "seed %d phrase %d part %d lacks a sounding half-diminished chord",
                  seed, i / 2 + 1, i % 2 + 1);
            attempt_hear(&a, q.key);
            attempt_pass(&a, q.last_key);
        }
    }
}

static void check_three_keys(int number)
{
    const struct Lesson *lesson = &lessons[number];
    int major_iv = 0, minor_iv = 0;
    uint16_t roots[1 << (MAX_CELLS + 1)][3] = {0};
    for (int seed = 0; seed < 48; seed++) {
        struct Key home = key_on(0, 0), key = home;
        for (int i = 0; i < PHRASES; i++) {
            struct Phrase p;
            struct Plan plan = {.start = key, .home = home};
            int ok = draw_song_phrase(&p, lesson->form, lesson->format, i, seed, 256 + i, &plan);
            CHECK(ok, "%d seed %d phrase %d cannot be drawn", number, seed, i + 1);
            if (!ok) return;
            int keys = 0, half = 0, substitute = 0;
            int pattern = 1, asked = 0;
            for (int j = 0; j < p.harmony.count; j++)
                pattern = 2 * pattern + !!p.harmony.cells[j].is_asked;
            for (int j = 0; j < p.harmony.count; j++) {
                const struct Cell *c = &p.harmony.cells[j];
                int tonic = c->key.tonic, degree = pitch_class(c->chord.root - tonic);
                if (c->is_asked) {
                    if (asked < 3) roots[pattern][asked] |= one_tone(degree);
                    asked++;
                    keys |= one_tone(tonic);
                    /* Count only chords to play, relative to the current tonic. */
                    if (!c->key.is_minor && degree == PERFECT_FOURTH) {
                        int third = pitch_class(c->chord.third - c->chord.root);
                        major_iv += third == MAJOR_THIRD;
                        minor_iv += third == MINOR_THIRD;
                    }
                    continue;
                }
                if (number != 460) continue;
                uint16_t tones = tones_of(&c->chord);
                if (degree == 1 && tones == (one_tone(tonic + 1) | one_tone(tonic + 5) |
                                             one_tone(tonic + 8) | one_tone(tonic + 11)))
                    substitute++;
                if (degree == 2 && tones == (one_tone(tonic + 2) | one_tone(tonic + 5) |
                                             one_tone(tonic + 8) | one_tone(tonic))) {
                    const struct Cell *end = &p.harmony.cells[p.harmony.count - 1];
                    if (end - c < 2) continue;
                    int dominant = pitch_class(c[1].chord.root - tonic);
                    if ((dominant == 7 || dominant == 1) && c[2].chord.root == pitch_class(tonic))
                        half++;
                }
            }
            CHECK(asked == 3, "expected three playable chords in %d", number);
            CHECK(number != 460 || (half && substitute),
                  "seed %d phrase %d lacks a complete cadence or substitute", seed, i + 1);
            CHECK(__builtin_popcount(keys) == 3 && outside(&p),
                  "%d seed %d phrase %d does not use all three keys", number, seed, i + 1);
            key = p.harmony.last_key;
            CHECK(is_same_key(key, home) == (i == PHRASES - 1), "%d returns early", number);
        }
    }
    for (int layout = 0; layout < (1 << (MAX_CELLS + 1)); layout++)
        if (roots[layout][0])
            for (int j = 0; j < 3; j++)
                CHECK(__builtin_popcount(roots[layout][j]) > 1,
                      "%d layout %x reveals root %d (mask %x)", number, layout, j + 1, roots[layout][j]);
    CHECK(minor_iv, "no borrowed minor subdominant to play in %d", number);
    CHECK(number != 465 || major_iv, "no major subdominant to compare in %d", number);
}

int main(void)
{
    check_minor(442, &pop_minor, 0);
    check_minor(448, &jazz_minor, 0);
    check_minor(458, &jazz_minor_changes, 1);
    check_minor(461, &pop_minor_changes, 1);
    CHECK(strcmp(lessons[460].form->roles[0], lessons[465].form->roles[0]),
          "the two genres share all progressions");
    check_jazz_sound();
    check_three_keys(460);
    check_three_keys(465);
    return report("songs");
}
