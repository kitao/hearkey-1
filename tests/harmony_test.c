/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Reads progressions in the notation of the lessons and compares them with the chords that
 * a musician would write down.
 */
#include <string.h>

#include "check.h"
#include "hearkey/dice.h"
#include "hearkey/harmony.h"

enum { DRAWS = 400 };

static const struct Key C_MAJOR = {60, 0}, C_MINOR = {60, 1};

static int draw(struct Harmony *harmony, const char *text, struct Key key, int width)
{
    return draw_harmony(harmony, text_in_mode(text, key.is_minor), key, key, width, 0);
}

/* The bass, a colon, and all notes from it upwards: "D:DFAC". */
static void write_chord(char *text, const struct Chord *chord)
{
    static const char *const names[OCTAVE] = {"C", "Db", "D", "Eb", "E", "F",
                                              "Gb", "G", "Ab", "A", "Bb", "B"};
    strcat(text, names[pitch_class(chord->bass)]);
    strcat(text, ":");
    for (int i = 0; i < OCTAVE; i++)
        if (has_tone(tones_of(chord), chord->bass + i))
            strcat(text, names[pitch_class(chord->bass + i)]);
}

static void expect(const char *progression, struct Key key, int width, const char *expected)
{
    struct Harmony harmony;
    char text[200] = "";
    dice_start(1, 0);
    CHECK(draw(&harmony, progression, key, width), "\"%s\" cannot be drawn", progression);
    for (int i = 0; i < harmony.count; i++) {
        if (i) strcat(text, " ");
        write_chord(text, &harmony.cells[i].chord);
    }
    CHECK(!strcmp(text, expected), "\"%s\" is \"%s\" instead of \"%s\"", progression, text,
          expected);
}

static void test_chords_of_a_key(void)
{
    expect("1 4 5 1", C_MAJOR, 0, "C:CEG F:FAC G:GBD C:CEG");
    expect("1 4 5 5j", C_MINOR, 0, "C:CEbG F:FAbC G:GBbD G:GBD");
    expect("2* 5* 1*", C_MAJOR, 0, "D:DFAC G:GBDF C:CEGB");
    expect("2* 57 1", C_MINOR, 0, "D:DFAbC G:GBDF C:CEbG");
    expect("6 3 7", C_MAJOR, 0, "A:ACE E:EGB B:BDF");
}

static void test_qualities(void)
{
    expect("b7 b6 5m 4m", C_MAJOR, 0, "Bb:BbDF Ab:AbCEb G:GBbD F:FAbC");
    expect("4M 57 2m7 7h #4o7", C_MAJOR, 0, "F:FACE G:GBDF D:DFAC B:BDFA Gb:GbACEb");
    expect("1s 5s7 16 1m6", C_MAJOR, 0, "C:CFG G:GCDF C:CEGA C:CEbGA");
    expect("27 b27", C_MAJOR, 0, "D:DGbAC Db:DbFAbB");
}

/* Colors take the place of the fifth. */
static void test_colors(void)
{
    expect("2m7.9 57.b9 1M.9", C_MAJOR, 0, "D:DEFC G:GAbBF C:CDEB");
    expect("57.b9.13", C_MAJOR, 0, "G:GAbBEF");
}

static void test_basses(void)
{
    expect("1^3 4^5 5^7", C_MAJOR, 0, "E:EGC G:GACF B:BDG");
    expect("1:3 4:3", C_MAJOR, 0, "C:CE F:FA");
}

/* The last key is the one that the music has come to. */
static void expect_key(const char *progression, struct Key key, int tonic, int is_minor)
{
    struct Harmony harmony;
    dice_start(1, 0);
    CHECK(draw(&harmony, progression, key, 0), "\"%s\" cannot be drawn", progression);
    CHECK(is_same_key(harmony.last_key, key_on(60 + tonic, is_minor)),
          "\"%s\" ends in %d%s", progression, pitch_class(harmony.last_key.tonic),
          harmony.last_key.is_minor ? " minor" : "");
}

static void test_changes_of_key(void)
{
    expect("1 >3 5 1", C_MAJOR, 0, "C:CEG Bb:BbDF Eb:EbGBb");
    expect("1 >:4 5* 1", C_MAJOR, 0, "C:CEG C:CEGBb F:FAC");
    expect_key("1 >r 5 1", C_MAJOR, 9, 1);
    expect_key("1 >r 5 1", C_MINOR, 3, 0);
    expect_key("1 >p 5 1", C_MAJOR, 0, 1);
    expect_key("1 >-3 5 1 < 5 1", C_MAJOR, 0, 0);
}

/* Every rival comes about as often as the others. */
static void test_rivals(void)
{
    static const struct {
        const char *text;
        int width, rivals;
    } cases[] = {{"4!", 3, 3}, {"2m7!", 4, 3}, {"1M!", 4, 3}, {"57?", 4, 3}, {"/3", 3, 3},
                 {"4^?", 3, 3}, {"0", 0, OCTAVE}};
    for (unsigned i = 0; i < sizeof cases / sizeof *cases; i++) {
        struct Harmony harmony;
        struct Chord found[OCTAVE];
        int counts[OCTAVE] = {0}, count = 0;
        dice_start(1, 0);
        for (int j = 0; j < DRAWS; j++) {
            if (!draw(&harmony, cases[i].text, C_MAJOR, cases[i].width)) continue;
            int k = 0;
            while (k < count && memcmp(&found[k], &harmony.cells[0].chord, sizeof *found)) k++;
            if (k == count && count < OCTAVE) found[count++] = harmony.cells[0].chord;
            if (k < OCTAVE) counts[k]++;
        }
        CHECK(count == cases[i].rivals, "\"%s\" has %d rivals", cases[i].text, count);
        for (int k = 0; k < count; k++)
            CHECK(counts[k] * 2 > DRAWS / count, "\"%s\": a rival comes %d times in %d",
                  cases[i].text, counts[k], DRAWS);
    }
}

/* Naming a color fixes the note without changing how its rivals are voiced. */
static void test_example_colors(void)
{
    struct Harmony unavailable;
    CHECK(!draw(&unavailable, "5a?=13", C_MAJOR, 4), "accepted a missing extension");
    static const struct {
        const char *choices, *example;
        int interval;
    } cases[] = {
        {"57?", "57?=9", 2}, {"2m7?", "2m7?=11", 5},
        {"5a?", "5a?=b9", 1}, {"5a?", "5a?=#9", 3}, {"b2a?", "b2a?=9", 2},
        {"57.#11|57.b13|57.13", "57.#11|57.b13|57.13=b13", 8},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof *cases; i++) {
        for (int seed = 1; seed <= 48; seed++) {
            struct Key key = key_on(seed % OCTAVE, seed / OCTAVE % 2);
            struct Harmony normal, fixed;
            dice_start(seed, 0);
            CHECK(draw(&normal, cases[i].choices, key, 4), "no choices");
            CHECK(draw(&fixed, cases[i].example, key, 4), "no example");
            const struct Cell *a = normal.cells, *b = fixed.cells;
            CHECK(a->possible == b->possible && a->common == b->common && a->rivals == b->rivals,
                  "different rivals for %s", cases[i].example);
            CHECK(has_tone(tones_of(&b->chord), b->chord.root + cases[i].interval),
                  "wrong extension for %s", cases[i].example);
        }
    }
}

int main(void)
{
    test_chords_of_a_key();
    test_qualities();
    test_colors();
    test_basses();
    test_changes_of_key();
    test_rivals();
    test_example_colors();
    return report("harmony");
}
