/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "band.h"

#include "dice.h"

#define COUNT(list) ((int)(sizeof(list) / sizeof *(list)))

const struct Instrument PIANO = {0, 100, 0};

/* Match both the first 80 ms and the first 220 ms to the keyboard piano.
 * Those that are clear in a chord come first. */
static const struct Instrument sounds[] = {
    {0, 100, 0}, {8, 77, 0},   {12, 75, 0}, {16, 103, 0}, {21, 52, 0},  {24, 86, 0}, {32, 93, 0},
    {6, 46, 0},  {28, 107, 0}, {67, 110, 0}, {73, 127, 0}, {80, 68, 0}, {85, 94, 0},
};
enum { SOUNDS = COUNT(sounds), CHORD_SOUNDS = 7 };

static const struct Instrument basses[] = {PIANO, {47, 127, 2}, {51, 127, 1}, {62, 127, 1}};

/* Draw from the instruments left after the preceding voices have chosen. */
static struct Instrument draw(const struct Band *band, int voice,
                              const struct Instrument *palette, int count)
{
    int left[SOUNDS], choices = 0;
    for (int i = 0; i < count; i++) {
        int used = 0;
        for (int j = 0; j < voice; j++)
            used |= palette[i].program == band->instruments[j].program;
        if (!used) left[choices++] = i;
    }
    return palette[left[roll(choices)]];
}

struct Band draw_band(void)
{
    struct Band band;
    band.instruments[MELODY] = sounds[roll(SOUNDS)];
    band.instruments[SECOND] = draw(&band, SECOND, sounds, SOUNDS);
    band.instruments[CHORDS] = draw(&band, CHORDS, sounds, CHORD_SOUNDS);
    band.instruments[BASS] = draw(&band, BASS, basses, COUNT(basses));
    return band;
}
