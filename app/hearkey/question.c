/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "question.h"

int is_single_note(const struct Question *question)
{
    return question->note_count == 1 &&
           (question->task == PLAY_MELODY || question->task == PLAY_BASS);
}

int reference_pitch(const struct Question *question)
{
    return question->key.tonic + OCTAVE * question->octave;
}

void add_sound(struct Question *question, enum Voice voice, int pitch, int at, int length)
{
    if (question->sound_count == MAX_SOUNDS) return;
    question->sounds[question->sound_count++] =
        (struct Sound){.at = at, .length = length, .voice = voice, .pitch = pitch};
}

void ask(struct Question *question, struct Key key, struct Note note)
{
    if (question->note_count == MAX_NOTES) return;
    int member = question->task == PLAY_CHORDS && note.match != FROM_LAST;
    note.letter = letter_on_step(note.pitch, note.step, key, member);
    question->notes[question->note_count++] = note;
}
