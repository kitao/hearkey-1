/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Plays a list of timed notes. All times are milliseconds from the start of the list.
 */
#ifndef HEARKEY_PLAYER_H
#define HEARKEY_PLAYER_H

#include <stdint.h>

/* Stop whatever sounds and begin an empty list that starts now. */
void player_start(uint32_t now);

void player_add(int track, int pitch, int start, int end);

/* Silence after the last note. */
void player_rest(int time);

/* End a rest early, retaining the time already spent in it. */
void player_shorten_rest(int duration);

/* Let the time pass, and then start and stop the notes that are due. */
void player_advance(uint32_t now);
void player_play(void);

void player_stop(void);

/* The time since the start of the list, and whether it is over. */
int player_time(void);
int player_is_done(void);

#endif
