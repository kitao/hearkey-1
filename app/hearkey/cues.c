/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "cues.h"

#include <stddef.h>

/* The interrupt may run while the flash memory is busy, so it cannot call functions that
 * lie there. */
#define INTERRUPT static inline __attribute__((always_inline))

#define FRAMES(ms) (FM1_SAMPLE_RATE * (ms) / 1000)

enum {
    ATTACK = FRAMES(3),
    RELEASE = FRAMES(8),
    FULL = 256,
#ifdef HEARKEY_SHORT_COURSE
    BELL_START = 38,
#ifdef FM1_OPEN_WEB
    BELL_LEVEL = 626,
    CALL_LEVEL = 738,
    CHORD_LEVEL = 608,
    FALL_LEVEL = 1016,
#else
    /* Balance the brief attacks as well as the tails on the FM-1. */
    BELL_LEVEL = 320,
    CALL_LEVEL = 330,
    CHORD_LEVEL = 272,
    FALL_LEVEL = 454,
#endif
    QUIET = 228, /* A new strike can lower a verdict by at most 1 dB. */
#else
    BELL_START = 12,
    BELL_LEVEL = 290,
    CALL_LEVEL = 750,
    CHORD_LEVEL = 616,
    FALL_LEVEL = 1000,
    QUIET = 88,
#endif
#if defined(HEARKEY_SHORT_COURSE) && !defined(FM1_OPEN_WEB)
    /* The piano is louder under the first stroke than under the second. */
    SECOND_LEVEL = 288,
    METAL_DIVISOR = 4,
#else
    SECOND_LEVEL = BELL_LEVEL,
    METAL_DIVISOR = 2,
#endif
    SECOND_BELL = BELL_START + 116,
    QUIET_TIME = FRAMES(60),
    ROOM_TAIL = FRAMES(75),
    ROOM_SIZE = 1024,
    MAX_TONES = 6,
    LOWEST_CHIME = 82, /* Stays above the keyboard. */
    METAL = 18         /* The hard sound of a stroke lies this far above its note. */
};

/* The loudness of the overtones, beginning with the fundamental. */
enum Timbre { PURE, BELL, BRASS, BUZZ, TIMBRES };
enum { OVERTONES = 8 };
static const uint8_t timbres[TIMBRES][OVERTONES] FM1_AUDIO_DATA = {
    [PURE] = {64},
    [BELL] = {64, 24},
    [BRASS] = {64, 16, 8},
    [BUZZ] = {48, 48, 64, 64, 48, 32, 0, 16}
};

/* Pitches count from here. The key of the music moves its tonic and third. */
enum Origin { ZERO, TONIC, THIRD, ROOT, ROOT_THIRD, ORIGINS };

/* A tone rings out or is held at full strength until its end. */
struct Tone {
    uint16_t start, length; /* Milliseconds. */
    uint16_t loudness;
    uint8_t origin, pitch, timbre, is_held;
};

struct Jingle {
    uint8_t has_room;
    struct Tone tones[MAX_TONES];
};

static const struct Jingle jingles[CUES] FM1_AUDIO_DATA = {
    /* A bright stroke and a rounder one below it. */
    [CORRECT_CUE] = {1, {
        {BELL_START, 92, BELL_LEVEL, THIRD, 0, BELL},
        {BELL_START, 35, BELL_LEVEL / METAL_DIVISOR, THIRD, METAL, PURE},
        {SECOND_BELL, 116, SECOND_LEVEL, TONIC, 0, BELL},
        {SECOND_BELL, 35, SECOND_LEVEL / METAL_DIVISOR, TONIC, METAL, PURE}
    }},
    /* Two low pulses, after the wrong note has been heard. */
    [WRONG_CUE] = {0, {
        {350, 132, 225, ZERO, 47, BUZZ, 1},
        {518, 132, 225, ZERO, 47, BUZZ, 1}
    }},
    /* The dominant and the leading tone rise into the last key of the lesson. */
    [COMPLETE_CUE] = {1, {
        {12, 78, CALL_LEVEL, ROOT, PERFECT_FIFTH, BRASS, 1},
        {90, 78, CALL_LEVEL, ROOT, MAJOR_SEVENTH, BRASS, 1},
        {168, 700, CHORD_LEVEL, ROOT, OCTAVE, BRASS},
        {168, 700, CHORD_LEVEL / 2, ROOT, 0, PURE},
        {168, 700, CHORD_LEVEL / 2, ROOT_THIRD, 0, PURE},
        {168, 700, CHORD_LEVEL / 4, ROOT, PERFECT_FIFTH, PURE}
    }},
    /* A chord of D minor falls to its lowest note. */
    [FAILED_CUE] = {0, {
        {55, 105, FALL_LEVEL, ZERO, 69, BRASS},
        {160, 105, FALL_LEVEL, ZERO, 65, BRASS},
        {265, 210, FALL_LEVEL, ZERO, 62, BRASS}
    }}
};

/* Written by the control loop and consumed by the audio interrupt. */
static volatile uint8_t has_request, requested, must_step_back;
static volatile uint8_t origins[ORIGINS];

