/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * What the lessons are about: which part is played, and the lines and progressions that
 * its music is drawn from.
 */
#ifndef HEARKEY_SUBJECTS_H
#define HEARKEY_SUBJECTS_H

#include <stdint.h>

enum SubjectName {
    NO_SUBJECT,

    /* 1. One and two notes in C */
    SCALE_DEGREES_1, LOW_NOTES_1, SCALE_DEGREES_2, LOW_NOTES_2, SCALE_DEGREES_3, BASS_NOTES_1,
    SECONDS_TO_FOURTHS_1, BASS_NOTES_2, SECONDS_TO_FOURTHS_2, BASS_MOTION_1, SECONDS_TO_FOURTHS_3,
    LOW_NOTES_3, SECONDS_TO_FOURTHS_4, BASS_MOTION_2, SECONDS_TO_FOURTHS_5, BASS_NOTES_3,
    SECONDS_TO_FOURTHS_6, BASS_MOTION_3, SECONDS_TO_FOURTHS_7, FOURTHS_TO_SIXTHS_1, BASS_MOTION_4,
    FOURTHS_TO_SIXTHS_2, TWO_NOTES_1, FOURTHS_TO_SIXTHS_3, BASS_MOTION_5, FOURTHS_TO_SIXTHS_4,
    TWO_NOTES_2, FOURTHS_TO_SIXTHS_5, BASS_MOTION_6, FOURTHS_TO_SIXTHS_6, BASS_MOTION_7,
    FOURTHS_TO_SIXTHS_7, TWO_NOTES_3,

    /* 2. New keys, minor and wider distances */
    SCALE_DEGREES_4, TWO_NOTES_4, BASS_MOTION_8, FINDING_THE_TONIC_1, TWO_NOTES_5, SCALE_DEGREES_5,
    BASS_MOTION_9, TWO_NOTES_6, FINDING_THE_TONIC_2, MINOR_SCALE_1, BASS_MOTION_10, TWO_NOTES_7,
    SCALE_DEGREES_6, FIFTHS_TO_OCTAVES_1, BASS_MOTION_11, FIFTHS_TO_OCTAVES_2, MINOR_SCALE_2,
    FIFTHS_TO_OCTAVES_3, BASS_MOTION_12, SCALE_DEGREES_7, FIFTHS_TO_OCTAVES_4, BASS_MOTION_13,
    FIFTHS_TO_OCTAVES_5, SCALE_DEGREES_8, FIFTHS_TO_OCTAVES_6, MINOR_SCALE_3, BASS_MOTION_14,
    FIFTHS_TO_OCTAVES_7, FINDING_THE_TONIC_3,

    /* The later lessons of Two Notes */
    TWO_NOTES_8, TWO_NOTES_9, TWO_NOTES_10, TWO_NOTES_11, TWO_NOTES_12, TWO_NOTES_13, TWO_NOTES_14,

    /* 3. Three notes and two parts */
    THREE_NOTES, BASS_IN_TRIADS, CHROMATIC_NOTES, TWO_PART_HARMONY, LEAPS, LOWERED_DEGREES,
    MINOR_CADENCES, CHORD_TONES,

    /* 4. Triads, minor and notes between */
    CHROMATIC_NEIGHBORS, BASS_PROGRESSIONS, TRIADS, WIDE_LEAPS, MINOR_BASS, MINOR_LEADING_TONE,
    MELODIC_EMBELLISHMENT,

    /* 5. Inversions and four notes */
    FOUR_NOTES, INVERSIONS, PENTATONIC_MELODY, MINOR_SCALE_FORMS, BASS_INVERSIONS,
    DIMINISHED_TRIADS, MINOR_MELODY, TWO_TRIADS, BASS_UNDER_A_MELODY,

    /* 6. Sevenths and longer progressions */
    FOUR_NOTE_LEAPS, SEVENTH_CHORDS, CHROMATIC_PAIRS, BASS_BY_STEP, SUSPENSIONS, THREE_TRIADS,
    BROKEN_CHORDS, FULL_SEVENTH_CHORDS, FINDING_THE_TONIC_4, TWO_SEVENTH_CHORDS,

    /* 7. ii–V–I and five notes */
    SEVENTH_ARPEGGIOS, SEVENTH_QUALITIES, CHROMATIC_BASS, FOUR_TRIADS, CHROMATIC_MELODY,
    MAJOR_II_V_I, FIVE_NOTES, MELODY_OVER_II_V_I, SEVENTH_INVERSIONS, MELODY_AND_BASS,

