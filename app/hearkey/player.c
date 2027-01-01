/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "player.h"

#include <limits.h>

#include "sound.h"

enum {
    MAX_LEAD_IN = 13, /* Three chords and the reference. */
    MAX_TIMED_NOTES = MAX_LEAD_IN + MAX_SOUNDS + MAX_NOTES,
    LONGEST_STEP = 40
};

enum Stage { AHEAD, SOUNDING, OVER };

struct TimedNote {
    int32_t start, end;
    uint8_t track, pitch, stage;
};

static struct TimedNote notes[MAX_TIMED_NOTES];
static int note_count;
static int elapsed, length;
static uint32_t updated_at;

void player_start(uint32_t now)
{
    player_stop();
    note_count = elapsed = length = 0;
    updated_at = now;
}

void player_add(int track, int pitch, int start, int end)
{
    if (note_count == MAX_TIMED_NOTES) return;
    notes[note_count++] =
        (struct TimedNote){.start = start, .end = end, .track = track, .pitch = pitch};
    if (end > length) length = end;
}

void player_rest(int time)
{
    length += time;
}

static void stop_notes_until(int time)
{
    for (int i = 0; i < note_count; i++)
        if (notes[i].stage == SOUNDING && notes[i].end <= time) {
            sound_stop(notes[i].track, notes[i].pitch);
            notes[i].stage = OVER;
        }
}

static void start_notes_until(int time)
{
    for (int i = 0; i < note_count; i++)
        if (notes[i].stage == AHEAD && notes[i].start <= time) {
            sound_start(notes[i].track, notes[i].pitch);
            notes[i].stage = SOUNDING;
        }
}

/* When the program was held up, the music waits. Notes that were due one after the other
 * would sound at once otherwise. */
void player_advance(uint32_t now)
{
    uint32_t step = now - updated_at;
    updated_at = now;
    if (!player_is_done()) elapsed += step < LONGEST_STEP ? step : LONGEST_STEP;
}

void player_play(void)
{
    stop_notes_until(elapsed);
    start_notes_until(elapsed);
}

void player_stop(void)
{
    stop_notes_until(INT_MAX);
    note_count = 0;
    elapsed = length;
}

int player_time(void)
{
    return elapsed;
}

void player_shorten_rest(int duration)
{
    if (duration < length) length = duration;
}

int player_is_done(void)
{
    return elapsed >= length;
}
