/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Reads the pitches of the short sounds and measures when they begin, how loud they are,
 * when they end and what interrupts them.
 */
#include <math.h>
#include "check.h"
#include "hearkey/cues.c"
#include "rules.h"

enum { SECOND_OF_BLOCKS = FM1_SAMPLE_RATE / FM1_BLOCK_FRAMES, FULL_SCALE = 1 << 23, C = 60 };

/* Milliseconds from the request, the highest sample, and a sum that stands for the sound. */
struct Shape {
    int begin, end, peak;
    int64_t sum;
    double energy;
};

static struct Shape listen(int blocks)
{
    struct Shape shape = {-1, -1, 0, 0};
    for (int i = 0; i < blocks * (int)FM1_BLOCK_FRAMES; i++) {
        static int32_t block[2 * FM1_BLOCK_FRAMES];
        int frame = i % FM1_BLOCK_FRAMES;
        if (!frame) {
            for (unsigned j = 0; j < 2 * FM1_BLOCK_FRAMES; j++) block[j] = 0;
            cue_mix(block);
        }
        int level = distance(block[2 * frame], 0), time = 1000LL * i / FM1_SAMPLE_RATE;
        shape.sum += (int64_t)level * (i + 1) % 1000003;
        shape.energy += (double)level * level;
        if (level > shape.peak) shape.peak = level;
        if (level && shape.begin < 0) shape.begin = time;
        if (level) shape.end = time;
    }
    return shape;
}

static void become_silent(void)
{
    cue_start(NO_CUE);
    CHECK(!listen(1).peak, "NO_CUE does not bring silence");
}

static struct Shape sound(enum Cue cue)
{
    become_silent();
    cue_start(cue);
    return listen(2 * SECOND_OF_BLOCKS);
}

static void test_shapes(void)
{
    enum { WRONG_NOTE_ALONE = 300 };
    cue_set_key(key_on(C, 0));
    for (enum Cue cue = CORRECT_CUE; cue < CUES; cue++) {
        struct Shape shape = sound(cue);
        CHECK(shape.peak > FULL_SCALE / 20, "cue %d is too soft: %d", cue, shape.peak);
        CHECK(shape.peak < FULL_SCALE * 3 / 4, "cue %d is too loud: %d", cue, shape.peak);
    }
    CHECK(sound(CORRECT_CUE).end < AFTER_RIGHT_KEY, "the chime reaches into the next example");
    CHECK(sound(WRONG_CUE).begin > WRONG_NOTE_ALONE, "the buzzer covers the wrong note");
    CHECK(sound(WRONG_CUE).end < AFTER_WRONG_KEY, "the buzzer reaches into the answer");
}

/* The bells of the chime are a third and the tonic below it, in the key of the music. */
static void test_chime(void)
{
    const struct Tone *tones = jingles[CORRECT_CUE].tones;
    CHECK(tones[0].origin == THIRD && tones[2].origin == TONIC, "the chime ends off the tonic");
    CHECK(tones[0].start < tones[2].start, "the bells sound together");
    for (int i = 0; i < 2 * OCTAVE; i++) {
        struct Key key = key_on(C + i % OCTAVE, i / OCTAVE);
        cue_set_key(key);
        CHECK(pitch_class(origins[TONIC] - key.tonic) == 0, "the chime ignores key %d", i);
        CHECK(origins[THIRD] - origins[TONIC] == (key.is_minor ? MINOR_THIRD : MAJOR_THIRD),
              "the chime of key %d has another third", i);
        CHECK(origins[TONIC] > HIGHEST_KEY, "the chime of key %d lies among the keys", i);
        struct Shape chime = sound(CORRECT_CUE);
        CHECK(chime.end < CHIME_TIME && chime.peak < FULL_SCALE * 3 / 4,
              "chime in key %d ends at %d ms, peak %d", i, chime.end, chime.peak);
    }
    cue_set_key(key_on(C, 0));
    int64_t major = sound(CORRECT_CUE).sum;
    cue_set_key(key_on(C, 1));
    CHECK(sound(CORRECT_CUE).sum != major, "the chime sounds alike in every key");
}

