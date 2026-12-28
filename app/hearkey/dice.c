/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "dice.h"

static uint32_t state = 1;

/* The finalizer of MurmurHash3. It makes neighboring pages unlike each other. */
static uint32_t scramble(uint32_t value)
{
    value = (value ^ value >> 16) * 0x85ebca6bU;
    value = (value ^ value >> 13) * 0xc2b2ae35U;
    return value ^ value >> 16;
}

void dice_start(uint32_t seed, uint32_t page)
{
    state = scramble(scramble(seed) + page);
    if (!state) state = 1; /* Xorshift never leaves zero. */
}

int roll(int sides)
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return (int)((uint64_t)(state * 0x9e3779b1U) * (unsigned)sides >> 32);
}

int roll_between(int lowest, int highest)
{
    return lowest + roll(highest - lowest + 1);
}

void shuffle(uint8_t *list, int count)
{
    for (int i = 0; i < count; i++) {
        int other = roll(i + 1);
        list[i] = i;
        list[i] = list[other];
        list[other] = i;
    }
}

uint32_t next_seed(uint32_t seed)
{
    return seed * 1664525U + 1013904223U;
}
