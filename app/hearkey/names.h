/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Writes the names of keys and notes.
 */
#ifndef HEARKEY_NAMES_H
#define HEARKEY_NAMES_H

#include "canvas.h"
#include "question.h"

enum { MAX_NAMES_LENGTH = MAX_NOTES * sizeof "Sol#" };

/* Letter name of a scale step in the current key. */
void append_degree(char *text, struct Key key, int step);

/* Append "F#". */
void append_tonic(char *text, struct Key key);

/* Append "F#", or "F# minor". */
void append_key(char *text, struct Key key);

/* Movable Do. A minor scale starts on La. */
const char *syllable(int step, int is_minor);

/* Name the first notes of the answer: Do Re Mi for a short line in one key, letters otherwise.
 * The notes of a chord stand together. */
void write_names(char text[MAX_NAMES_LENGTH], const struct Question *question, int count);

#endif
