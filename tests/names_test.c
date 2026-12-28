/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Compares the names of notes with the way that musicians write them. "~" is a flat.
 */
#include <string.h>

#include "check.h"
#include "hearkey/harmony.h"
#include "hearkey/names.h"

enum { C = 60, D = C + 2, E = C + 4, F = C + 5, G = C + 7, A = C + 9, B = C + 11 };

/* The pitches end with a zero. */
static void test_notes(struct Key key, const uint8_t *pitches, enum Match match, int is_sung,
                       const char *expected)
{
    struct Question question = {.key = key, .last_key = key, .is_sung = is_sung};
    char names[MAX_NAMES_LENGTH];
    for (int i = 0; pitches[i]; i++)
        ask(&question, key, (struct Note){.pitch = pitches[i], .match = i ? match : ANYWHERE,
                                          .step = step_in_key(pitches[i], key)});
    write_names(names, &question, question.note_count);
    CHECK(!strcmp(names, expected), "\"%s\" instead of \"%s\"", names, expected);
}

#define PITCHES(...) (const uint8_t[]){__VA_ARGS__, 0}
#define LINE(tonic, is_minor, names, ...) \
    test_notes(key_on(tonic, is_minor), PITCHES(__VA_ARGS__), FROM_LAST, 0, names)
#define CHORD(tonic, is_minor, names, ...) \
    test_notes(key_on(tonic, is_minor), PITCHES(__VA_ARGS__), TOGETHER, 0, names)
#define SUNG(tonic, is_minor, names, ...) \
    test_notes(key_on(tonic, is_minor), PITCHES(__VA_ARGS__), FROM_LAST, 1, names)

static void test_scales(void)
{
    LINE(F, 0, "F G A B~ C", F, G, A, A + 1, C);
    LINE(D, 0, "D E F# G A", D, E, F + 1, G, A);
    LINE(C + 1, 0, "D~ E~ F G~", C + 1, D + 1, F, F + 1);
    LINE(F + 1, 0, "G~ A~ B~ C~ D~", F + 1, G + 1, A + 1, B, C + 1);
    LINE(C, 1, "C D E~ F G A~ B~", C, D, D + 1, F, G, G + 1, A + 1);
    LINE(E, 1, "E F# G A B", E, F + 1, G, A, B);
    LINE(G + 1, 1, "G# A# B", G + 1, A + 1, B);
    LINE(D + 1, 1, "E~ F G~ A~ B~ C~ D~", D + 1, F, F + 1, G + 1, A + 1, B, C + 1);
}

/* The fourth is raised, in minor also the third, the sixth and the seventh. Other steps are
 * lowered. White keys go by their own letters, so no name has two signs. */
static void test_foreign_notes(void)
{
    LINE(C, 0, "D D~ C", D, C + 1, C);
    LINE(C, 0, "G F# G", G, F + 1, G);
    LINE(C, 0, "A A~ G", A, G + 1, G);
    LINE(A, 1, "A G# A", A, G + 1, A);
    LINE(G, 1, "G F# G", G, F + 1, G);
    LINE(F + 1, 1, "D# E# F#", D + 1, F, F + 1);
    LINE(C + 1, 1, "A# B# C#", A + 1, C, C + 1);
    LINE(G + 1, 1, "E# G G#", F, G, G + 1);
    LINE(D + 1, 0, "F E F B B~", F, E, F, B, A + 1);
    LINE(F + 1, 0, "A~ G G~", G + 1, G, F + 1);
}

static void test_chords(void)
{
    CHORD(C, 0, "ACF", A, C, F);
    CHORD(C, 0, "CEG", C, E, G);
    CHORD(C, 0, "GBDF", G, B, D, F);
    CHORD(A, 1, "EG#B", E, G + 1, B);
    CHORD(C + 1, 0, "D~FA~", C + 1, F, G + 1);
}

/* The notes that a chord brings into the key go by thirds from its root. */
static void test_written_chord(const char *chord, struct Key key, int is_sung,
                               const char *expected)
{
    struct Harmony harmony;
    struct Question question = {.key = key, .last_key = key, .is_sung = is_sung};
    char names[MAX_NAMES_LENGTH];
    draw_harmony(&harmony, whole_text(chord), key, key, 0, 0);
    const struct Cell *cell = &harmony.cells[0];
    for (int pitch = cell->chord.bass; pitch < cell->chord.bass + OCTAVE; pitch++)
        if (has_tone(tones_of(&cell->chord), pitch))
            ask(&question, key, (struct Note){.pitch = pitch, .match = TOGETHER,
                                              .step = written_step(cell, pitch)});
    write_names(names, &question, question.note_count);
    CHECK(!strcmp(names, expected), "%s is \"%s\" instead of \"%s\"", chord, names, expected);
}

