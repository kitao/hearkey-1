/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * A few bars of new music: a progression and the lines above and below it. All of it is
 * drawn around C and moved to its key later, so no key has music of its own.
 */
#ifndef HEARKEY_PHRASE_H
#define HEARKEY_PHRASE_H

#include "line.h"
#include "subjects.h"

/* What has to be played of a phrase. */
struct Format {
    uint8_t melody, bass; /* So many notes. */
    uint8_t chords;       /* So many chords, ... */
    uint8_t width;        /* ... with so many notes in each ... */
    uint8_t has_links;    /* ... and one more note of the bass after each. */
    uint8_t asks_home;
};

/* "M4" is four notes of a melody, "B4" of a bass, "H2/3" two chords of three notes, "W2/3" the
 * same with a second note of the bass after each, "K1" the home note, "M4+H2/3" both. */
struct Format read_format(const char *text);

/* A melody and what lies below it are asked for one after the other. */
int has_two_parts(const struct Format *format);

struct Phrase {
    struct Format format;
    struct Harmony harmony;
    struct Line line; /* The line to play. */
    struct Line lead; /* A melody that is only heard. */
};

/* A subject may be written in several ways. */
int harmony_ways(const struct Subject *subject, int is_minor);
int line_ways(const struct Subject *subject);

/* The way to draw a phrase, and what it keeps of an earlier one. */
struct Plan {
    int harmony_way, line_way;
    int first_note;       /* Which of those that are possible, or zero for any. Without a line it
                           * is the first chord to play. */
    struct Key start, home;
    struct Outline line, lead;
    uint8_t is_example;   /* It leaves its key if its progression can. */
};

/* Zero if no music fits the plan. */
int draw_phrase(struct Phrase *phrase, const struct Subject *subject, const struct Plan *plan);

#endif
