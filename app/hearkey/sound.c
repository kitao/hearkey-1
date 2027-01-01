/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "sound.h"

#include "fm_patch.h"
#include "instrument.h"

enum { NOTE_OFF = 0x80, NOTE_ON = 0x90, CONTROL_CHANGE = 0xb0, CHANNEL_VOLUME = 7 };

static int current_programs[TRACKS];
static int octaves[TRACKS]; /* Compensate for the tuning of the bass sounds. */

static void send(int track, int status, int first, int second)
{
    uint8_t message[] = {status | groove_midi_input_channel(track), first, second};
    groove_midi_local(message, sizeof message);
}

/* DX7 algorithms 5 and 6 have three modulator / carrier pairs. A wind
 * sound can take longer to speak than the shortest note. Bring forward
 * only slow, high first peaks. Leave the color and later stages alone. */
static void shape_attack(uint8_t patch[156])
{
    enum { ALGORITHM = 134, OPERATOR_SIZE = 21, FIRST_LEVEL = 4, OUTPUT = 16 };
    int algorithm = patch[ALGORITHM] + 1;
    if (algorithm != 5 && algorithm != 6) return;
    for (int i = 1; i < 6; i += 2) {
        uint8_t *carrier = patch + i * OPERATOR_SIZE;
        if (!carrier[OUTPUT] || carrier[FIRST_LEVEL] < 90 || carrier[0] >= 70) continue;
        carrier[0] = 70;
        carrier[FIRST_LEVEL] = 99;
    }
}

#if defined(HEARKEY_SHORT_COURSE) && !defined(FM1_OPEN_WEB)
/* The factory stores operators 6 to 1 in that order. Shape only the
 * carriers of the selected presets. Leave their modulators, frequencies
 * and release stages alone. Nothing is written back to the factory bank. */
static void balance_carriers(uint8_t patch[156], int program)
{
    enum { STRIDE = 21, ATTACK = 0, DECAY = 1, FADE = 2, SECOND_LEVEL = 5,
           SENSITIVITY = 15, OUTPUT = 16 };
    uint8_t *op1 = patch + 5 * STRIDE, *op3 = patch + 3 * STRIDE;
    uint8_t *op4 = patch + 2 * STRIDE, *op5 = patch + STRIDE;
    switch (program) {
    case 12: /* Piano 4 */
        op1[ATTACK] = op3[ATTACK] = op5[ATTACK] = 64;
        break;
    case 24: /* Piano 7 disappears too quickly after the strike. */
        op1[ATTACK] = op3[ATTACK] = op5[ATTACK] = 60;
        op1[DECAY] = 22;
        op1[SECOND_LEVEL] = 97;
        break;
    case 73: /* Woodwind 3 */
        op3[ATTACK] = op5[ATTACK] = 85;
        break;
    case 85: /* Woodwind 6 needs a stronger onset, not a louder sustain. */
        op1[ATTACK] = op3[ATTACK] = 85;
        op1[OUTPUT] = 98;
        op3[OUTPUT] = 93;
        op1[DECAY] = op3[DECAY] = 37;
        op1[SECOND_LEVEL] = op3[SECOND_LEVEL] = 95;
        break;
    /* Bass channels are already at 127. At the fixed note velocity the
     * sensitivity controls carrier level without changing articulation. */
    case 47: /* Synth bass 4 */
        op1[SENSITIVITY] = 0;
        break;
    case 51: /* Synth bass 5 */
        op3[ATTACK] = op5[ATTACK] = 60;
        op3[FADE] = op5[FADE] = 18;
        break;
    case 62: /* Bass 8 */
        op1[SENSITIVITY] = op4[SENSITIVITY] = 1;
        break;
    }
}
#endif

static void set_program(int track, int program)
{
    uint8_t patch[156];
    if (current_programs[track] == program) return;
    groove_fm_factory(patch, program);
    shape_attack(patch);
#if defined(HEARKEY_SHORT_COURSE) && !defined(FM1_OPEN_WEB)
    balance_carriers(patch, program);
#endif
    if (!groove_fm_import(track, patch)) current_programs[track] = program;
}

/* The instrument starts with some of its tracks muted. */
static void unmute(int track)
{
    struct groove_view view = {0};
    groove_get_view(track, 0, &view);
    if (view.muted) groove_mix_toggle(track, 0);
}

void sound_init(void)
{
    for (int track = 0; track < TRACKS; track++) {
        if (groove_source_type(track) != GROOVE_DX7) groove_source_set(track, GROOVE_DX7);
        unmute(track);
        current_programs[track] = -1;
    }
    set_program(GUIDE_TRACK, PIANO.program);
    set_program(KEYBOARD_TRACK, PIANO.program);
#ifdef HEARKEY_SHORT_COURSE
    /* Leave the keys about 2.5 dB behind an isolated question. */
    send(KEYBOARD_TRACK, CONTROL_CHANGE, CHANNEL_VOLUME, 75);
#endif
}

void sound_set_instrument(int track, struct Instrument instrument)
{
    set_program(track, instrument.program);
    send(track, CONTROL_CHANGE, CHANNEL_VOLUME, instrument.level);
    octaves[track] = instrument.octave;
}

void sound_set_band(const struct Band *band)
{
    for (int voice = 0; voice < VOICES; voice++)
        sound_set_instrument(voice, band->instruments[voice]);
}

/* All notes are struck alike. The level of its voice makes a note loud or soft and leaves its
 * color as it is. */
void sound_start(int track, int pitch)
{
    enum { STRENGTH = 99 };
    send(track, NOTE_ON, pitch + OCTAVE * octaves[track], STRENGTH);
}

void sound_stop(int track, int pitch)
{
    send(track, NOTE_OFF, pitch + OCTAVE * octaves[track], 0);
}
