/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "audio_output.h"
#include "fm1_engine_control.h"
#include "fm1_audio_io.h"
#include "hearkey/cues.h"

static unsigned master_level;

/* Keep the panel's 128 positions, but give quiet practice room on the dial.
 * Interpolate between doublings every 16 steps. Carry the fraction all
 * the way to the sample, including the first steps above silence. */
#if defined(HEARKEY_SHORT_COURSE) && !defined(FM1_OPEN_WEB)
enum { GAIN_BITS = 20 };
static inline __attribute__((always_inline)) unsigned master_gain(unsigned level)
{
    if (!level) return 0;
    unsigned step = level + 1;
    return (127U * (16U + step % 16U)) << (1U + step / 16U);
}
#else
enum { GAIN_BITS = 7 };
static inline __attribute__((always_inline)) unsigned master_gain(unsigned level) { return level; }
#endif
static int32_t usb_pcm[FM1_BLOCK_WORDS] __attribute__((aligned(32)));
static int16_t bluetooth_pcm[FM1_BLOCK_WORDS] __attribute__((aligned(32)));

void fm1_output_reset(void) { master_level = 0; }
static inline __attribute__((always_inline)) int32_t limit(int64_t value)
{
    /* Bias signed 24-bit PCM into [0, 2^24). Unsigned arithmetic also
     * defines the check at the int64 limits, without two wide compares. */
    if (((uint64_t)value + 8388608U) >> 24)
        return value < 0 ? -8388608 : 8388607;
    return (int32_t)value;
}
FM1_AUDIO_CODE void fm1_output_mix(int32_t *output)
{
    if (!output) return;
#ifdef HEARKEY_SHORT_COURSE
    /* The quietest solo patches already use MIDI volume 127. Give the
     * Q23 instruments 3.5 dB before adding cues and applying MASTER. */
    for (unsigned i = 0; i < FM1_BLOCK_WORDS; ++i) output[i] += output[i] / 2;
#endif
    cue_mix(output);
    unsigned target = fm1_engine_output_level();
    if (target > 127U) target = 127U;
    int delta = (int)target - (int)master_level;
    master_level = (unsigned)((int)master_level + (delta > 8 ? 8 : delta < -8 ? -8 : delta));
    unsigned output_gain = master_gain(master_level);

    uint16_t usb_gain[2] = {0, 0};
    int usb_frames = fm1_usb_audio_read(usb_pcm, FM1_BLOCK_FRAMES, usb_gain);
    unsigned left = ((unsigned)usb_gain[0] * output_gain) >> 7;
    unsigned right = ((unsigned)usb_gain[1] * output_gain) >> 7;
    /* Accumulate USB before clipping, then add Bluetooth.
     * Discard the block if the USB stream resets. */
    for (unsigned i = 0; i < FM1_BLOCK_WORDS; ++i) {
        int64_t value = ((int64_t)output[i] * output_gain) >> GAIN_BITS;
        if (usb_frames == FM1_BLOCK_FRAMES)
            value += ((int64_t)usb_pcm[i] * ((i & 1U) ? right : left)) >> GAIN_BITS;
        output[i] = usb_frames == -2 ? 0 : limit(value);
    }
    if (fm1_bluetooth_audio_read(bluetooth_pcm, FM1_BLOCK_FRAMES) == FM1_BLOCK_FRAMES) {
        /* Bring 16-bit Bluetooth up to the same 24-bit scale. */
        for (unsigned i = 0; i < FM1_BLOCK_WORDS; ++i) {
            int32_t sample = (int32_t)bluetooth_pcm[i] * 256;
            int32_t value = output[i] + (int32_t)(((int64_t)sample * output_gain) >> GAIN_BITS);
            output[i] = value > 8388607 ? 8388607 : value < -8388608 ? -8388608 : value;
        }
    }
    (void)fm1_usb_audio_write(output, FM1_BLOCK_FRAMES);
}
