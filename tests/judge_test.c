/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Holds the judge to the rules for octaves, directions, order and the lowest note.
 */
#include "board.h"
#include "check.h"
#include "hearkey/composer.h"
#include "hearkey/walk.h"

enum { C = MIDDLE_C, D = C + 2, E = C + 4, G = C + 7 };

static struct Question question;
static struct Answer answer;
static int octave; /* Of the keyboard. */

static void begin(void)
{
    question = (struct Question){.key = key_on(C, 0)};
    answer = (struct Answer){0};
}

static void add(int pitch, enum Match match)
{
    ask(&question, question.key, (struct Note){.pitch = pitch, .match = match});
}

static void expect(int pitch, enum Verdict expected)
{
    enum Verdict verdict = judge(&answer, &question, pitch, octave);
    CHECK(verdict == expected, "pitch %d gives %d instead of %d", pitch, verdict, expected);
}

/* The first note, and then one that lies so many semitones higher. */
static void begin_line(int first, int distance)
{
    begin();
    add(first, ANYWHERE);
    add(first + distance, FROM_LAST);
}

/* The first note counts in every octave. */
static void test_single_note(void)
{
    for (int pitch = LOWEST_BASS; pitch <= HIGHEST_KEY + OCTAVE; pitch++) {
        begin();
        add(E, ANYWHERE);
        expect(pitch, pitch_class(pitch) == pitch_class(E) ? RIGHT : WRONG_NOTE);
    }
}

/* The second note after every key: in the right direction it counts in every octave. Where the
 * keyboard has no key in that direction, the other one is right as well. */
static void test_distances(void)
{
    for (int shifted = -1; shifted <= 1; shifted++)
        for (int distance = -OCTAVE; distance <= OCTAVE; distance++)
            for (int i = 0; i < KEYS; i++)
                for (int j = 0; j < KEYS; j++) {
                    int first = LOWEST_KEY + i + OCTAVE * octave;
                    int pitch = LOWEST_KEY + j + OCTAVE * shifted;
                    int next = first + distance;
                    int has_key = is_on_keyboard(next, octave) || is_on_keyboard(next, shifted);
                    int is_right_way = distance > 0   ? pitch > first
                                       : distance < 0 ? pitch < first
                                                      : pitch == first;
                    begin_line(first, distance);
                    expect(first, RIGHT);
                    enum Verdict expected = pitch_class(pitch - next) ? WRONG_NOTE
                                            : is_right_way || !has_key ? RIGHT : WRONG_DIRECTION;
                    CHECK(judge(&answer, &question, pitch, shifted) == expected,
                          "%d to %d after OCT from %d to %d, expected move %d",
                          first, pitch, octave, shifted, distance);
                }
}

static void test_line_in_another_octave(void)
{
    begin_line(C, G - C);
    expect(C + OCTAVE, RIGHT);
    expect(G, WRONG_DIRECTION);
    CHECK(!is_complete(&answer, &question), "one of two notes is enough");
    expect(G + OCTAVE, RIGHT);
    CHECK(is_complete(&answer, &question), "both notes are not enough");
}

static void begin_chord(void)
{
    begin();
    add(E, ANYWHERE);
    add(G, TOGETHER);
    add(C + OCTAVE, TOGETHER);
}

/* The lowest note comes first, the others in any order and any octave. */
static void test_chord(void)
{
    begin_chord();
    expect(G, NOT_LOWEST);
    expect(D, WRONG_NOTE);
    expect(E + OCTAVE, RIGHT);
    expect(E, FOUND_BEFORE);
    expect(C, RIGHT);
    expect(C + OCTAVE, FOUND_BEFORE);
    expect(D, WRONG_NOTE);
    expect(G - OCTAVE, RIGHT);
    CHECK(is_complete(&answer, &question), "the chord is not complete in this order");
}

/* The second chord waits until the first one is complete. */
static void test_two_chords(void)
{
    begin_chord();
    add(D, ANYWHERE);
    add(G, TOGETHER);
    expect(E, RIGHT);
    expect(G, RIGHT);
    expect(D, WRONG_NOTE);
    expect(C, RIGHT);
    expect(E, WRONG_NOTE);
    expect(G, NOT_LOWEST);
    expect(D, RIGHT);
    expect(G, RIGHT);
    CHECK(is_complete(&answer, &question), "two chords are not complete");
}

