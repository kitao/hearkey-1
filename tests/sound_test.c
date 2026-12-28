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

int main(void)
{
    for (int i = 1; i <= 32; i++) {
        check_attack(i, 56, 94, 99, i == 5 || i == 6);
        check_attack(i, 69, 90, 95, i == 5 || i == 6);
        check_attack(i, 70, 94, 99, 0);
        check_attack(i, 34, 51, 89, 0);
        check_attack(i, 54, 99, 0, 0);
    }
    return report("sound");
}
