/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Melodies and bass lines, drawn note by note from a short text. Each word is a note and
 * lists the ways it may go from the note before, up or down. One of them is drawn.
 *
 *   *       a first note: any degree of the key; *135 one of these degrees; *b3 the third
 *           lowered by a semitone
 *   23      by a second or a third of the key; 1 repeats the note, 8 is an octave
 *   c  d    to a note of the chord near by; to one that this chord has not had yet
 *   g       to its seventh from the third of the chord before, or to its third from the
 *           seventh; the note may stay
 *   G       to its third, fifth or seventh
 *   r  R    by a step to a note of the chord; the same, on in the same direction
 *   p       within the pentatonic scale of the key, up to three notes away
 *   s       by a semitone or a whole tone, inside or outside the key
 *   k       up to a third away to a note outside the key
 *   >  <    on in the same direction by such a step into the key; back to the note before
 *
 * To a middle note or one of its two neighbors, all three on the same side of the note before
 * and each as likely:
 *   x       around b3, #4 or b7
 *   z       another of those nine pitches within a major third, including a repeat
 *   X  Y    around any note outside the key; around one that is a leap away
 *   f  l    around the raised sixth, the raised seventh of a minor key
 *   o       around the note of the chord that is outside the key
 *   j  e    around its third or seventh; around its ninth, eleventh or thirteenth
 *   q  Q    to a neighbor in the altered scale of a dominant; around its #9 or b5
 *   x'      only to the middle note itself, and so with the others
 *   n N t   beside a note of the next chord, on its other side, and to that note itself
 *
 *   h       a note of the chord that the next chord does not have, held into it
 *   w       down from it by one, two or three notes of the key, w' by one
 *
 *   A  S    to the first note of the first group or beside it; one to three steps from it
 *   =  v    the same step as at this place in the first group; one like it
 *
 *   /       the next chord that is asked for
 */
#ifndef HEARKEY_LINE_H
#define HEARKEY_LINE_H

#include "harmony.h"

enum { MAX_LINE = 12, MAX_OPTIONS = 64 };

struct Line {
    uint8_t count;
    uint8_t is_held;            /* The last note of the first group sounds on. */
    uint8_t reach;              /* Widest possible first move, before choosing a direction. */
    int8_t pitches[MAX_LINE];
    uint8_t cells[MAX_LINE];    /* The chord under each note. */
    struct Key key;             /* The key of its first note. */
    /* While it is drawn: the group that is under way and the goal of an approach. */
    uint8_t cell, start_of_group;
    int8_t target;
};

/* What a line keeps of another one: its first degree and where it goes up and down. An
 * outline of no notes leaves everything open. */
struct Outline {
    uint8_t count;
    int8_t degree; /* NONE leaves the opening degree free. */
    int8_t directions[MAX_LINE];
    uint8_t pitches[MAX_LINE]; /* Planned pitch classes plus one. Zero leaves a note free. */
};

/* Lowered third, raised fourth and lowered seventh in a major key. */
enum { ALTERATIONS = 3 };
extern const int alterations[ALTERATIONS];

/* Each copy of the nine pitches supplies three lines. */
enum { SHORT_LINES = 3, NOTES_PER_LINE = 3 };
void plan_chromatic(struct Outline *outline, struct Key key, int row, int copies);

/* A line that returns has a new end. */
struct Outline outline_of(const struct Line *line);

struct Option {
    int8_t pitch, target;
};

struct Options {
    int count;
    struct Option list[MAX_OPTIONS];
};

/* A new line starts with a group. */
void begin_group(struct Line *line, const struct Harmony *harmony);

/* The ways a word leads on from a line. All are equally likely. */
void find_options(struct Options *options, const char *word, const struct Line *line,
                  const struct Harmony *harmony);
void add_note(struct Line *line, struct Option option);

/* A note that a melody cannot rest on moves on by a step, or by a third where no chord begins
 * and the note does not rub against one. After a wide leap the line does not leap on in the same
 * direction. */
int is_singable(const struct Line *line, const struct Harmony *harmony);

/* The first note is drawn too if its number is zero, or else counted out. Zero where the notes
 * lead nowhere, and another draw is needed. */
int draw_line(struct Line *line, struct Text text, const struct Harmony *harmony,
              const struct Outline *outline, int first_note);

#endif
