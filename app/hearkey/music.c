/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "music.h"

const uint8_t MAJOR[] = {0, 2, 4, 5, 7, 9, 11};
const uint8_t MINOR[] = {0, 2, 3, 5, 7, 8, 10};

struct Key key_on(int tonic, int is_minor)
{
    enum { LOWEST_TONIC = 57 };
    return (struct Key){within_octave(tonic, LOWEST_TONIC), is_minor};
}

int is_same_key(struct Key a, struct Key b)
{
    return pitch_class(a.tonic) == pitch_class(b.tonic) && a.is_minor == b.is_minor;
}

struct Key relative_key(struct Key key)
{
    return key_on(key.tonic + (key.is_minor ? MINOR_THIRD : -MINOR_THIRD), !key.is_minor);
}

const uint8_t *key_scale(struct Key key)
{
    return key.is_minor ? MINOR : MAJOR;
}

enum Interval key_third(struct Key key)
{
    return key.is_minor ? MINOR_THIRD : MAJOR_THIRD;
}

int scale_pitch(int root, const uint8_t *scale, int step)
{
    int degree = scale_degree(step);
    return root + (step - degree) / STEPS_PER_OCTAVE * OCTAVE + scale[degree];
}

int is_in_scale(int semitones, const uint8_t *scale)
{
    for (int i = 0; i < STEPS_PER_OCTAVE; i++)
        if (scale[i] == pitch_class(semitones)) return 1;
    return 0;
}

/* The letters of the twelve tonics. */
static const uint8_t major_tonics[OCTAVE] = {0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6};
static const uint8_t minor_tonics[OCTAVE] = {0, 0, 1, 2, 2, 3, 3, 4, 4, 5, 6, 6};

int tonic_letter(struct Key key)
{
    return (key.is_minor ? minor_tonics : major_tonics)[pitch_class(key.tonic)];
}

static int nearest_to_zero(int semitones)
{
    return pitch_class(semitones + OCTAVE / 2) - OCTAVE / 2;
}

int accidental(int pitch, int letter)
{
    return nearest_to_zero(pitch - MAJOR[letter]);
}

int accidental_on_step(int pitch, int step, struct Key key)
{
    return nearest_to_zero(pitch - key.tonic - key_scale(key)[step]);
}

int step_in_key(int pitch, struct Key key)
{
    static const uint8_t steps[OCTAVE] = {0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6};
    return steps[pitch_class(pitch - key.tonic)];
}

int letter_on_step(int pitch, int step, struct Key key, int chord_member)
{
    int letter = scale_degree(tonic_letter(key) + step), own = major_tonics[pitch_class(pitch)];
    int is_white = !accidental(pitch, own), is_double = distance(accidental(pitch, letter), 0) > 1;
    int degree = pitch_class(pitch - key.tonic);
    int in_scale = is_in_scale(degree, key_scale(key));
    int ascending = key.is_minor && step >= 5 && degree == MAJOR[step];
    return is_double || (is_white && !in_scale && !ascending && !chord_member) ? own : letter;
}

int wrap(int value, int size)
{
    int remainder = value % size;
    return remainder < 0 ? remainder + size : remainder;
}

int pitch_class(int pitch)
{
    return wrap(pitch, OCTAVE);
}

int scale_degree(int step)
{
    return wrap(step, STEPS_PER_OCTAVE);
}

int clamp(int value, int lowest, int highest)
{
    return value < lowest ? lowest : value > highest ? highest : value;
}

int distance(int from, int to)
{
    return from < to ? to - from : from - to;
}

int within_octave(int pitch, int lowest)
{
    return lowest + pitch_class(pitch - lowest);
}

int is_on_keyboard(int pitch, int octave)
{
    int key = pitch - LOWEST_KEY - OCTAVE * octave;
    return key >= 0 && key < KEYS;
}

int nearest_on_keyboard(int pitch, int octave)
{
    int lowest = LOWEST_KEY + OCTAVE * octave;
    while (pitch < lowest) pitch += OCTAVE;
    while (pitch >= lowest + KEYS) pitch -= OCTAVE;
    return pitch;
}