static int resolved_pitch(struct Tone tone)
{
    return origins[tone.origin] + tone.pitch;
}

/* The pitch classes above the lowest note, from the given tone on. */
static unsigned chord_of(enum Cue cue, int first)
{
    const struct Tone *tones = jingles[cue].tones;
    int lowest = resolved_pitch(tones[first]);
    unsigned chord = 0;
    for (int i = first; i < MAX_TONES && tones[i].length; i++)
        if (resolved_pitch(tones[i]) < lowest) lowest = resolved_pitch(tones[i]);
    for (int i = first; i < MAX_TONES && tones[i].length; i++)
        chord |= 1U << pitch_class(resolved_pitch(tones[i]) - lowest);
    return chord;
}

static void test_endings(void)
{
    enum { AFTER_CALL = 2 };
    const struct Tone *call = jingles[COMPLETE_CUE].tones, *fall = jingles[FAILED_CUE].tones;
    CHECK(call[0].pitch < call[1].pitch && call[1].pitch < call[2].pitch, "the call falls");
    struct Shape failed = sound(FAILED_CUE);
    double reference = failed.energy / (failed.end - failed.begin);
    for (int i = 0; i < 2 * OCTAVE; i++) {
        struct Key key = key_on(C + i % OCTAVE, i / OCTAVE);
        cue_set_key(key);
        unsigned triad = 1U | 1U << key_third(key) | 1U << PERFECT_FIFTH;
        CHECK(chord_of(COMPLETE_CUE, AFTER_CALL) == triad &&
              !pitch_class(resolved_pitch(call[AFTER_CALL]) - key.tonic),
              "the last chord misses the tonic triad in key %d", i);
        struct Shape shape = sound(COMPLETE_CUE);
        double power = shape.energy / (shape.end - shape.begin);
        double difference = 10 * log10(power / reference);
        CHECK(fabs(difference) < 1.5, "key %d differs from failure by %.2f dB", i, difference);
        CHECK(shape.peak > FULL_SCALE / 20 && shape.peak < FULL_SCALE * 3 / 4,
              "ending level in key %d", i);
    }
    CHECK(fall[0].pitch > fall[1].pitch && fall[1].pitch > fall[2].pitch, "the failure rises");
    CHECK(chord_of(FAILED_CUE, 0) == (1U | 1U << MINOR_THIRD | 1U << PERFECT_FIFTH),
          "a failed lesson does not end in minor");
}

/* Two pulses, one after the other, both below the keyboard. */
static void test_pulses(void)
{
    const struct Tone *pulses = jingles[WRONG_CUE].tones;
    CHECK(pulses[0].length && pulses[1].length && !pulses[2].length, "there are not two pulses");
    CHECK(pulses[0].start + pulses[0].length < pulses[1].start, "the pulses run together");
    CHECK(pulses[0].pitch < LOWEST_KEY && pulses[1].pitch < LOWEST_KEY, "the pulses are high");
}

#if defined(HEARKEY_SHORT_COURSE) && !defined(FM1_OPEN_WEB)
/* Compare individual strokes. A long quiet tail must not excuse a loud
 * attack, and the second stroke must not vanish behind the first. */
