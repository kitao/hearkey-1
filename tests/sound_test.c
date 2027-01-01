/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Check patch edits without synthesizing audio. A DX7 operator occupies
 * 21 bytes, from operator 6 down to operator 1. */
#include <string.h>

#include "check.h"
#include "hearkey/sound.c"

static void check_attack(int algorithm, int rate, int level, int output, int change)
{
    uint8_t patch[156], expected[156];
    memset(patch, 50, sizeof patch);
    patch[134] = algorithm - 1;
    for (int i = 0; i < 6; i++) {
        patch[i * 21] = rate;
        patch[i * 21 + 4] = level;
        patch[i * 21 + 16] = output;
    }
    memcpy(expected, patch, sizeof patch);
    if (change) {
        expected[21] = expected[63] = expected[105] = 70;
        expected[25] = expected[67] = expected[109] = 99;
    }
    shape_attack(patch);
    CHECK(!memcmp(patch, expected, sizeof patch),
          "algorithm %d, rate %d, peak %d, output %d", algorithm, rate, level, output);
}

#ifdef HEARKEY_SHORT_COURSE
/* Only the carrier envelopes and gains of the calibrated voices may
 * change. In particular the keyboard and guide use the original piano. */
static void check_carriers(void)
{
    static const unsigned carriers[128] = {
        [12] = 0x2a, [24] = 0x2a, [47] = 0x20, [51] = 0x0a,
        [62] = 0x24, [73] = 0x0a, [85] = 0x28,
    };
    for (int program = 0; program < 128; program++) {
        uint8_t patch[156];
        memset(patch, 50, sizeof patch);
        balance_carriers(patch, program);
        unsigned changed = 0;
        for (int i = 0; i < 156; i++) {
            if (patch[i] == 50) continue;
            int field = i % 21;
            CHECK(i < 126 && (field <= 2 || field == 5 || field == 15 || field == 16),
                  "voice %d changed field %d", program, i);
            CHECK(patch[i] <= (field == 15 ? 7 : 99), "invalid parameter in voice %d", program);
            changed |= 1U << (i / 21);
        }
        CHECK(changed == carriers[program], "unexpected operators on voice %d", program);
    }
}
#endif

int main(void)
{
#ifdef HEARKEY_SHORT_COURSE
    check_carriers();
#endif
    for (int i = 1; i <= 32; i++) {
        check_attack(i, 56, 94, 99, i == 5 || i == 6);
        check_attack(i, 69, 90, 95, i == 5 || i == 6);
        check_attack(i, 70, 94, 99, 0);
        check_attack(i, 34, 51, 89, 0);
        check_attack(i, 54, 99, 0, 0);
    }
    return report("sound");
}
