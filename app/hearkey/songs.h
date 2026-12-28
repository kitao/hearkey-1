/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Whole songs of twelve phrases, made anew each time. The songs at the ends of the stages
 * take the subjects of their stage in turn. Those at the end of the course are described here.
 */
#ifndef HEARKEY_SONGS_H
#define HEARKEY_SONGS_H

#include "phrase.h"

enum { MAX_ROLES = 9, PHRASES = 12, MAX_TEXT = 160 };

/* Every phrase has a role. The same letter comes back with the same chords and with a melody
 * of the same outline. */
struct Form {
    uint8_t mode;         /* Major or minor home. */
    uint8_t changes;      /* So often each phrase changes the key. */
    const char *order;    /* The roles as letters from "a" on. */
    const char *roles[MAX_ROLES];
    uint8_t note_plan;
    const struct Form *previous; /* An unfinished song must keep its original phrases. */
};

/* Verse, build and chorus. The chorus lies higher. */
extern const struct Form pop;

/* A A B A with three phrases each. The bridge goes to other keys and back. */
extern const struct Form jazz;

/* The second melody of each kind starts and resolves in minor. */
extern const struct Form pop_minor, jazz_minor;
extern const struct Form pop_minor_changes, jazz_minor_changes;

/* The same with a chord from the parallel key and another key in every phrase. */
extern const struct Form pop_without_mercy, jazz_without_mercy;

/* The same with two other keys in every phrase. */
extern const struct Form pop_in_three_keys, jazz_in_three_keys;

/* The progressions of a role. Each song has one of them. */
struct Text ways_of(const struct Form *form, int role);

/* The phrase that first had the role of this one. */
int first_with_role(const struct Form *form, int phrase);

/* What has to be played of a phrase over these chords can begin with so many of them. */
int song_ways(struct Text chords, const char *format);

/* Such a phrase, as a subject that begins in one of these ways. */
void write_song_subject(struct Subject *subject, char chords_to_play[MAX_TEXT],
                        const struct Form *form, const char *format, struct Text chords, int way);

/* Which chords the roles have in a song is drawn from its seed. The plan needs the keys and
 * the outlines only. */
int draw_song_phrase(struct Phrase *phrase, const struct Form *form, const char *format,
                     int number, uint32_t seed, uint32_t page, struct Plan *plan);

#endif
