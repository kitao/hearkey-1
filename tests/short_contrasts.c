/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Can somebody who always misses one side of a contrast finish a lesson?
 * Read the answer pitches, not the selection rule used by the composer.
 */
#include "check.h"
#include "hearkey/composer.h"

enum Contrast {
    REPEAT, ACCIDENTAL, LOWERED, UP_SIX, UP_SEVEN, INVERSION, DIMINISHED, FLAT_FIVE,
    SIXTH, SUS, SLASH, NINTH, ALTERED_NINE, ALTERED_FIVE, SUBSTITUTE, CHANGE
};

/* The first lesson of each subject. Test its later appearances separately. */
static const struct Probe {
    int first;
    enum Contrast sound;
    int both;
} probes[] = {
    {7,REPEAT,1}, {8,REPEAT,1}, {9,REPEAT,1}, {10,REPEAT,1},
    {33,ACCIDENTAL,1}, {36,LOWERED,1}, {40,ACCIDENTAL,1}, {45,UP_SEVEN,1},
    {49,INVERSION,1}, {51,UP_SIX,1}, {52,INVERSION,0}, {53,DIMINISHED,1},
    {54,UP_SIX,0}, {54,UP_SEVEN,0}, {60,ACCIDENTAL,1}, {70,FLAT_FIVE,1},
    {71,ACCIDENTAL,1}, {73,ACCIDENTAL,1}, {77,INVERSION,0}, {83,SIXTH,1},
    {84,UP_SIX,0}, {84,UP_SEVEN,0}, {86,ACCIDENTAL,1}, {87,ACCIDENTAL,1},
    {88,SUS,1}, {95,ACCIDENTAL,1}, {96,ACCIDENTAL,1}, {97,SLASH,1},
    {98,ACCIDENTAL,1}, {108,NINTH,1}, {111,ACCIDENTAL,0}, {120,ALTERED_NINE,1},
    {122,SUBSTITUTE,1}, {123,ACCIDENTAL,0}, {124,ALTERED_FIVE,1},
    {137,CHANGE,1}, {138,CHANGE,1}, {139,CHANGE,1}, {140,CHANGE,0}, {141,CHANGE,1},
    {142,CHANGE,1}, {143,CHANGE,1}, {144,CHANGE,1}, {145,CHANGE,1}, {147,CHANGE,1},
    {149,CHANGE,1}, {150,CHANGE,1}, {151,CHANGE,1}, {152,CHANGE,0}, {153,CHANGE,0},
    {154,CHANGE,1}, {155,CHANGE,0}, {156,CHANGE,0}, {158,CHANGE,0}, {159,CHANGE,1},
};

static int above(const struct Question *q, int bass, int distance)
{
    for (int i = bass + 1; i < q->note_count && q->notes[i].match == TOGETHER; i++)
        if (pitch_class(q->notes[i].pitch - q->notes[bass].pitch) == distance) return 1;
    return 0;
}

static int inverted(const struct Question *q)
{
    if (q->task == PLAY_BASS) {
        /* Bass only. Rule out the three progressions played on their roots. */
        const int roots[3][4] = {{0,4,5,3}, {3,4,2,5}, {5,3,0,4}};
        for (int r = 0; r < 3; r++) {
            int i = 0;
            while (i < 4 && q->notes[i].step == roots[r][i]) i++;
            if (i == 4) return 0;
        }
        return 1;
    }
    /* Root position has only thirds, fifths and sevenths above its bass. */
    int bass = 0;
    for (int i = 0; i < q->note_count; i++) {
        if (q->notes[i].match != TOGETHER) bass = q->notes[i].step;
        else if (scale_degree(q->notes[i].step - bass) % 2) return 1;
    }
    return 0;
}

static int heard(const struct Question *q, enum Contrast sound)
{
    switch (sound) {
    case REPEAT: return q->notes[0].pitch == q->notes[1].pitch;
    case CHANGE: return !is_same_key(q->key, q->last_key);
    case INVERSION: return inverted(q);
    case DIMINISHED: return above(q, 0, 3) && above(q, 0, 6);
    case FLAT_FIVE: return above(q, 0, 6);
    case SIXTH: return above(q, 0, 9);
    case SUS: return above(q, 0, 5) || above(q, 4, 5);
    case SLASH: return above(q, 0, 2) || above(q, 0, 1) || (q->key.is_minor && above(q, 0, 3));
    case NINTH: return above(q, 0, 2);
    case ALTERED_NINE: return above(q, 0, 1) || above(q, 0, 3);
    case ALTERED_FIVE: return above(q, 0, 6) || above(q, 0, 8);
    case SUBSTITUTE: return pitch_class(q->notes[4].pitch - q->notes[0].pitch) == 11;
    default: break;
    }
    for (int i = 0; i < q->note_count; i++) {
        int p = pitch_class(q->notes[i].pitch - q->key.tonic);
        if (sound == ACCIDENTAL && !is_in_scale(p, key_scale(q->key))) return 1;
        if (sound == UP_SIX && q->key.is_minor && p == 9) return 1;
        if (sound == UP_SEVEN && q->key.is_minor && p == 11) return 1;
        if (sound == LOWERED && (p == 1 || p == 8)) return 1;
    }
    return 0;
}

static void omit(int n, int subject, enum Contrast sound, int side, uint32_t seed)
{
    struct Attempt a = attempt_start(n, seed);
    while (!is_finished(&a) && !is_failed(&a)) {
        struct Question q;
        compose(&q, &a);
        attempt_hear(&a, q.key);
        if (subject_in(&lessons[n], slot_due(&a)) == &subjects[subject] && heard(&q, sound) == side) {
            int pitch = 60;
            for (; pitch < 72; pitch++) {
                struct Answer guess = {0};
                if (judge(&guess, &q, pitch, 0) == WRONG_NOTE) break;
            }
            CHECK(pitch < 72, "lesson %d has no wrong key", n);
            remember_comparison(&a, &q, pitch);
            attempt_miss(&a, q.key);
        } else {
            for (int i = 0; i < q.note_count; i++)
                CHECK(judge(&a.answer, &q, key_to_show(&q, i, 0), 0) == RIGHT,
                      "lesson %d rejects key %d", n, i);
            attempt_pass(&a, q.last_key);
        }
    }
    CHECK(is_failed(&a), "passed lesson %d omitting subject %d sound %d side %d seed %u",
          n, subject, sound, side, seed);
}

int main(void)
{
    for (unsigned i = 0; i < sizeof probes / sizeof probes[0]; i++) {
        const struct Probe *p = &probes[i];
        int subject = lessons[p->first].subjects[0];
        for (int n = p->first; n <= LESSONS; n++) {
            if (lessons[n].kind != STUDY && lessons[n].kind != SOLO) continue;
            for (int j = 0; j < subject_count(&lessons[n]); j++) {
                if (lessons[n].subjects[j] != subject) continue;
                for (int side = 1; side >= 1 - p->both; side--)
                    for (uint32_t seed = 1; seed <= 32; seed++)
                        omit(n, subject, p->sound, side, seed * 1327217885u);
            }
        }
    }
    return report("contrast omissions");
}
