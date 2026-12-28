/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#ifndef HEARKEY_CASES_H
#define HEARKEY_CASES_H

#include <stdlib.h>
#include <string.h>

/* The dice of the program and those that show every result once. */
#define roll random_roll
#include "hearkey/dice.c"
#undef roll

enum { MAX_ROLLS = 128 };

static struct {
    int is_on, rolls;
    int results[MAX_ROLLS], sides[MAX_ROLLS];
    double chance; /* Of this case. */
} every;

static void first_case(void)
{
    memset(&every, 0, sizeof every);
    every.is_on = 1;
    every.chance = 1;
}

/* Zero when all cases have been shown. */
static int next_case(void)
{
    int last = every.rolls - 1;
    while (last >= 0 && every.results[last] + 1 == every.sides[last]) every.sides[last--] = 0;
    every.rolls = 0;
    every.chance = 1;
    if (last < 0) return every.is_on = 0;
    every.results[last]++;
    return 1;
}

int roll(int sides)
{
    if (!every.is_on) return random_roll(sides);
    int i = every.rolls++;
    if (i >= MAX_ROLLS || sides < 1) abort();
    if (!every.sides[i]) {
        every.sides[i] = sides;
        every.results[i] = 0;
    }
    every.chance /= sides;
    return every.results[i];
}

#endif
