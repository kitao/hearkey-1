/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "walk.h"

/* A raised note goes on up and a lowered one down. In the key the degrees above sol rise to the
 * tonic and the others fall, in minor as in major. */
static int next_on_way(int pitch, struct Key key)
{
    int accidental = accidental_on_step(pitch, step_in_key(pitch, key), key);
    if (accidental) return pitch + accidental;
    int direction = pitch_class(pitch - key.tonic) > PERFECT_FIFTH ? 1 : -1;
    do pitch += direction;
    while (!is_in_scale(pitch - key.tonic, key_scale(key)));
    return pitch;
}

int pitches_home(const struct Question *question, int pitches[MAX_NOTES])
{
    if (!question->is_sung || question->note_count != 1) return 0;
    struct Key key = question->key;
    int pitch = question->notes[0].pitch, count = 0;
    while (pitch_class(pitch - key.tonic)) {
        if (count == MAX_NOTES - 1) return 0; /* Leave room for the tonic. */
        pitches[count++] = pitch;
        pitch = next_on_way(pitch, key);
    }
    if (count) pitches[count++] = pitch;
    return count;
}

int walk_home(struct Question *question)
{
    enum { LAST_LENGTH = 3 };
    int pitches[MAX_NOTES], count = pitches_home(question, pitches);
    if (!count) return 0;
    struct Key key = question->key;
    question->is_walk = 1;
    question->note_count = question->sound_count = 0;
    for (int at = 0; at < count; at++) {
        ask(question, key, (struct Note){.at = at, .length = at == count - 1 ? LAST_LENGTH : 1,
                                         .pitch = pitches[at], .match = at ? FROM_LAST : ANYWHERE,
                                         .step = step_in_key(pitches[at], key)});
    }
    return 1;
}
