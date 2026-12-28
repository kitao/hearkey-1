/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "judge.h"
#include "walk.h"

static int is_found(const struct Answer *answer, int note)
{
    return answer->found >> note & 1;
}

static int first_open(const struct Answer *answer)
{
    int note = 0;
    while (is_found(answer, note)) note++;
    return note;
}

static int is_same_note(const struct Question *question, int note, int pitch)
{
    return pitch_class(pitch) == pitch_class(question->notes[note].pitch);
}

/* The next key of the note in the direction of the line. */
static int next_key(const struct Question *question, int note, int last_key)
{
    int move = question->notes[note].pitch - question->notes[note - 1].pitch;
    return move % OCTAVE ? last_key + move % OCTAVE : last_key + clamp(move, -OCTAVE, OCTAVE);
}

/* At the end of the keyboard, where no key is left in the direction of the line, any octave
 * is right. */
static int is_right_way(const struct Question *question, int note, int last_key, int pitch,
                        int previous_octave, int octave)
{
    int nearest = next_key(question, note, last_key);
    if (!is_on_keyboard(nearest, previous_octave) && !is_on_keyboard(nearest, octave)) return 1;
    if (nearest == last_key) return pitch == nearest;
    return nearest > last_key ? pitch >= nearest : pitch <= nearest;
}

/* How far a line has to move until all of it has keys. One that is too wide stays. */
static int move_to_keyboard(const struct Question *question, int first, int octave)
{
    /* A single degree already belongs to the line that will lead home from it. */
    int pitches[MAX_NOTES], count = pitches_home(question, pitches);
    if (!count) {
        const struct Note *notes = question->notes;
        pitches[count++] = notes[first].pitch;
        for (int i = first + 1; i < question->note_count && notes[i].match == FROM_LAST; i++)
            pitches[count++] = notes[i].pitch;
    }
    int lowest = pitches[0], highest = lowest;
    for (int i = 1; i < count; i++) {
        if (pitches[i] < lowest) lowest = pitches[i];
        if (pitches[i] > highest) highest = pitches[i];
    }
    /* Let the descent from high Sol and from low Sol end at the same lit Do. */
    if (question->is_walk || (question->is_sung && question->note_count == 1)) {
        int home = nearest_on_keyboard(reference_pitch(question), octave);
        int shift = home - pitches[count - 1];
        if (is_on_keyboard(lowest + shift, octave) && is_on_keyboard(highest + shift, octave))
            return shift;
    }
    int move = nearest_on_keyboard(lowest, octave) - lowest;
    move += nearest_on_keyboard(highest + move, octave) - (highest + move);
    return is_on_keyboard(lowest + move, octave) ? move : 0;
}

int key_to_show(const struct Question *question, int note, int octave)
{
    int first = note;
    while (question->notes[first].match == FROM_LAST) first--;
    int move = move_to_keyboard(question, first, octave);
    int last_key = nearest_on_keyboard(question->notes[first].pitch + move, octave);
    for (int i = first + 1; i <= note; i++) {
        int key = question->notes[i].pitch + move;
        if (!is_on_keyboard(key, octave) || !is_right_way(question, i, last_key, key, octave, octave))
            key = nearest_on_keyboard(next_key(question, i, last_key), octave);
        last_key = key;
    }
    return last_key;
}

static enum Verdict accept(struct Answer *answer, int note, int pitch, int octave)
{
    answer->found |= 1 << note;
    answer->last_key = pitch;
    answer->octave = octave;
    return RIGHT;
}

/* The notes of a chord wait for its lowest one, and then they may come in any order. */
static enum Verdict judge_chord(struct Answer *answer, const struct Question *question, int bass,
                                int pitch, int octave)
{
    for (int i = bass; i < question->note_count; i++) {
        if (i > bass && question->notes[i].match != TOGETHER) break;
        if (!is_same_note(question, i, pitch)) continue;
        if (is_found(answer, i)) return FOUND_BEFORE;
        if (i > bass && !is_found(answer, bass)) return NOT_LOWEST;
        return accept(answer, i, pitch, octave);
    }
    return WRONG_NOTE;
}

enum Verdict judge(struct Answer *answer, const struct Question *question, int pitch, int octave)
{
    int note = first_open(answer);
    const struct Note *notes = question->notes;
    if (notes[note].match == FROM_LAST) {
        if (!is_same_note(question, note, pitch)) return WRONG_NOTE;
        if (!is_right_way(question, note, answer->last_key, pitch, answer->octave, octave))
            return WRONG_DIRECTION;
        return accept(answer, note, pitch, octave);
    }
    while (notes[note].match == TOGETHER) note--;
    return judge_chord(answer, question, note, pitch, octave);
}

int is_mistake(enum Verdict verdict)
{
    return verdict >= WRONG_NOTE;
}

int notes_found(const struct Answer *answer)
{
    return __builtin_popcount(answer->found);
}

int is_complete(const struct Answer *answer, const struct Question *question)
{
    return notes_found(answer) == question->note_count;
}