/* One more note of the bass follows its chord. */
static void test_link(void)
{
    begin_chord();
    add(D - OCTAVE, ANYWHERE);
    expect(E, RIGHT);
    expect(G, RIGHT);
    expect(C, RIGHT);
    expect(C, WRONG_NOTE);
    expect(D, RIGHT);
    CHECK(is_complete(&answer, &question), "the link does not count");
}

/* How many semitones lie between the lowest and the highest note, and whether all of them have
 * their own keys. */
static int measure(int *is_in_reach, int *shift)
{
    struct Question line = question;
    walk_home(&line);
    int lowest = line.notes[0].pitch, highest = lowest;
    for (int i = 1; i < line.note_count; i++) {
        if (line.notes[i].pitch < lowest) lowest = line.notes[i].pitch;
        if (line.notes[i].pitch > highest) highest = line.notes[i].pitch;
    }
    *shift = 0;
    if (line.is_walk || (line.is_sung && line.note_count == 1)) {
        int home = nearest_on_keyboard(reference_pitch(&line), octave);
        int delta = home - line.notes[line.note_count - 1].pitch;
        if (is_on_keyboard(lowest + delta, octave) && is_on_keyboard(highest + delta, octave))
            *shift = delta;
    }
    *is_in_reach = is_on_keyboard(lowest + *shift, octave) && is_on_keyboard(highest + *shift, octave);
    return highest - lowest;
}

/* Whoever plays the keys that light up is right, wherever OCT has put the keyboard. What sounds
 * within its reach shows its own keys. A line that has to move keeps its shape if it is so narrow
 * that it has keys in some octave. */
static void check_shown_keys(int lesson)
{
    int is_in_reach, shift, width = measure(&is_in_reach, &shift), last_key = 0;
    answer = (struct Answer){0};
    for (int i = 0; i < question.note_count; i++) {
        int pitch = question.notes[i].pitch, key = key_to_show(&question, i, octave);
        int keeps_shape = question.notes[i].match == FROM_LAST && width <= KEYS - OCTAVE;
        CHECK(is_on_keyboard(key, octave), "lesson %d lights no key", lesson);
        CHECK(judge(&answer, &question, key, octave) == RIGHT,
              "lesson %d: key %d is shown for %d and is wrong", lesson, key, pitch);
        CHECK(!is_in_reach || key == pitch + shift, "lesson %d shows %d instead of %d",
              lesson, key, pitch + shift);
        CHECK(!keeps_shape || key - last_key == pitch - question.notes[i - 1].pitch,
              "lesson %d: the lights go from %d to %d", lesson, last_key, key);
        last_key = key;
    }
}

static void test_shown_keys(void)
{
    enum { ATTEMPTS = 2 };
    for (int lesson = 1; lesson <= LESSONS; lesson++)
        for (uint32_t seed = 1; seed <= ATTEMPTS; seed++) {
            struct Attempt attempt = attempt_start(lesson, seed);
            while (!is_finished(&attempt)) {
                compose(&question, &attempt);
                check_shown_keys(lesson);
                attempt_hear(&attempt, question.key);
                attempt_pass(&attempt, question.last_key);
            }
        }
}

/* From every note that a lesson can ask for the lights go home as the scale does. */
static void test_way_home(void)
{
    for (int pitch = LOWEST_BASS; pitch <= HIGHEST_KEY + OCTAVE; pitch++)
        for (int mode = 0; mode < 2 * OCTAVE; mode++) {
            begin();
            question.key = key_on(mode % OCTAVE, mode / OCTAVE);
            question.is_sung = 1;
            add(pitch, ANYWHERE);
            int first = key_to_show(&question, 0, octave);
            int walks = walk_home(&question);
            CHECK(walks == (pitch_class(pitch) != mode % OCTAVE),
                  "wrong walk from %d in key %d", pitch, mode);
            if (!walks) continue;
            CHECK(first == key_to_show(&question, 0, octave),
                  "the light moves at the start of the walk from %d in key %d", pitch, mode);
            check_shown_keys(0);
        }
}

int main(void)
{
    test_single_note();
    for (octave = -1; octave <= 1; octave++) {
        test_distances();
        test_shown_keys();
        test_way_home();
    }
    octave = 0;
    test_line_in_another_octave();
    test_chord();
    test_two_chords();
    test_link();
    return report("judge");
}
