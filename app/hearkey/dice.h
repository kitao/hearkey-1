/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Repeatable chance. The same page of the same seed always gives the same numbers.
 */
#ifndef HEARKEY_DICE_H
#define HEARKEY_DICE_H

#include <stdint.h>

void dice_start(uint32_t seed, uint32_t page);

/* A number from 0 to sides - 1. */
int roll(int sides);
int roll_between(int lowest, int highest);

/* Fill a list with the numbers from 0 to count - 1 in any order. */
void shuffle(uint8_t *list, int count);

/* The seed of the next attempt. */
uint32_t next_seed(uint32_t seed);

#endif
