/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "names.h"

#include <string.h>

#include "lesson.h"

static void append_sign(char *text, int accidental)
{
    static const char *const signs[] = {"~", "", "#"};
    strcat(text, signs[accidental + 1]);
}

static void append_note(char *text, int pitch, int letter)
{
    static const char letters[] = "CDEFGAB";
    strncat(text, &letters[letter], 1);
    append_sign(text, accidental(pitch, letter));
}

void append_degree(char *text, struct Key key, int step)
{
    append_note(text, scale_pitch(key.tonic, key_scale(key), step),
                scale_degree(tonic_letter(key) + step));
}

void append_tonic(char *text, struct Key key)
{
    append_note(text, key.tonic, tonic_letter(key));
}

void append_key(char *text, struct Key key)
{
    append_tonic(text, key);
    if (key.is_minor) strcat(text, " minor");
}

/* A minor key takes the names of its relative major, so its home is La. */
const char *syllable(int step, int is_minor)
{
    enum { DO, LA = 5 };
    static const char *const syllables[] = {"Do", "Re", "Mi", "Fa", "Sol", "La", "Ti"};
    return syllables[scale_degree(step + (is_minor ? LA : DO))];
}

static void append_syllable(char *text, const struct Note *note, struct Key key)
{
    strcat(text, syllable(note->step, key.is_minor));
    append_sign(text, accidental_on_step(note->pitch, note->step, key));
}

void write_names(char text[MAX_NAMES_LENGTH], const struct Question *question, int count)
{
    text[0] = '\0';
    for (int i = 0; i < count; i++) {
        const struct Note *note = &question->notes[i];
        if (i && note->match != TOGETHER) strcat(text, " ");
        if (!SHORT_COURSE && question->is_sung) append_syllable(text, note, question->key);
        else append_note(text, note->pitch, note->letter);
    }
}