static void test_foreign_chords(void)
{
    struct Key c = key_on(C, 0), a_minor = key_on(A, 1), g_flat = key_on(F + 1, 0);
    test_written_chord("3j", c, 0, "EG#B");
    test_written_chord("67", c, 0, "AC#EG");
    test_written_chord("7j", c, 0, "BD#F#");
    test_written_chord("4m", c, 0, "FA~C");
    test_written_chord("b7m", c, 0, "B~D~F");
    test_written_chord("b6", c, 0, "A~CE~");
    test_written_chord("#4h", c, 0, "F#ACE");
    test_written_chord("#5h", key_on(G, 0), 0, "D#F#AC#");
    test_written_chord("57.#9", c, 0, "GA#BF");
    test_written_chord("57.#11", c, 0, "GBC#F");
    test_written_chord("57.b13", c, 0, "GBE~F");
    test_written_chord("5j", a_minor, 0, "EG#B");
    test_written_chord("57", key_on(F + 1, 1), 0, "C#E#G#B");
    test_written_chord("57", key_on(C + 1, 1), 0, "G#B#D#F#");
    test_written_chord("b3m", g_flat, 0, "ACE");
    test_written_chord("3j", c, 1, "MiSol#Ti");
    test_written_chord("5j", a_minor, 1, "MiSol#Ti");
}

/* A white key takes the letter that a player knows, and the whole chord follows its root. */
static void test_moved_chord(const char *chord, int tonic, const char *expected)
{
    struct Harmony harmony;
    struct Key c = key_on(C, 0), key = key_on(tonic, 0);
    struct Question question = {.key = key, .last_key = key, .task = PLAY_CHORDS};
    char names[MAX_NAMES_LENGTH];
    int shift = pitch_class(tonic);
    draw_harmony(&harmony, whole_text(chord), c, c, 0, 0);
    const struct Cell *cell = &harmony.cells[0];
    for (int pitch = cell->chord.bass; pitch < cell->chord.bass + OCTAVE; pitch++)
        if (has_tone(tones_of(&cell->chord), pitch))
            ask(&question, key, (struct Note){.pitch = pitch + shift, .match = TOGETHER,
                                              .step = step_in_moved_chord(cell, pitch, shift)});
    write_names(names, &question, question.note_count);
    CHECK(!strcmp(names, expected), "%s on %d is \"%s\" instead of \"%s\"", chord, tonic, names,
          expected);
}

static void test_moved_chords(void)
{
    test_moved_chord("7o", B, "A#C#E");
    test_moved_chord("7m", B, "A#C#E#");
    test_moved_chord("7s", B, "A#D#E#");
    test_moved_chord("4^6", C, "ACF");
    test_moved_chord("7j", B, "A#DE#"); /* C double sharp uses the D key's name. */
    test_moved_chord("b27.b9", C + 1, "DE~F#C");
    test_moved_chord("b37", C, "E~GB~D~");
    test_moved_chord("b37", C + 1, "EG#BD");
    test_moved_chord("b6j", C + 1, "AC#E");
    test_moved_chord("b6M", D + 1, "BD#F#A#");
    test_moved_chord("b77", F + 1, "EG#BD");
    test_moved_chord("#4h", B, "FA~C~E~"); /* The fifth of F half diminished is C flat. */
    test_moved_chord("4:4", C, "FB");     /* The fourth keeps its own letter. */
    test_moved_chord("4:4", G, "CF#");
    test_moved_chord("2m7", D + 1, "FA~CE~");
}

/* Major starts on Do and minor on La, so the same scale has the same names. */
static void test_sung_names(void)
{
    SUNG(G, 0, "Do Re Mi Fa Sol La Ti", G, A, B, C, D, E, F + 1);
    SUNG(E, 1, "La Ti Do Re Mi Fa Sol", E, F + 1, G, A, B, C, D);
    SUNG(C, 0, "Mi~ Fa# La~ Ti~", D + 1, F + 1, G + 1, A + 1);
    SUNG(A, 1, "Sol# Fa# La", G + 1, F + 1, A);
}

static void test_keys(void)
{
    static const char *const expected[] = {
        "C", "D~", "D", "E~", "E", "F", "G~", "G", "A~", "A", "B~", "B",
        "C minor", "C# minor", "D minor", "E~ minor", "E minor", "F minor", "F# minor",
        "G minor", "G# minor", "A minor", "B~ minor", "B minor"};
    for (int i = 0; i < 2 * OCTAVE; i++) {
        char text[20] = "";
        append_key(text, key_on(C + i % OCTAVE, i / OCTAVE));
        CHECK(!strcmp(text, expected[i]), "\"%s\" instead of \"%s\"", text, expected[i]);
    }
}

/* C and A minor have the same notes, and the way from one to the other leads back. */
static void test_relative_keys(void)
{
    for (int i = 0; i < 2 * OCTAVE; i++) {
        struct Key key = key_on(C + i % OCTAVE, i / OCTAVE), relative = relative_key(key);
        CHECK(is_same_key(relative_key(relative), key), "key %d is not its own relative", i);
        for (int pitch = C; pitch < C + OCTAVE; pitch++)
            CHECK(is_in_scale(pitch - key.tonic, key_scale(key)) ==
                      is_in_scale(pitch - relative.tonic, key_scale(relative)),
                  "key %d and its relative differ in %d", i, pitch);
    }
}

int main(void)
{
    test_scales();
    test_foreign_notes();
    test_chords();
    test_foreign_chords();
    test_moved_chords();
    test_sung_names();
    test_keys();
    test_relative_keys();
    return report("names");
}