    /* 8. Secondary dominants and moving bass */
    FIVE_NOTE_LEAPS, MINOR_II_V_I, BASS_EMBELLISHMENTS, SIXTH_CHORDS, MINOR_PHRASES,
    SECONDARY_DOMINANTS, MELODY_OVER_DOMINANTS, CHROMATIC_LEAPS, SUSPENDED_SEVENTHS,
    MELODY_AND_TRIAD, SEVENTH_PROGRESSIONS,

    /* 9. Borrowed and slash chords */
    SIX_NOTES, SECONDARY_DOMINANTS_3, WALKING_BASS, BLUE_NOTES, MODAL_MIXTURE, SLASH_CHORDS,
    BORROWED_NOTES, SIX_NOTE_TURNS, BASS_AND_CHORDS, MELODY_AND_CHORDS, SECONDARY_II_V,

    /* 10. Eight notes and chord colors */
    SEVEN_NOTES, BORROWED_CHORDS, BASS_AND_CHORDS_3, SEQUENCES, NINTHS, GUIDE_TONES,
    CHROMATIC_LINES, EIGHT_NOTES, PASSING_CHORDS, MELODY_AND_SEVENTHS, MELODY_AND_BASS_LINE,

    /* 11. Altered chords and substitutes */
    MELODY_OVER_CHORDS, ADDED_NOTES, MELODIC_EXTENSIONS, NINE_NOTES, ALTERED_NINTHS,
    MELODY_AND_HARMONY, TRITONE_SUBSTITUTION, ALTERED_SCALE, ALTERED_DOMINANTS,

    /* 12. Long lines and full voicings */
    TEN_NOTES, BASS_COUNTERPOINT, WIDE_RANGE_MELODY, EXTENDED_CHORDS, TWELVE_NOTES, TONAL_CENTER,
    WALKING_BASS_LINES, MELODY_AND_HARMONY_3, MELODY_AND_CADENCE, CHORD_VOICINGS,

    /* 13. Related keys and shifts by a third */
    RELATED_KEYS, MELODY_IN_NEW_KEYS, BASS_IN_NEW_KEYS, PIVOT_CHORDS, DIRECT_MODULATION,
    KEYS_A_THIRD_APART, DOMINANT_PREPARATION, RELATIVE_KEYS, CHANGING_KEY, MELODY_AND_BASS_LINE_3,
    RELATIVE_CADENCES,

    /* 14. Changes to any key */
    CHORUS_KEY_CHANGE, CHORUS_MELODY, CHORUS_CHORDS, DISTANT_KEYS, CHANGING_BASS, II_V_MELODIES,
    MODULATING_MELODY, MODULATING_CHORDS, TONICIZATION, MODULATION, CONSECUTIVE_II_V,

    /* 15. One change after another */
    CHANGING_TONICS, TWO_KEY_CHANGES, BASS_THROUGH_CHANGES, CHROMATIC_II_V, LONGER_KEY_CHANGES,
    THREE_KEYS, MODULATING_PHRASES, WALKING_MODULATIONS, COMBINED_DICTATION,

    /* What only songs ask for */
    SONG_LINE_IN_C, SONG_TURN_IN_C, SONG_BASS_IN_C, SONG_LOW_TURN_IN_C,
    SONG_LINE, SONG_TURN, SONG_BASS, SONG_LOW_TURN, CHAIN_OF_DOMINANTS, THREE_ADDED_NOTES,
    LINKED_ALTERED_NINTHS, LINKED_ALTERED_DOMINANTS, MELODY_AND_PREPARATION,
    MELODY_AND_BASS_THROUGH_A_CHANGE, SINGLE_CHROMATIC_NOTE, SONG_CHROMATIC_PAIR,
    SONG_LEADING_PAIR,

