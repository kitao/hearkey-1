/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "check.h"
#include "audio_output.c"

static unsigned target_level;
static int usb, bluetooth, cue;
static int32_t output[FM1_BLOCK_WORDS];

unsigned fm1_engine_output_level(void) { return target_level; }
void cue_mix(int32_t *pcm) { pcm[0] += cue; }

int fm1_usb_audio_read(int32_t *pcm, unsigned frames, uint16_t gains[2])
{
    gains[0] = 128;
    gains[1] = 64;
    pcm[0] = pcm[1] = 1 << 22;
    return usb > 0 ? (int)frames : usb;
}

int fm1_bluetooth_audio_read(int16_t *pcm, unsigned frames)
{
    pcm[0] = 16384;
    pcm[1] = -16384;
    return bluetooth ? (int)frames : 0;
}

int fm1_usb_audio_write(const int32_t *pcm, unsigned frames)
{
    CHECK(pcm == output, "recording does not follow the final mix");
    return (int)frames;
}

static void mix(int sample)
{
    output[0] = sample;
    output[1] = -sample;
    fm1_output_mix(output);
}

int main(void)
{
    fm1_output_reset();
    int previous = 0;
    for (target_level = 0; target_level <= 127; target_level++) {
        cue = 1 << 22;
        mix(0);
        int level = output[0];
        CHECK(target_level ? level > previous : !level, "MASTER %u", target_level);
#ifdef HEARKEY_SHORT_COURSE
        CHECK(!previous || level * 16 <= previous * 17, "jump at %u", target_level);
        if (target_level == 59) CHECK(level > 225000 && level < 232000, "quiet range");
#else
        CHECK(level == (int)target_level * 32768, "legacy response");
#endif
        previous = level;
        cue = 0;
        usb = 1;
        mix(0);
        /* The original 7-bit mixer rounds each channel down to a whole step. */
        int half = GAIN_BITS == 7 ? (int)(target_level / 2) * 32768 : level / 2;
        CHECK(output[0] == level && output[1] == half, "USB at %u", target_level);
        usb = 0;
        bluetooth = 1;
        mix(0);
        CHECK(output[0] == level && output[1] == -level, "Bluetooth at %u", target_level);
        bluetooth = 0;
    }
    CHECK(previous == 127 * 32768, "maximum changed");
    bluetooth = 1;
    mix(8388607);
    CHECK(output[0] == 8388607 && output[1] == -8388608, "clipping");
    bluetooth = 0;
    usb = -2;
    mix(8388607);
    CHECK(!output[0] && !output[1], "USB reset");
    fm1_output_reset();
    usb = 0;
    mix(1000000);
    CHECK(master_level == 8 && output[0] > 0 && output[0] < 100000, "start ramp");
    return report("output");
}
