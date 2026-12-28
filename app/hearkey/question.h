/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * One round of a question: what sounds and what has to be played.
 */
#ifndef HEARKEY_QUESTION_H
#define HEARKEY_QUESTION_H

#include "band.h"
#include "music.h"

enum { MAX_NOTES = 12, MAX_RESTS = 12, MAX_SOUNDS = 160, TICKS_PER_BEAT = 2 };
enum { CORRECTION_TICKS = 4 * TICKS_PER_BEAT };

enum Task { PLAY_MELODY, PLAY_BASS, PLAY_CHORDS, PLAY_HOME };

/* Times and lengths count ticks. */
struct Sound {
    uint8_t at, length;
    uint8_t voice, pitch;
};

/* Which keys are right. */
enum Match {
    ANYWHERE,  /* The note in any octave. */
    FROM_LAST, /* In the direction that the line takes from the note before. */
    TOGETHER,  /* The note in any octave, before or after the others of its chord. */
};

struct Note {
    uint8_t at, length;
    uint8_t pitch, match;
    uint8_t context, until; /* Correction begins at context and stops before until, in ticks. */
    uint8_t step, letter; /* The step of the key that the note is written on, and its letter. */
};

/* A chord without a note to play. */
struct Rest {
    uint8_t at, length;
};

struct Question {
    uint8_t task;
    uint8_t voice;          /* The one to follow. */
    uint8_t beats;          /* Per minute. */
    uint8_t hides_home;     /* The reference is a named note and says nothing about the key. */
    uint8_t solo_attack;     /* The first single notes begin just before the backing. */
    uint8_t has_line_above; /* The melody is not the highest line. */
    uint8_t parts;          /* How many rounds the whole question has. */
    uint8_t is_second_part; /* The same music has just been heard for the first part. */
    uint8_t is_sung;        /* A short line in one key goes by Do Re Mi. */
    uint8_t is_walk;        /* The single degree now leads back to the reference. */
    int8_t octave;          /* Register of the reference, independent of the keyboard. */
    struct Key key;         /* The key that the music begins in, or the reference. */
    struct Key last_key;    /* The key that the music has come to. */
    struct Band band;
    uint8_t note_count, rest_count, sound_count;
    struct Note notes[MAX_NOTES];
    struct Rest rests[MAX_RESTS];
    struct Sound sounds[MAX_SOUNDS];
};

/* One melody or bass note to play, even when other chords are only heard. */
int is_single_note(const struct Question *question);

/* The tonic or the named note, in the octave of the part to play. */
int reference_pitch(const struct Question *question);

/* Something to hear. */
void add_sound(struct Question *question, enum Voice voice, int pitch, int at, int length);

/* Something to play. Its letter follows from its step and this key. */
void ask(struct Question *question, struct Key key, struct Note note);

#endif