    /* Earlier attempts with a scale tone in the middle. */
    NEIGHBOR_TRIO,

#ifdef HEARKEY_SHORT_COURSE
    /* Unaccompanied foundations and the first paired passages. */
    DO_MI_SOL,
    LOW_DO_MI_SOL,
    LOW_FIVE,
    UPPER_FIVE,
    UPPER_SEVEN,
    LOW_SEVEN,
    TRIAD_PAIRS,
    LOW_TRIAD_PAIRS,
    FIVE_NOTE_PAIRS,
    LOW_FIVE_NOTE_PAIRS,
    OVER_PEDAL,
    UNDER_HELD_NOTE,
    UNDER_TRIAD,
    LOW_WIDE_PAIR,
    LOW_PAIR_IN_KEYS,
    FIRST_CHROMATIC_PAIR,
    FIRST_CHROMATIC_TRIO,
    STEPWISE_LINE, FIRST_BASS_PROGRESSION,
    FIRST_MINOR_BASS,
    FIRST_DUET, MINOR_DUET,
    TRIAD_DUET,
    SEVENTH_DUET,
    CHANGING_BASS_DUET,
#endif
    SUBJECTS
};

enum Modes { MAJOR_KEYS = 1, MINOR_KEYS = 2, ALL_KEYS = 3 };

/* What sets the sound of a subject apart. */
enum Traits {
    BARE = 1,        /* No chords sound. */
    PEDAL = 2,       /* Only the bass of the chords sounds. */
    BROKEN = 4,      /* The notes of the chords come one after another. */
    OFFBEAT = 8,     /* The line starts after the beat. */
    LINE_ABOVE = 16, /* Another line lies above the one to play. */
    DEALT = 32,      /* Two notes with a dealt start and a free direction. */
    IN_PAIRS = 64,   /* In a review one phrase is too little to go by, so two are asked. */
    COMMON_HOME = 128, /* The demonstrations share one reference register. */
};

/* Values stored on the instrument. Zero was the unused sixth miss, and six
 * was the number of positions reserved for contrasts in the first plan. */
enum NotePlan {
    EVEN_NOTES = 0,
    HALF_CONTRASTS = 1, /* Earlier attempts used the same opening length every time. */
    EARLY_CONTRASTS = 2,
    SHORT_CHROMATIC_LINES = 3,
    MIXED_NEIGHBORS = 4,
    FREE_ENDING = 5,
    SHUFFLED_CONTRASTS = 6,
    SHARED_SCALE_TONE = 7,
    MINOR_SEVENTHS = 8,
    OUTSIDE_PAIRS = 9,
    INFLECTED_LINES = 10,
    CHANGING_CHORDS = 11,
    BOTH_SIXTHS = 12,
    SHARED_DRAW = 13,
    PAIRED_SIXTHS = 14,
    FULL_CADENCES = 15,
    WEIGHTED_TRIAD = 16, /* Earlier draws could put Sol alone below Do. */
    TRIAD_REGISTERS = 17,
    FULL_EXTENSIONS = 18,
    TWO_CALLS = 19,
    FIVE_DEGREES = 20,
    SEVEN_DEGREES = 21,
    FIVE_WITH_NEIGHBORS = 22,
    SEVEN_WITH_NEIGHBORS = 23,
    VARIED_ROOTS = 24,
    PLAGAL_ENDING = 25,
    BOTH_REGISTERS = 26,
    CHORD_CHOICES = 27,
    SHARED_REGISTERS = 28
};

static inline int full_scale_calls(enum NotePlan notes)
{
    return notes == SEVEN_WITH_NEIGHBORS || notes == BOTH_REGISTERS || notes == SHARED_REGISTERS;
}

static inline int counts_calls(enum NotePlan notes)
{
    return notes == FIVE_WITH_NEIGHBORS || full_scale_calls(notes);
}

static inline int has_inflected_lines(enum NotePlan notes)
{
    return notes == INFLECTED_LINES || notes == BOTH_SIXTHS ||
           notes == SHARED_DRAW || notes == PAIRED_SIXTHS;
}

struct Subject {
    const char *format;  /* See phrase.h. */
    uint8_t modes;
    const char *line;    /* See line.h. */
    const char *harmony; /* See harmony.h. */
    const char *lead;    /* A melody that is only heard. */
    const char *example_line;    /* Examples may specify either part, or both. */
    const char *example_harmony;
    uint8_t traits;
    /* Focused practice on altered notes and the degrees on either side. */
    struct {
        const char *line, *comparison;
        uint8_t count, neighbor_count;
    } focus;
    uint8_t note_plan; /* A plan for this subject alone. */
    uint8_t pair;   /* Short pair for a song and earlier attempts. */
    uint8_t single; /* Single notes for the introduction and earlier attempts. */
    const char *roots_harmony;   /* The intermediate VARIED_ROOTS draw. */
    const char *earlier_harmony; /* Earlier attempts, including songs and reviews. */
};

extern const struct Subject subjects[SUBJECTS];

#endif