/* The jingle that sounds, and its tones in frames. */
static const struct Jingle *jingle;
static struct {
    unsigned start, length;
    uint32_t phase_step;
} strokes[MAX_TONES];
static unsigned position, end;

static int gain;
static unsigned quiet_frames;

/* The echoes of a small room. */
static int16_t room[ROOM_SIZE];
static int32_t room_return;

void cue_start(enum Cue cue)
{
    requested = cue;
    has_request = 1;
}

void cue_set_key(struct Key key)
{
    origins[ROOT] = within_octave(key.tonic, 60);
    origins[ROOT_THIRD] = origins[ROOT] + key_third(key);
    origins[TONIC] = within_octave(key.tonic, LOWEST_CHIME);
    origins[THIRD] = origins[TONIC] + key_third(key);
}

void cue_step_back(void)
{
    must_step_back = 1;
}

/* The top octave of MIDI pitches as steps of a 32-bit phase. */
INTERRUPT uint32_t phase_step(int pitch)
{
    static const uint32_t top_octave[OCTAVE] FM1_AUDIO_DATA = {
        815363807, 863847862, 915214929, 969636441, 1027294024, 1088380105,
        1153098554, 1221665363, 1294309365, 1371273005, 1452813141, 1539201906
    };
    return top_octave[pitch % OCTAVE] >> (10 - pitch / OCTAVE);
}

/* A parabola for each half of a sine. */
INTERRUPT int32_t wave(uint32_t phase)
{
    int32_t x = (int32_t)(phase >> 16) - 32768;
    return x * (32768 - (x < 0 ? -x : x)) >> 16;
}

INTERRUPT int32_t color(uint32_t phase, enum Timbre timbre)
{
    int32_t sum = 0;
    for (unsigned i = 0; i < OVERTONES; i++)
        if (timbres[timbre][i]) sum += wave(phase * (i + 1)) * timbres[timbre][i];
    return sum >> 6;
}

INTERRUPT int32_t envelope(const struct Tone *tone, unsigned age, unsigned length)
{
    int32_t rise = age < ATTACK ? age * FULL / ATTACK : FULL;
    int32_t rest = length - age;
    if (tone->is_held) return rest < RELEASE ? rest * FULL / RELEASE : rise;
    int32_t ring = rest * FULL / (int32_t)length;
#if defined(HEARKEY_SHORT_COURSE) && !defined(FM1_OPEN_WEB)
    /* Keep the body audible without bringing back the sharp attack. */
    if (tone->timbre == BELL) return rise * ring >> 8;
#endif
    return rise * ring * ring >> 16;
}

INTERRUPT int32_t mix_tones(void)
{
    int32_t sum = 0;
    for (int i = 0; i < MAX_TONES; i++) {
        const struct Tone *tone = &jingle->tones[i];
        unsigned age = position - strokes[i].start, length = strokes[i].length;
        if (age >= length) continue;
        int32_t sample = color(age * strokes[i].phase_step, tone->timbre);
        sum += (sample * envelope(tone, age, length) >> 8) * tone->loudness;
    }
    return sum;
}

INTERRUPT int32_t echo(unsigned delay)
{
    return position < delay ? 0 : room[(position - delay) % ROOM_SIZE];
}

INTERRUPT int32_t add_echoes(int32_t sample)
{
    int32_t echoes = echo(353) * 104 + echo(661) * 128 + echo(991) * 160;
    room_return += (echoes - room_return) / 2;
    sample += room_return;
    room[position % ROOM_SIZE] = sample >> 10;
    return sample;
}

INTERRUPT int32_t next_gain(void)
{
    int target = quiet_frames ? QUIET : FULL;
    if (quiet_frames) quiet_frames--;
    gain += (gain < target) - (gain > target);
    return gain;
}

/* A new cue starts in front, also when a key has set it off. */
INTERRUPT void begin(void)
{
    position = quiet_frames = end = 0;
    gain = FULL;
    room_return = 0;
    for (int i = 0; i < MAX_TONES; i++) {
        const struct Tone *tone = &jingle->tones[i];
        strokes[i].start = FRAMES(tone->start);
        strokes[i].length = FRAMES(tone->length);
        strokes[i].phase_step = phase_step(origins[tone->origin] + tone->pitch);
        unsigned over = strokes[i].start + strokes[i].length;
        if (over > end) end = over;
    }
    if (jingle->has_room) end += ROOM_TAIL;
}

INTERRUPT void take_requests(void)
{
    if (must_step_back) quiet_frames = QUIET_TIME;
    if (has_request) {
        jingle = requested ? &jingles[requested] : NULL;
        if (jingle) begin();
    }
    has_request = must_step_back = 0;
}

FM1_AUDIO_CODE void cue_mix(int32_t *output)
{
    take_requests();
    if (!jingle) return;
    for (unsigned i = 0; i < FM1_BLOCK_FRAMES; i++, position++) {
        int32_t sample = mix_tones();
        if (jingle->has_room) sample = add_echoes(sample);
        sample = (sample >> 8) * next_gain();
        output[2 * i] += sample;
        output[2 * i + 1] += sample;
    }
    if (position >= end) jingle = NULL;
}
