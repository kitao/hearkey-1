/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "band.h"

#include "dice.h"

#define COUNT(list) ((int)(sizeof(list) / sizeof *(list)))

const struct Instrument PIANO = {0, 100, 0};

/* The first seven programs also play chords. Keep the same draw order
 * across builds. Both levels precede the arranger's foreground/backing mix. */
#if defined(HEARKEY_SHORT_COURSE) && !defined(FM1_OPEN_WEB)
#define VOICE(program, original, panel) {program, panel, 0}
#else
#define VOICE(program, original, panel) {program, original, 0}
#endif
static const struct Instrument sounds[] = {
    PIANO,             VOICE(8, 77, 75),    VOICE(12, 75, 68),   VOICE(16, 103, 103),
    VOICE(21, 52, 51), VOICE(24, 86, 82),   VOICE(32, 93, 98),
    VOICE(6, 46, 49),  VOICE(28, 107, 106), VOICE(67, 110, 111), VOICE(73, 127, 123),
    VOICE(80, 68, 72), VOICE(85, 94, 94),
};
#undef VOICE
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