static void check_strokes(enum Cue cue, int count, double low, double high)
{
    const struct Tone *tones = jingles[cue].tones;
    double power[MAX_TONES] = {0};
    cue_start(cue);
    for (unsigned at = 0; at < FRAMES(650); at += FM1_BLOCK_FRAMES) {
        int32_t block[FM1_BLOCK_WORDS] = {0};
        cue_mix(block);
        for (unsigned i = 0; i < FM1_BLOCK_FRAMES; i++) {
            double sample = block[2 * i] / (double)FULL_SCALE;
            for (int j = 0; j < count; j++) {
                unsigned onset = FRAMES(tones[cue == CORRECT_CUE ? 2 * j : j].start);
                if (at + i - onset < FRAMES(80)) power[j] += sample * sample;
            }
        }
    }
    for (int j = 0; j < count; j++) {
        double db = 10 * log10(power[j] / FRAMES(80));
        CHECK(db >= low && db <= high, "cue %d stroke %d at %.2f dBFS", cue, j, db);
    }
}

static void test_feedback_levels(void)
{
    for (int i = 0; i < 2 * OCTAVE; i++) {
        cue_set_key(key_on(C + i % OCTAVE, i / OCTAVE));
        check_strokes(CORRECT_CUE, 2, -25, -19);
        check_strokes(COMPLETE_CUE, 3, -21, -16);
    }
    check_strokes(WRONG_CUE, 2, -17, -15);
    check_strokes(FAILED_CUE, 3, -23, -18);
}
#endif

/* A4 swings 440 times a second. */
static void test_pitch(void)
{
    enum { A4 = 69 };
    double swings = (double)phase_step(A4) * FM1_SAMPLE_RATE / (1LL << 32);
    CHECK(swings > 439.9 && swings < 440.1, "A4 has %f Hz", swings);
}

/* Keys during the explanation lower the level without rescheduling either pulse. */
static void test_buzzer(void)
{
    enum { TENTH = 100, TOLERANCE = 10 };
    struct Shape buzz = sound(WRONG_CUE);
    become_silent();
    cue_start(WRONG_CUE);
    listen(SECOND_OF_BLOCKS / 10);
    cue_step_back();
    struct Shape first = listen(SECOND_OF_BLOCKS * 4 / 10);
    cue_step_back();
    struct Shape last = listen(SECOND_OF_BLOCKS);
    CHECK(distance(first.begin, buzz.begin - TENTH) < TOLERANCE, "the first buzz was delayed");
    CHECK(distance(last.end, buzz.end - 5 * TENTH) < TOLERANCE, "the last buzz was cut short");
}

static void test_replacement(void)
{
    become_silent();
    cue_start(COMPLETE_CUE);
    listen(SECOND_OF_BLOCKS / 5);
    cue_start(WRONG_CUE);
    int64_t replaced = listen(2 * SECOND_OF_BLOCKS).sum;
    CHECK(replaced == sound(WRONG_CUE).sum, "something is left of the old cue");
}

static void test_stepping_back(void)
{
    enum { MOMENT = SECOND_OF_BLOCKS / 20 };
#ifdef HEARKEY_SHORT_COURSE
    for (enum Cue cue = CORRECT_CUE; cue < CUES; cue++) {
        double reference = sound(cue).energy;
        cue_start(cue);
        double energy = 0;
        for (int i = 0; i < 22; i++) {
            cue_step_back();
            energy += listen(MOMENT).energy;
        }
        CHECK(energy > reference * 0.78 && energy < reference,
              "cue %d lost %.2f dB during repeated strikes", cue, 10 * log10(reference / energy));
    }
#else
    become_silent();
    cue_start(COMPLETE_CUE);
    listen(SECOND_OF_BLOCKS / 5);
    int before = listen(MOMENT).peak;
    cue_step_back();
    listen(MOMENT / 2);
    int behind = listen(MOMENT / 2).peak;
    CHECK(behind < before / 2, "the cue covers a struck key: %d after %d", behind, before);
#endif
}

int main(void)
{
    test_shapes();
    test_chime();
    test_endings();
    test_pulses();
#if defined(HEARKEY_SHORT_COURSE) && !defined(FM1_OPEN_WEB)
    test_feedback_levels();
#endif
    test_pitch();
    test_buzzer();
    test_replacement();
    test_stepping_back();
    return report("cues");
}
