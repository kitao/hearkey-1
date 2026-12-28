/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * The short notation that the material of the lessons is written in: words between spaces,
 * alternatives between separators.
 */
#ifndef HEARKEY_NOTATION_H
#define HEARKEY_NOTATION_H

enum { MAX_WORD = 32 };

struct Text {
    const char *at, *end;
};

struct Text whole_text(const char *text);

/* The first of two alternatives in major keys, the second in minor ones. "//" parts them.
 * Without it one text serves both. */
struct Text text_in_mode(const char *text, int is_minor);

/* The alternatives between the separators. */
int count_parts(struct Text text, char separator);
struct Text part_of(struct Text text, char separator, int i);

/* Take the next word, or return zero at the end. */
int next_word(struct Text *text, char word[MAX_WORD]);

/* Read the signs before a degree and move on behind them. "b" is a semitone down, "#" one up. */
int read_signs(const char **text);

/* Read a number and move on behind it. */
int read_number(const char **text);

#endif
