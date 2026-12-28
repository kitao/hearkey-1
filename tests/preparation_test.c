/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * A song or review may combine earlier skills. Every chord it asks for
 * must have been available in an earlier exercise, with the same bass.
 */
#include "cases.h"
#include "check.h"
#include "hearkey/composer.h"

enum { SETS = 1 << OCTAVE };
static uint8_t here[SETS], earlier[SETS], alone[SETS];

/* An octave or a transposition changes no answer. A change of bass can. */
static int above_bass(const struct Chord *chord)
{
    int shape = 0;
    uint16_t tones = tones_of(chord);
    for (int i = 0; i < OCTAVE; i++)
        if (has_tone(tones, chord->bass + i)) shape |= 1 << i;
    return shape;
}

static void collect(const struct Subject *subject, int minor, int number)
{
    int width = read_format(subject->format).width;
    if (width < 3) return;
    struct Key key = key_on(0, minor);
    struct Text ways = text_in_mode(subject->harmony, minor);
    for (int way = 0; way < count_parts(ways, ';'); way++) {
        struct Text chords = part_of(ways, ';', way);
        int found = 0;
        int check_dominant = subject == &subjects[WALKING_MODULATIONS] ||
                             subject == &subjects[MODULATING_CHORDS];
        uint16_t roots[MAX_CELLS] = {0};
        first_case();
        do {
            struct Harmony harmony;
            if (!draw_harmony(&harmony, chords, key, key, width, 0)) continue;
            for (int i = 0; i < harmony.count; i++) {
                const struct Cell *cell = &harmony.cells[i];
                if (!cell->is_asked) continue;
                if (check_dominant)
                    roots[i] |= one_tone(cell->chord.root - cell->key.tonic);
                int shape = above_bass(&cell->chord);
                if (!here[shape] && width == 5 && read_format(subject->format).chords > 1)
                    CHECK(alone[shape], "Lesson %d, no single chord practice for %#03x",
                          number, shape);
                here[shape] = 1;
                found = 1;
            }
        } while (next_case());
        CHECK(found, "Lesson %d, no chord in way %d", number, way + 1);
        if (check_dominant) {
            int choices = 0;
            for (int i = 0; i < MAX_CELLS; i++)
                if (roots[i] == (one_tone(1) | one_tone(7))) choices++;
            CHECK(choices, "Lesson %d, way %d fixes the dominant by its dashes", number, way + 1);
        }
    }
}

static void entire_song(const struct Lesson *lesson, int number)
{
    const struct Form *form = lesson->form;
    if (read_format(lesson->format).width < 3) return;
    for (int role = 0; role < MAX_ROLES && form->roles[role]; role++) {
        struct Text ways = whole_text(form->roles[role]);
        for (int i = 0; i < count_parts(ways, ';'); i++) {
            struct Text chords = part_of(ways, ';', i);
            int starts = song_ways(chords, lesson->format);
            for (int start = 0; start < starts; start++) {
                struct Subject subject;
                char text[MAX_TEXT];
                write_song_subject(&subject, text, form, lesson->format, chords, start);
                collect(&subject, form->mode == MINOR_KEYS, number);
            }
        }
    }
}

/* Check the draw that reaches the learner after arrangement and transposition.
 * With identical rests the screen cannot disclose the new cadence. */
static void check_extensions(int number)
{
    enum { HALF_DIMINISHED, SUSPENDED, FAMILIES, RUNS = 128 };
    uint8_t heard[SETS] = {0};
    int chords = format_in(&lessons[number], 0).chords;
    for (int run = 1; run <= RUNS; run++) {
        struct Attempt attempt = attempt_start(number, next_seed(run));
        int hits[FAMILIES] = {0}, pairings[4] = {0};
        while (!is_finished(&attempt)) {
            struct Question q;
            compose(&q, &attempt);
            CHECK(q.task == PLAY_CHORDS && q.note_count == 5 * chords, "%d changed task", number);
            CHECK(q.rest_count == 3 - chords && (q.rests[0].at == 0) == (chords == 1) &&
                  q.rests[q.rest_count - 1].at > q.notes[q.note_count - 1].at,
                  "Lesson %d reveals a chord by its rests", number);
            int pairing = 0;
            for (int i = 0; i < q.note_count; i += 5) {
                int bass = q.notes[i].pitch, shape = 0, played = 0;
                for (int j = i; j < i + 5; j++)
                    shape |= one_tone(q.notes[j].pitch - bass);
                for (int j = 0; j < q.sound_count; j++) {
                    const struct Sound *sound = &q.sounds[j];
                    if (sound->voice == CHORDS && sound->at >= q.notes[i].at &&
                        sound->at < q.notes[i].at + q.notes[i].length)
                        played |= one_tone(sound->pitch - bass);
                }
                CHECK(count_tones(shape) == 5 && (played & shape) == shape && here[shape],
                      "Lesson %d, target %#03x, scheduled %#03x", number, shape, played);
                heard[shape] = 1;
                if (has_tone(shape, MINOR_THIRD) && has_tone(shape, DIMINISHED_FIFTH)) {
                    hits[HALF_DIMINISHED]++;
                    pairing |= 1;
                }
                if (has_tone(shape, PERFECT_FOURTH) && !has_tone(shape, MINOR_THIRD)) {
                    hits[SUSPENDED]++;
                    pairing |= 2;
                }
            }
            if (chords == 2) {
                int root = pitch_class(q.notes[0].pitch - q.key.tonic);
                int next = pitch_class(q.notes[5].pitch - q.key.tonic);
                if (root == 2 || (q.key.is_minor && root == 8)) {
                    CHECK(next == PERFECT_FIFTH, "lesson %d, preparation without V", number);
                    pairings[pairing]++;
                }
            }
            attempt_hear(&attempt, q.key);
            attempt_pass(&attempt, q.last_key);
        }
        for (int i = 0; i < FAMILIES; i++)
            CHECK(chords == 1 ? hits[i] >= 1 : hits[i] == 4,
                  "Lesson %d, family %d occurred %d times", number, i, hits[i]);
        if (chords == 2)
            for (int i = 0; i < 4; i++)
                CHECK(pairings[i] == 2, "Lesson %d, pairing %d occurred %d times",
                      number, i, pairings[i]);
    }
    for (int i = 0; i < SETS; i++)
        CHECK(!here[i] || heard[i], "Lesson %d never played %#03x", number, i);
}

int main(void)
{
    for (int number = 1; number <= LESSONS; number++) {
        const struct Lesson *lesson = &lessons[number];
        memset(here, 0, sizeof here);
        if (lesson->form) entire_song(lesson, number);
        else for (int i = 0; i < subject_count(lesson); i++) {
            const struct Subject *subject = subject_in(lesson, i);
            for (int minor = 0; minor <= 1; minor++)
                if (subject->modes & (1 << minor)) collect(subject, minor, number);
        }
        struct Format format = format_in(lesson, 0);
        if (lesson->kind == SUBJECT && format.width == 5) check_extensions(number);
        for (int i = 0; i < SETS; i++) if (here[i]) {
            if (lesson->kind == SUBJECT) {
                earlier[i] = 1;
                if (format.chords == 1) alone[i] = 1;
            }
            else CHECK(earlier[i], "Lesson %d, %s, unprepared chord above bass %#03x",
                       number, lesson->title, i);
        }
    }
    return report("Preparation for songs and reviews");
}
