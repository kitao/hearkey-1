/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include <string.h>

#include "lesson.h"
#ifdef HEARKEY_SHORT_COURSE
#include "short_workload.inc"
#include "short_topics.inc"
#else
#include "workload.inc"
#endif

const char *return_title(const struct Lesson *lesson)
{
#ifdef HEARKEY_SHORT_COURSE
    if (lesson->kind == STUDY && subject_count(lesson) == 2) return topics[lesson->subjects[1]];
#else
    (void)lesson;
#endif
    return NULL;
}

int has_checkpoint(int lesson)
{
    return repeat_seconds[lesson] >= 2 * FOUNDATION_SECONDS;
}

/* How the kinds of lessons sound: beats per minute and hearings. New material can be heard as
 * often as the learner likes, and opens with examples. When it returns, the ear has to become
 * quicker. */
#define NEW_SOUND SUBJECT, 1, 80, 0
#define LESSON SUBJECT, 0, 80, 0
#define FIRST_REVIEW REVIEW, 0, 80, 2
#define SECOND_REVIEW REVIEW, 0, 100, 1
#define LAST_REVIEW REVIEW, 0, 120, 1
#define WHOLE_SONG(beats, hearings) SONG, 0, beats, hearings
#define FIRST_SONG SONG, 2, 80, 0

#define IN_C {0, 0}
#define NEAR {0, 1}
#define ALL {0, 6}

const struct Lesson lessons[LESSONS + 1] = {
    {0},
#ifdef HEARKEY_SHORT_COURSE
#include "short_course.inc"
#else
    /* 1. C major, one and two notes */
    {"Scale Degrees #1", IN_C, NEW_SOUND, {SCALE_DEGREES_1}},
    {"Low Notes #1", IN_C, NEW_SOUND, {LOW_NOTES_1}},
    {"Scale Degrees #2", IN_C, NEW_SOUND, {SCALE_DEGREES_2}},
    {"Low Notes #2", IN_C, LESSON, {LOW_NOTES_2}},
    {"Scale Degrees #3", IN_C, NEW_SOUND, {SCALE_DEGREES_3}},
    {"Bass Notes #1", IN_C, NEW_SOUND, {BASS_NOTES_1}},
    {"Seconds to Fourths #1", IN_C, NEW_SOUND, {SECONDS_TO_FOURTHS_1}},
    {"Bass Notes #2", IN_C, LESSON, {BASS_NOTES_2}},
    {"Seconds to Fourths #2", IN_C, LESSON, {SECONDS_TO_FOURTHS_2}},
    {"Bass Motion #1", IN_C, NEW_SOUND, {BASS_MOTION_1}},
    {"Seconds to Fourths #3", IN_C, LESSON, {SECONDS_TO_FOURTHS_3}},
    {"Low Notes #3", IN_C, LESSON, {LOW_NOTES_3}},
    {"Seconds to Fourths #4", IN_C, LESSON, {SECONDS_TO_FOURTHS_4}},
    {"Bass Motion #2", IN_C, LESSON, {BASS_MOTION_2}},
    {"Seconds to Fourths #5", IN_C, LESSON, {SECONDS_TO_FOURTHS_5}},
    {"Bass Notes #3", IN_C, LESSON, {BASS_NOTES_3}},
    {"Seconds to Fourths #6", IN_C, LESSON, {SECONDS_TO_FOURTHS_6}},
    {"Bass Motion #3", IN_C, LESSON, {BASS_MOTION_3}},
    {"Seconds to Fourths #7", IN_C, LESSON, {SECONDS_TO_FOURTHS_7}},
    {"Fourths to Sixths #1", IN_C, NEW_SOUND, {FOURTHS_TO_SIXTHS_1}},
    {"Bass Motion #4", IN_C, LESSON, {BASS_MOTION_4}},
    {"Fourths to Sixths #2", IN_C, LESSON, {FOURTHS_TO_SIXTHS_2}},
    {"Two Notes #1", IN_C, NEW_SOUND, {TWO_NOTES_1}},
    {"Fourths to Sixths #3", IN_C, LESSON, {FOURTHS_TO_SIXTHS_3}},
    {"Bass Motion #5", IN_C, LESSON, {BASS_MOTION_5}},
    {"Fourths to Sixths #4", IN_C, LESSON, {FOURTHS_TO_SIXTHS_4}},
    {"Two Notes #2", IN_C, LESSON, {TWO_NOTES_2}},
    {"Fourths to Sixths #5", IN_C, LESSON, {FOURTHS_TO_SIXTHS_5}},
    {"Bass Motion #6", IN_C, LESSON, {BASS_MOTION_6}},
    {"Fourths to Sixths #6", IN_C, LESSON, {FOURTHS_TO_SIXTHS_6}},
    {"Bass Motion #7", IN_C, LESSON, {BASS_MOTION_7}},
    {"Fourths to Sixths #7", IN_C, LESSON, {FOURTHS_TO_SIXTHS_7}},
    {"Two Notes #3", IN_C, LESSON, {TWO_NOTES_3}},
    {"Song Melody #1", IN_C, FIRST_SONG, {SONG_LINE_IN_C, SONG_TURN_IN_C}},
    {"Song Bass #1", IN_C, FIRST_SONG, {SONG_BASS_IN_C, SONG_LOW_TURN_IN_C}},

    /* 2. All keys, minor and wide leaps */
    {"Scale Degrees #4", {1, 1}, LESSON, {SCALE_DEGREES_4}},
    {"Two Notes #4", {1, 1}, LESSON, {TWO_NOTES_4}},
    {"Bass Motion #8", {1, 1}, LESSON, {BASS_MOTION_8}},
    {"Finding the Tonic #1", NEAR, NEW_SOUND, {FINDING_THE_TONIC_1}},
    {"Two Notes #5", NEAR, LESSON, {TWO_NOTES_5}},
    {"Scale Degrees #5", {2, 2}, LESSON, {SCALE_DEGREES_5}},
    {"Bass Motion #9", {2, 2}, LESSON, {BASS_MOTION_9}},
    {"Two Notes #6", {2, 2}, LESSON, {TWO_NOTES_6}},
    {"Finding the Tonic #2", {0, 2}, LESSON, {FINDING_THE_TONIC_2}},
    {"Minor Scale #1", NEAR, NEW_SOUND, {MINOR_SCALE_1}},
    {"Bass Motion #10", NEAR, LESSON, {BASS_MOTION_10}},
    {"Two Notes #7", NEAR, LESSON, {TWO_NOTES_7}},
    {"Scale Degrees #6", {3, 3}, LESSON, {SCALE_DEGREES_6}},
    {"Fifths to Octaves #1", NEAR, NEW_SOUND, {FIFTHS_TO_OCTAVES_1}},
    {"Bass Motion #11", {3, 3}, LESSON, {BASS_MOTION_11}},
    {"Fifths to Octaves #2", {2, 3}, LESSON, {FIFTHS_TO_OCTAVES_2}},
    {"Minor Scale #2", {2, 3}, LESSON, {MINOR_SCALE_2}},
    {"Fifths to Octaves #3", {0, 3}, LESSON, {FIFTHS_TO_OCTAVES_3}},
    {"Bass Motion #12", {0, 3}, LESSON, {BASS_MOTION_12}},
    {"Scale Degrees #7", {4, 4}, LESSON, {SCALE_DEGREES_7}},
    {"Fifths to Octaves #4", {4, 4}, LESSON, {FIFTHS_TO_OCTAVES_4}},
    {"Bass Motion #13", {4, 4}, LESSON, {BASS_MOTION_13}},
    {"Fifths to Octaves #5", {0, 4}, LESSON, {FIFTHS_TO_OCTAVES_5}},
    {"Scale Degrees #8", {5, 6}, LESSON, {SCALE_DEGREES_8}},
    {"Fifths to Octaves #6", {5, 6}, LESSON, {FIFTHS_TO_OCTAVES_6}},
    {"Minor Scale #3", {4, 6}, LESSON, {MINOR_SCALE_3}},
    {"Bass Motion #14", {5, 6}, LESSON, {BASS_MOTION_14}},
    {"Fifths to Octaves #7", ALL, LESSON, {FIFTHS_TO_OCTAVES_7}},
    {"Finding the Tonic #3", ALL, LESSON, {FINDING_THE_TONIC_3}},
    {"Two Notes #8", ALL, LESSON, {TWO_NOTES_8}},
    {"Song Melody #2", {4, 6}, WHOLE_SONG(80, 0), {SONG_LINE, SONG_TURN}},
    {"Song Bass #2", {4, 6}, WHOLE_SONG(80, 0), {SONG_BASS, SONG_LOW_TURN}},

    /* 3. Three notes and two parts */
    {"Three Notes #1", NEAR, NEW_SOUND, {THREE_NOTES}},
    {"Bass in Triads #1", NEAR, NEW_SOUND, {BASS_IN_TRIADS}},
    {"Chromatic Notes #1", NEAR, NEW_SOUND, {CHROMATIC_NOTES}},
    {"Two-Part Harmony #1", NEAR, NEW_SOUND, {TWO_PART_HARMONY}},
    {"Leaps #1", NEAR, NEW_SOUND, {LEAPS}},
    {"Lowered Degrees #1", NEAR, NEW_SOUND, {LOWERED_DEGREES}},
    {"Minor Cadences #1", NEAR, NEW_SOUND, {MINOR_CADENCES}},
    {"Two Notes #9", ALL, LESSON, {TWO_NOTES_9}},
    {"Chord Tones #1", NEAR, NEW_SOUND, {CHORD_TONES}},
    {"Three Notes #2", ALL, LESSON, {THREE_NOTES}},
    {"Bass in Triads #2", ALL, LESSON, {BASS_IN_TRIADS}},
    {"Chromatic Notes #2", ALL, LESSON, {CHROMATIC_NOTES}},
    {"Two-Part Harmony #2", ALL, LESSON, {TWO_PART_HARMONY}},
    {"Leaps #2", ALL, LESSON, {LEAPS}},
    {"Lowered Degrees #2", ALL, LESSON, {LOWERED_DEGREES}},
    {"Minor Cadences #2", ALL, LESSON, {MINOR_CADENCES}},
    {"Chord Tones #2", ALL, LESSON, {CHORD_TONES}},
    {"Song Melody #3", NEAR, WHOLE_SONG(80, 2),
     {THREE_NOTES, SINGLE_CHROMATIC_NOTE, LEAPS, LOWERED_DEGREES, CHORD_TONES}},
    {"Song Bass #3", NEAR, WHOLE_SONG(80, 2), {BASS_IN_TRIADS, MINOR_CADENCES}},

    /* 4. Triads, minor and notes between */
    {"Chromatic Neighbors #1", NEAR, NEW_SOUND, {CHROMATIC_NEIGHBORS}},
    {"Bass Progressions #1", NEAR, NEW_SOUND, {BASS_PROGRESSIONS}},
    {"Triads #1", NEAR, NEW_SOUND, {TRIADS}},
    {"Wide Leaps #1", NEAR, NEW_SOUND, {WIDE_LEAPS}},
    {"Minor Bass #1", NEAR, NEW_SOUND, {MINOR_BASS}},
    {"Minor Leading Tone #1", NEAR, NEW_SOUND, {MINOR_LEADING_TONE}},
    {"Melodic Embellishment #1", NEAR, NEW_SOUND, {MELODIC_EMBELLISHMENT}},
    {"Chromatic Neighbors #2", ALL, LESSON, {CHROMATIC_NEIGHBORS}},
    {"Bass Progressions #2", ALL, LESSON, {BASS_PROGRESSIONS}},
    {"Two Notes #10", ALL, LESSON, {TWO_NOTES_10}},
    {"Triads #2", ALL, LESSON, {TRIADS}},
    {"Wide Leaps #2", ALL, LESSON, {WIDE_LEAPS}},
    {"Minor Bass #2", ALL, LESSON, {MINOR_BASS}},
    {"Minor Leading Tone #2", ALL, LESSON, {MINOR_LEADING_TONE}},
    {"Melodic Embellishment #2", ALL, LESSON, {MELODIC_EMBELLISHMENT}},
    {"Song Melody #4", {2, 3}, WHOLE_SONG(80, 2),
     {SONG_CHROMATIC_PAIR, WIDE_LEAPS, SONG_LEADING_PAIR, MELODIC_EMBELLISHMENT}},
    {"Song Bass #4", {2, 3}, WHOLE_SONG(80, 2), {BASS_PROGRESSIONS, MINOR_BASS}},

    /* 5. Inversions and four notes */
    {"Four Notes #1", NEAR, NEW_SOUND, {FOUR_NOTES}},
    {"Inversions #1", NEAR, NEW_SOUND, {INVERSIONS}},
    {"Pentatonic Melody #1", NEAR, NEW_SOUND, {PENTATONIC_MELODY}},
    {"Minor Scale Forms #1", NEAR, NEW_SOUND, {MINOR_SCALE_FORMS}},
    {"Bass Inversions #1", NEAR, NEW_SOUND, {BASS_INVERSIONS}},
    {"Diminished Triads #1", NEAR, NEW_SOUND, {DIMINISHED_TRIADS}},
    {"Minor Melody #1", NEAR, NEW_SOUND, {MINOR_MELODY}},
    {"Two Triads #1", NEAR, NEW_SOUND, {TWO_TRIADS}},
    {"Two Notes #11", ALL, LESSON, {TWO_NOTES_11}},
    {"Bass Under a Melody #1", NEAR, NEW_SOUND, {BASS_UNDER_A_MELODY}},
    {"Four Notes #2", ALL, LESSON, {FOUR_NOTES}},
    {"Inversions #2", ALL, LESSON, {INVERSIONS}},
    {"Pentatonic Melody #2", ALL, LESSON, {PENTATONIC_MELODY}},
    {"Minor Scale Forms #2", ALL, LESSON, {MINOR_SCALE_FORMS}},
    {"Bass Inversions #2", ALL, LESSON, {BASS_INVERSIONS}},
    {"Diminished Triads #2", ALL, LESSON, {DIMINISHED_TRIADS}},
    {"Minor Melody #2", ALL, LESSON, {MINOR_MELODY}},
    {"Two Triads #2", ALL, LESSON, {TWO_TRIADS}},
    {"Bass Under a Melody #2", ALL, LESSON, {BASS_UNDER_A_MELODY}},
    {"Song Melody #5", {4, 6}, WHOLE_SONG(80, 2),
     {FOUR_NOTES, PENTATONIC_MELODY, MINOR_SCALE_FORMS, MINOR_MELODY}},
    {"Song Chords #1", {4, 6}, WHOLE_SONG(80, 2), {INVERSIONS, DIMINISHED_TRIADS, TWO_TRIADS}},

    /* 6. Sevenths and longer progressions */
    {"Four-Note Leaps #1", NEAR, NEW_SOUND, {FOUR_NOTE_LEAPS}},
    {"Seventh Chords #1", NEAR, NEW_SOUND, {SEVENTH_CHORDS}},
    {"Chromatic Pairs #1", NEAR, NEW_SOUND, {CHROMATIC_PAIRS}},
    {"Chord Review #1", ALL, FIRST_REVIEW, {TWO_PART_HARMONY, TRIADS, INVERSIONS}},
    {"Bass by Step #1", NEAR, NEW_SOUND, {BASS_BY_STEP}},
    {"Suspensions #1", NEAR, NEW_SOUND, {SUSPENSIONS}},
    {"Bass Review #1", ALL, FIRST_REVIEW, {BASS_PROGRESSIONS, MINOR_BASS, BASS_INVERSIONS}},
    {"Three Triads #1", NEAR, NEW_SOUND, {THREE_TRIADS}},
    {"Broken Chords #1", NEAR, NEW_SOUND, {BROKEN_CHORDS}},
    {"Full Seventh Chords #1", NEAR, NEW_SOUND, {FULL_SEVENTH_CHORDS}},
    {"Finding the Tonic #4", NEAR, NEW_SOUND, {FINDING_THE_TONIC_4}},
    {"Two Notes #12", ALL, SUBJECT, 0, 80, 2, {TWO_NOTES_12}},
    {"Two Seventh Chords #1", NEAR, NEW_SOUND, {TWO_SEVENTH_CHORDS}},
    {"Four-Note Leaps #2", ALL, LESSON, {FOUR_NOTE_LEAPS}},
    {"Seventh Chords #2", ALL, LESSON, {SEVENTH_CHORDS}},
    {"Chromatic Pairs #2", ALL, LESSON, {CHROMATIC_PAIRS}},
    {"Bass by Step #2", ALL, LESSON, {BASS_BY_STEP}},
    {"Suspensions #2", ALL, LESSON, {SUSPENSIONS}},
    {"Three Triads #2", ALL, LESSON, {THREE_TRIADS}},
    {"Broken Chords #2", ALL, LESSON, {BROKEN_CHORDS}},
    {"Full Seventh Chords #2", ALL, LESSON, {FULL_SEVENTH_CHORDS}},
    {"Finding the Tonic #5", ALL, LESSON, {FINDING_THE_TONIC_4}},
    {"Two Seventh Chords #2", ALL, LESSON, {TWO_SEVENTH_CHORDS}},
    {"Song Melody #6", ALL, WHOLE_SONG(100, 2),
     {FOUR_NOTE_LEAPS, CHROMATIC_PAIRS, SUSPENSIONS, BROKEN_CHORDS}},
    {"Song Bass and Chords #1", ALL, WHOLE_SONG(100, 2), {BASS_BY_STEP, THREE_TRIADS}},

    /* 7. ii-V–I and five notes */
    {"Seventh Arpeggios #1", NEAR, NEW_SOUND, {SEVENTH_ARPEGGIOS}},
    {"Seventh Qualities #1", NEAR, NEW_SOUND, {SEVENTH_QUALITIES}},
    {"Chromatic Bass #1", NEAR, NEW_SOUND, {CHROMATIC_BASS}},
    {"Four Triads #1", NEAR, NEW_SOUND, {FOUR_TRIADS}},
    {"Chromatic Melody #1", NEAR, NEW_SOUND, {CHROMATIC_MELODY}},
    {"Major ii-V-I #1", NEAR, NEW_SOUND, {MAJOR_II_V_I}},
    {"Five Notes #1", NEAR, NEW_SOUND, {FIVE_NOTES}},
    {"Melody over ii-V-I #1", NEAR, NEW_SOUND, {MELODY_OVER_II_V_I}},
    {"Seventh Inversions #1", NEAR, NEW_SOUND, {SEVENTH_INVERSIONS}},
    {"Key Review #1", ALL, FIRST_REVIEW, {FINDING_THE_TONIC_3, FINDING_THE_TONIC_4}},
    {"Chord Review #2", ALL, FIRST_REVIEW,
     {DIMINISHED_TRIADS, SEVENTH_CHORDS, FULL_SEVENTH_CHORDS}},
    {"Two Notes #13", ALL, LESSON, {TWO_NOTES_13}},
    {"Melody and Bass #1", NEAR, NEW_SOUND, {MELODY_AND_BASS}},
    {"Seventh Arpeggios #2", ALL, LESSON, {SEVENTH_ARPEGGIOS}},
    {"Seventh Qualities #2", ALL, LESSON, {SEVENTH_QUALITIES}},
    {"Melody Review #1", ALL, FIRST_REVIEW, {PENTATONIC_MELODY, CHROMATIC_PAIRS, SUSPENSIONS}},
    {"Chromatic Bass #2", ALL, LESSON, {CHROMATIC_BASS}},
    {"Four Triads #2", ALL, LESSON, {FOUR_TRIADS}},
    {"Chromatic Melody #2", ALL, LESSON, {CHROMATIC_MELODY}},
    {"Major ii-V-I #2", ALL, LESSON, {MAJOR_II_V_I}},
    {"Five Notes #2", ALL, LESSON, {FIVE_NOTES}},
    {"Chord Review #3", ALL, SECOND_REVIEW, {TWO_PART_HARMONY, TRIADS, INVERSIONS}},
    {"Bass Review #2", ALL, SECOND_REVIEW, {BASS_PROGRESSIONS, MINOR_BASS, BASS_INVERSIONS}},
    {"Melody over ii-V-I #2", ALL, LESSON, {MELODY_OVER_II_V_I}},
    {"Seventh Inversions #2", ALL, LESSON, {SEVENTH_INVERSIONS}},
    {"Melody and Bass #2", ALL, LESSON, {MELODY_AND_BASS}},
    {"Song Melody #7", ALL, WHOLE_SONG(100, 1),
     {SEVENTH_ARPEGGIOS, CHROMATIC_MELODY, FIVE_NOTES, MELODY_OVER_II_V_I}},
    {"Song Chords #2", ALL, WHOLE_SONG(100, 1),
     {SEVENTH_QUALITIES, FOUR_TRIADS, MAJOR_II_V_I, SEVENTH_INVERSIONS}},

    /* 8. Secondary dominants and moving bass */
    {"Five-Note Leaps #1", NEAR, NEW_SOUND, {FIVE_NOTE_LEAPS}},
    {"Bass Review #3", ALL, FIRST_REVIEW, {BASS_UNDER_A_MELODY, BASS_BY_STEP, CHROMATIC_BASS}},
    {"Minor ii-V-i #1", NEAR, NEW_SOUND, {MINOR_II_V_I}},
    {"Melody Review #2", ALL, FIRST_REVIEW, {BROKEN_CHORDS, SEVENTH_ARPEGGIOS, CHROMATIC_MELODY}},
    {"Chord Review #4", ALL, FIRST_REVIEW, {SEVENTH_QUALITIES, FOUR_TRIADS, MAJOR_II_V_I}},
    {"Bass Embellishments #1", NEAR, NEW_SOUND, {BASS_EMBELLISHMENTS}},
    {"Sixth Chords #1", NEAR, NEW_SOUND, {SIXTH_CHORDS}},
    {"Minor Phrases #1", NEAR, NEW_SOUND, {MINOR_PHRASES}},
    {"Secondary Dominants #1", NEAR, NEW_SOUND, {SECONDARY_DOMINANTS}},
    {"Melody over Dominants #1", NEAR, NEW_SOUND, {MELODY_OVER_DOMINANTS}},
    {"Chromatic Leaps #1", NEAR, NEW_SOUND, {CHROMATIC_LEAPS}},
    {"Suspended Sevenths #1", NEAR, NEW_SOUND, {SUSPENDED_SEVENTHS}},
    {"Melody and Triad #1", NEAR, NEW_SOUND, {MELODY_AND_TRIAD}},
    {"Two Notes #14", ALL, SUBJECT, 0, 100, 1, {TWO_NOTES_14}},
    {"Seventh Progressions #1", NEAR, NEW_SOUND, {SEVENTH_PROGRESSIONS}},
    {"Five-Note Leaps #2", ALL, LESSON, {FIVE_NOTE_LEAPS}},
    {"Minor ii-V-i #2", ALL, LESSON, {MINOR_II_V_I}},
    {"Bass Embellishments #2", ALL, LESSON, {BASS_EMBELLISHMENTS}},
    {"Sixth Chords #2", ALL, LESSON, {SIXTH_CHORDS}},
    {"Minor Phrases #2", ALL, LESSON, {MINOR_PHRASES}},
    {"Secondary Dominants #2", ALL, LESSON, {SECONDARY_DOMINANTS}},
    {"Melody over Dominants #2", ALL, LESSON, {MELODY_OVER_DOMINANTS}},
    {"Key Review #2", ALL, SECOND_REVIEW, {FINDING_THE_TONIC_3, FINDING_THE_TONIC_4}},
    {"Chord Review #5", ALL, SECOND_REVIEW,
     {DIMINISHED_TRIADS, SEVENTH_CHORDS, FULL_SEVENTH_CHORDS}},
    {"Chromatic Leaps #2", ALL, LESSON, {CHROMATIC_LEAPS}},
    {"Suspended Sevenths #2", ALL, LESSON, {SUSPENDED_SEVENTHS}},
    {"Melody and Triad #2", ALL, LESSON, {MELODY_AND_TRIAD}},
    {"Seventh Progressions #2", ALL, LESSON, {SEVENTH_PROGRESSIONS}},
    {"Melody Review #3", ALL, SECOND_REVIEW, {PENTATONIC_MELODY, CHROMATIC_PAIRS, SUSPENSIONS}},
    {"Song Melody #8", ALL, WHOLE_SONG(100, 1),
     {FIVE_NOTE_LEAPS, MINOR_PHRASES, MELODY_OVER_DOMINANTS, CHROMATIC_LEAPS}},
    {"Song Bass and Chords #2", ALL, WHOLE_SONG(100, 1),
     {BASS_EMBELLISHMENTS, CHAIN_OF_DOMINANTS}},

    /* 9. Borrowed and slash chords */
    {"Six Notes #1", NEAR, NEW_SOUND, {SIX_NOTES}},
    {"Secondary Dominants #3", NEAR, NEW_SOUND, {SECONDARY_DOMINANTS_3}},
    {"Melody Review #4", ALL, FIRST_REVIEW, {MELODY_OVER_II_V_I, FIVE_NOTE_LEAPS, MINOR_PHRASES}},
    {"Chord Review #6", ALL, FIRST_REVIEW, {SEVENTH_INVERSIONS, MINOR_II_V_I, SIXTH_CHORDS}},
    {"Walking Bass #1", NEAR, NEW_SOUND, {WALKING_BASS}},
    {"Blue Notes #1", NEAR, NEW_SOUND, {BLUE_NOTES}},
    {"Modal Mixture #1", NEAR, NEW_SOUND, {MODAL_MIXTURE}},
    {"Slash Chords #1", NEAR, NEW_SOUND, {SLASH_CHORDS}},
    {"Dictation Review #1", ALL, FIRST_REVIEW, {MELODY_AND_BASS, MELODY_AND_TRIAD}},
    {"Chord Review #7", ALL, FIRST_REVIEW,
     {SECONDARY_DOMINANTS, SUSPENDED_SEVENTHS, SEVENTH_PROGRESSIONS}},
    {"Borrowed Notes #1", NEAR, NEW_SOUND, {BORROWED_NOTES}},
    {"Bass Review #4", ALL, SECOND_REVIEW, {BASS_UNDER_A_MELODY, BASS_BY_STEP, CHROMATIC_BASS}},
    {"Six-Note Turns #1", NEAR, NEW_SOUND, {SIX_NOTE_TURNS}},
    {"Bass and Chords #1", NEAR, NEW_SOUND, {BASS_AND_CHORDS}},
    {"Melody Review #5", ALL, SECOND_REVIEW, {BROKEN_CHORDS, SEVENTH_ARPEGGIOS, CHROMATIC_MELODY}},
    {"Chord Review #8", ALL, SECOND_REVIEW, {SEVENTH_QUALITIES, FOUR_TRIADS, MAJOR_II_V_I}},
    {"Melody and Chords #1", NEAR, NEW_SOUND, {MELODY_AND_CHORDS}},
    {"Secondary ii-V #1", NEAR, NEW_SOUND, {SECONDARY_II_V}},
    {"Six Notes #2", ALL, LESSON, {SIX_NOTES}},
    {"Secondary Dominants #4", ALL, LESSON, {SECONDARY_DOMINANTS_3}},
    {"Walking Bass #2", ALL, LESSON, {WALKING_BASS}},
    {"Blue Notes #2", ALL, LESSON, {BLUE_NOTES}},
    {"Modal Mixture #2", ALL, LESSON, {MODAL_MIXTURE}},
    {"Slash Chords #2", ALL, LESSON, {SLASH_CHORDS}},
    {"Borrowed Notes #2", ALL, LESSON, {BORROWED_NOTES}},
    {"Six-Note Turns #2", ALL, LESSON, {SIX_NOTE_TURNS}},
    {"Bass and Chords #2", ALL, LESSON, {BASS_AND_CHORDS}},
    {"Melody and Chords #2", ALL, LESSON, {MELODY_AND_CHORDS}},
    {"Secondary ii-V #2", ALL, LESSON, {SECONDARY_II_V}},
    {"Song Melody #9", ALL, WHOLE_SONG(100, 1),
     {SIX_NOTES, BLUE_NOTES, BORROWED_NOTES, SIX_NOTE_TURNS}},
    {"Song Chords #3", ALL, WHOLE_SONG(100, 1),
     {SECONDARY_DOMINANTS_3, MODAL_MIXTURE, SLASH_CHORDS, BASS_AND_CHORDS, SECONDARY_II_V}},

    /* 10. Eight notes and chord colors */
    {"Seven Notes #1", NEAR, NEW_SOUND, {SEVEN_NOTES}},
    {"Borrowed Chords #1", NEAR, NEW_SOUND, {BORROWED_CHORDS}},
    {"Bass and Chords #3", NEAR, NEW_SOUND, {BASS_AND_CHORDS_3}},
    {"Sequences #1", NEAR, NEW_SOUND, {SEQUENCES}},
    {"Ninths #1", NEAR, NEW_SOUND, {NINTHS}},
    {"Guide Tones #1", NEAR, NEW_SOUND, {GUIDE_TONES}},
    {"Chord Review #9", ALL, FIRST_REVIEW, {SECONDARY_DOMINANTS_3, MODAL_MIXTURE, SLASH_CHORDS}},
    {"Melody Review #6", ALL, FIRST_REVIEW, {MELODY_OVER_DOMINANTS, CHROMATIC_LEAPS, BLUE_NOTES}},
    {"Chromatic Lines #1", NEAR, NEW_SOUND, {CHROMATIC_LINES}},
    {"Eight Notes #1", NEAR, NEW_SOUND, {EIGHT_NOTES}},
    {"Passing Chords #1", NEAR, NEW_SOUND, {PASSING_CHORDS}},
    {"Melody and Sevenths #1", NEAR, NEW_SOUND, {MELODY_AND_SEVENTHS}},
    {"Melody Review #7", ALL, SECOND_REVIEW, {MELODY_OVER_II_V_I, FIVE_NOTE_LEAPS, MINOR_PHRASES}},
    {"Chord Review #10", ALL, SECOND_REVIEW, {SEVENTH_INVERSIONS, MINOR_II_V_I, SIXTH_CHORDS}},
    {"Bass Review #5", ALL, LAST_REVIEW, {BASS_PROGRESSIONS, MINOR_BASS, BASS_INVERSIONS}},
    {"Chord Review #11", ALL, LAST_REVIEW, {TWO_PART_HARMONY, TRIADS, INVERSIONS}},
    {"Melody and Bass Line #1", NEAR, NEW_SOUND, {MELODY_AND_BASS_LINE}},
    {"Seven Notes #2", ALL, LESSON, {SEVEN_NOTES}},
    {"Dictation Review #2", ALL, SECOND_REVIEW, {MELODY_AND_BASS, MELODY_AND_TRIAD}},
    {"Borrowed Chords #2", ALL, LESSON, {BORROWED_CHORDS}},
    {"Bass and Chords #4", ALL, LESSON, {BASS_AND_CHORDS_3}},
    {"Sequences #2", ALL, LESSON, {SEQUENCES}},
    {"Ninths #2", ALL, LESSON, {NINTHS}},
    {"Guide Tones #2", ALL, LESSON, {GUIDE_TONES}},
    {"Chord Review #12", ALL, SECOND_REVIEW,
     {SECONDARY_DOMINANTS, SUSPENDED_SEVENTHS, SEVENTH_PROGRESSIONS}},
    {"Chromatic Lines #2", ALL, LESSON, {CHROMATIC_LINES}},
    {"Eight Notes #2", ALL, LESSON, {EIGHT_NOTES}},
    {"Passing Chords #2", ALL, LESSON, {PASSING_CHORDS}},
    {"Melody and Sevenths #2", ALL, LESSON, {MELODY_AND_SEVENTHS}},
    {"Melody and Bass Line #2", ALL, LESSON, {MELODY_AND_BASS_LINE}},
    {"Song Melody #10", ALL, WHOLE_SONG(120, 1),
     {SEVEN_NOTES, SEQUENCES, GUIDE_TONES, EIGHT_NOTES}},
    {"Song Bass and Chords #3", ALL, WHOLE_SONG(120, 1), {CHROMATIC_LINES, BASS_AND_CHORDS_3}},

    /* 11. Altered chords and substitutes */
    {"Melody over Chords #1", NEAR, NEW_SOUND, {MELODY_OVER_CHORDS}},
    {"Added Notes #1", NEAR, NEW_SOUND, {ADDED_NOTES}},
    {"Melodic Extensions #1", NEAR, NEW_SOUND, {MELODIC_EXTENSIONS}},
    {"Chord Review #13", ALL, FIRST_REVIEW, {SECONDARY_II_V, BORROWED_CHORDS, BASS_AND_CHORDS_3}},
    {"Nine Notes #1", NEAR, NEW_SOUND, {NINE_NOTES}},
    {"Altered Ninths #1", NEAR, NEW_SOUND, {ALTERED_NINTHS}},
    {"Melody Review #8", ALL, FIRST_REVIEW, {BORROWED_NOTES, SIX_NOTE_TURNS, SEQUENCES}},
    {"Melody and Harmony #1", NEAR, NEW_SOUND, {MELODY_AND_HARMONY}},
    {"Tritone Substitution #1", NEAR, NEW_SOUND, {TRITONE_SUBSTITUTION}},
    {"Key Review #3", ALL, LAST_REVIEW, {FINDING_THE_TONIC_3, FINDING_THE_TONIC_4}},
    {"Dictation Review #3", ALL, FIRST_REVIEW, {MELODY_AND_CHORDS, MELODY_AND_BASS_LINE}},
    {"Chord Review #14", ALL, LAST_REVIEW,
     {DIMINISHED_TRIADS, SEVENTH_CHORDS, FULL_SEVENTH_CHORDS}},
    {"Altered Scale #1", NEAR, NEW_SOUND, {ALTERED_SCALE}},
    {"Altered Dominants #1", NEAR, NEW_SOUND, {ALTERED_DOMINANTS}},
    {"Melody over Chords #2", ALL, LESSON, {MELODY_OVER_CHORDS}},
    {"Added Notes #2", ALL, LESSON, {ADDED_NOTES}},
    {"Melodic Extensions #2", ALL, LESSON, {MELODIC_EXTENSIONS}},
    {"Chord Review #15", ALL, SECOND_REVIEW, {SECONDARY_DOMINANTS_3, MODAL_MIXTURE, SLASH_CHORDS}},
    {"Nine Notes #2", ALL, LESSON, {NINE_NOTES}},
    {"Altered Ninths #2", ALL, LESSON, {ALTERED_NINTHS}},
    {"Melody Review #9", ALL, SECOND_REVIEW, {MELODY_OVER_DOMINANTS, CHROMATIC_LEAPS, BLUE_NOTES}},
    {"Melody and Harmony #2", ALL, LESSON, {MELODY_AND_HARMONY}},
    {"Melody Review #10", ALL, LAST_REVIEW, {PENTATONIC_MELODY, CHROMATIC_PAIRS, SUSPENSIONS}},
    {"Tritone Substitution #2", ALL, LESSON, {TRITONE_SUBSTITUTION}},
    {"Altered Scale #2", ALL, LESSON, {ALTERED_SCALE}},
    {"Altered Dominants #2", ALL, LESSON, {ALTERED_DOMINANTS}},
    {"Song Melody #11", ALL, WHOLE_SONG(120, 1),
     {MELODY_OVER_CHORDS, MELODIC_EXTENSIONS, NINE_NOTES, ALTERED_SCALE}},
    {"Song Chords #4", ALL, WHOLE_SONG(120, 1),
     {THREE_ADDED_NOTES, LINKED_ALTERED_NINTHS, TRITONE_SUBSTITUTION, LINKED_ALTERED_DOMINANTS}},

    /* 12. Long lines and full voicings */
    {"Ten Notes #1", NEAR, NEW_SOUND, {TEN_NOTES}},
    {"Chord Review #16", ALL, FIRST_REVIEW, {NINTHS, PASSING_CHORDS, ADDED_NOTES}},
    {"Melody Review #11", ALL, FIRST_REVIEW, {GUIDE_TONES, EIGHT_NOTES, MELODY_OVER_CHORDS}},
    {"Bass Counterpoint #1", NEAR, NEW_SOUND, {BASS_COUNTERPOINT}},
    {"Wide-Range Melody #1", NEAR, NEW_SOUND, {WIDE_RANGE_MELODY}},
    {"Bass Review #6", ALL, LAST_REVIEW, {BASS_UNDER_A_MELODY, BASS_BY_STEP, CHROMATIC_BASS}},
    {"Melody Review #12", ALL, LAST_REVIEW, {BROKEN_CHORDS, SEVENTH_ARPEGGIOS, CHROMATIC_MELODY}},
    {"Extended Chords #1", NEAR, NEW_SOUND, {EXTENDED_CHORDS}},
    {"Twelve Notes #1", NEAR, NEW_SOUND, {TWELVE_NOTES}},
    {"Chord Review #17", ALL, LAST_REVIEW, {SEVENTH_QUALITIES, FOUR_TRIADS, MAJOR_II_V_I}},
    {"Tonal Center #1", {0, 2}, NEW_SOUND, {TONAL_CENTER}},
    {"Walking Bass Lines #1", NEAR, NEW_SOUND, {WALKING_BASS_LINES}},
    {"Melody and Harmony #3", NEAR, NEW_SOUND, {MELODY_AND_HARMONY_3}},
    {"Chord Review #18", ALL, FIRST_REVIEW,
     {ALTERED_NINTHS, TRITONE_SUBSTITUTION, ALTERED_DOMINANTS}},
    {"Melody and Cadence #1", NEAR, NEW_SOUND, {MELODY_AND_CADENCE}},
    {"Chord Voicings #1", NEAR, NEW_SOUND, {CHORD_VOICINGS}},
    {"Ten Notes #2", ALL, LESSON, {TEN_NOTES}},
    {"Chord Review #19", ALL, SECOND_REVIEW, {SECONDARY_II_V, BORROWED_CHORDS, BASS_AND_CHORDS_3}},
    {"Bass Counterpoint #2", ALL, LESSON, {BASS_COUNTERPOINT}},
    {"Wide-Range Melody #2", ALL, LESSON, {WIDE_RANGE_MELODY}},
    {"Extended Chords #2", ALL, LESSON, {EXTENDED_CHORDS}},
    {"Twelve Notes #2", ALL, LESSON, {TWELVE_NOTES}},
    {"Tonal Center #2", ALL, LESSON, {TONAL_CENTER}},
    {"Dictation Review #4", ALL, SECOND_REVIEW, {MELODY_AND_CHORDS, MELODY_AND_BASS_LINE}},
    {"Melody Review #13", ALL, SECOND_REVIEW, {BORROWED_NOTES, SIX_NOTE_TURNS, SEQUENCES}},
    {"Walking Bass Lines #2", ALL, LESSON, {WALKING_BASS_LINES}},
    {"Melody and Harmony #4", ALL, LESSON, {MELODY_AND_HARMONY_3}},
    {"Melody and Cadence #2", ALL, LESSON, {MELODY_AND_CADENCE}},
    {"Chord Voicings #2", ALL, LESSON, {CHORD_VOICINGS}},
    {"Song Melody #12", ALL, WHOLE_SONG(120, 1), {TEN_NOTES, WIDE_RANGE_MELODY, TWELVE_NOTES}},
    {"Song Bass and Chords #4", ALL, WHOLE_SONG(120, 1), {BASS_COUNTERPOINT, CHORD_VOICINGS}},

    /* 13. Related keys and shifts by a third */
    {"Related Keys #1", NEAR, NEW_SOUND, {RELATED_KEYS}},
    {"Bass Review #7", ALL, FIRST_REVIEW, {WALKING_BASS, CHROMATIC_LINES, BASS_COUNTERPOINT}},
    {"Melody in New Keys #1", NEAR, NEW_SOUND, {MELODY_IN_NEW_KEYS}},
    {"Chord Review #20", ALL, LAST_REVIEW, {SEVENTH_INVERSIONS, MINOR_II_V_I, SIXTH_CHORDS}},
    {"Melody Review #14", ALL, FIRST_REVIEW,
     {MELODIC_EXTENSIONS, ALTERED_SCALE, WIDE_RANGE_MELODY}},
    {"Bass in New Keys #1", NEAR, NEW_SOUND, {BASS_IN_NEW_KEYS}},
    {"Melody Review #15", ALL, LAST_REVIEW, {MELODY_OVER_II_V_I, FIVE_NOTE_LEAPS, MINOR_PHRASES}},
    {"Pivot Chords #1", NEAR, NEW_SOUND, {PIVOT_CHORDS}},
    {"Dictation Review #5", ALL, FIRST_REVIEW, {MELODY_AND_HARMONY, MELODY_AND_HARMONY_3}},
    {"Direct Modulation #1", NEAR, NEW_SOUND, {DIRECT_MODULATION}},
    {"Dictation Review #6", ALL, LAST_REVIEW, {MELODY_AND_BASS, MELODY_AND_TRIAD}},
    {"Chord Review #21", ALL, SECOND_REVIEW, {NINTHS, PASSING_CHORDS, ADDED_NOTES}},
    {"Keys a Third Apart #1", NEAR, NEW_SOUND, {KEYS_A_THIRD_APART}},
    {"Dominant Preparation #1", NEAR, NEW_SOUND, {DOMINANT_PREPARATION}},
    {"Relative Keys #1", NEAR, NEW_SOUND, {RELATIVE_KEYS}},
    {"Chord Review #22", ALL, LAST_REVIEW,
     {SECONDARY_DOMINANTS, SUSPENDED_SEVENTHS, SEVENTH_PROGRESSIONS}},
    {"Melody Review #16", ALL, SECOND_REVIEW, {GUIDE_TONES, EIGHT_NOTES, MELODY_OVER_CHORDS}},
    {"Changing Key #1", NEAR, NEW_SOUND, {CHANGING_KEY}},
    {"Melody and Bass Line #3", NEAR, NEW_SOUND, {MELODY_AND_BASS_LINE_3}},
    {"Relative Cadences #1", NEAR, NEW_SOUND, {RELATIVE_CADENCES}},
    {"Related Keys #2", ALL, LESSON, {RELATED_KEYS}},
    {"Melody in New Keys #2", ALL, LESSON, {MELODY_IN_NEW_KEYS}},
    {"Bass in New Keys #2", ALL, LESSON, {BASS_IN_NEW_KEYS}},
    {"Pivot Chords #2", ALL, LESSON, {PIVOT_CHORDS}},
    {"Direct Modulation #2", ALL, LESSON, {DIRECT_MODULATION}},
    {"Chord Review #23", ALL, SECOND_REVIEW,
     {ALTERED_NINTHS, TRITONE_SUBSTITUTION, ALTERED_DOMINANTS}},
    {"Keys a Third Apart #2", ALL, LESSON, {KEYS_A_THIRD_APART}},
    {"Dominant Preparation #2", ALL, LESSON, {DOMINANT_PREPARATION}},
    {"Relative Keys #2", ALL, LESSON, {RELATIVE_KEYS}},
    {"Changing Key #2", ALL, LESSON, {CHANGING_KEY}},
    {"Melody and Bass Line #4", ALL, LESSON, {MELODY_AND_BASS_LINE_3}},
    {"Relative Cadences #2", ALL, LESSON, {RELATIVE_CADENCES}},
    {"Song Melody #13", ALL, WHOLE_SONG(120, 1),
     {MELODY_IN_NEW_KEYS, KEYS_A_THIRD_APART, RELATIVE_KEYS}},
    {"Song Dictation #1", ALL, WHOLE_SONG(120, 1),
     {PIVOT_CHORDS, RELATIVE_CADENCES, MELODY_AND_PREPARATION}},

    /* 14. Changes to any key */
    {"Chorus Key Change #1", NEAR, NEW_SOUND, {CHORUS_KEY_CHANGE}},
    {"Chorus Melody #1", NEAR, NEW_SOUND, {CHORUS_MELODY}},
    {"Key Review #4", ALL, FIRST_REVIEW, {TONAL_CENTER, RELATED_KEYS}},
    {"Chorus Chords #1", NEAR, NEW_SOUND, {CHORUS_CHORDS}},
    {"Distant Keys #1", NEAR, NEW_SOUND, {DISTANT_KEYS}},
    {"Chord Review #24", ALL, FIRST_REVIEW, {WALKING_BASS_LINES, CHORD_VOICINGS, PIVOT_CHORDS}},
    {"Changing Bass #1", NEAR, NEW_SOUND, {CHANGING_BASS}},
    {"Chord Review #25", ALL, LAST_REVIEW, {SECONDARY_DOMINANTS_3, MODAL_MIXTURE, SLASH_CHORDS}},
    {"Bass Review #8", ALL, SECOND_REVIEW, {WALKING_BASS, CHROMATIC_LINES, BASS_COUNTERPOINT}},
    {"Dictation Review #7", ALL, FIRST_REVIEW, {MELODY_AND_CADENCE, MELODY_AND_BASS_LINE_3}},
    {"ii-V Melodies #1", NEAR, NEW_SOUND, {II_V_MELODIES}},
    {"Modulating Melody #1", NEAR, NEW_SOUND, {MODULATING_MELODY}},
    {"Modulating Chords #1", NEAR, NEW_SOUND, {MODULATING_CHORDS}},
    {"Tonicization #1", NEAR, NEW_SOUND, {TONICIZATION}},
    {"Modulation #1", NEAR, NEW_SOUND, {MODULATION}},
    {"Melody Review #17", ALL, FIRST_REVIEW, {TWELVE_NOTES, KEYS_A_THIRD_APART, RELATIVE_KEYS}},
    {"Dictation Review #8", ALL, SECOND_REVIEW, {MELODY_AND_HARMONY, MELODY_AND_HARMONY_3}},
    {"Melody Review #18", ALL, SECOND_REVIEW,
     {MELODIC_EXTENSIONS, ALTERED_SCALE, WIDE_RANGE_MELODY}},
    {"Consecutive ii-V #1", NEAR, NEW_SOUND, {CONSECUTIVE_II_V}},
    {"Melody Review #19", ALL, LAST_REVIEW, {MELODY_OVER_DOMINANTS, CHROMATIC_LEAPS, BLUE_NOTES}},
    {"Chorus Key Change #2", ALL, LESSON, {CHORUS_KEY_CHANGE}},
    {"Chorus Melody #2", ALL, LESSON, {CHORUS_MELODY}},
    {"Chorus Chords #2", ALL, LESSON, {CHORUS_CHORDS}},
    {"Distant Keys #2", ALL, LESSON, {DISTANT_KEYS}},
    {"Changing Bass #2", ALL, LESSON, {CHANGING_BASS}},
    {"ii-V Melodies #2", ALL, LESSON, {II_V_MELODIES}},
    {"Modulating Melody #2", ALL, LESSON, {MODULATING_MELODY}},
    {"Modulating Chords #2", ALL, LESSON, {MODULATING_CHORDS}},
    {"Tonicization #2", ALL, LESSON, {TONICIZATION}},
    {"Modulation #2", ALL, LESSON, {MODULATION}},
    {"Consecutive ii-V #2", ALL, LESSON, {CONSECUTIVE_II_V}},
    {"Song Melody #14", ALL, WHOLE_SONG(120, 1),
     {CHORUS_MELODY, II_V_MELODIES, MODULATING_MELODY, TONICIZATION}},
    {"Song Dictation #2", ALL, WHOLE_SONG(120, 1),
     {CHANGING_BASS, MELODY_AND_BASS_THROUGH_A_CHANGE}},

    /* 15. One change after another */
    {"Changing Tonics #1", NEAR, NEW_SOUND, {CHANGING_TONICS}},
    {"Chord Review #26", ALL, LAST_REVIEW, {SECONDARY_II_V, BORROWED_CHORDS, BASS_AND_CHORDS_3}},
    {"Key Review #5", ALL, FIRST_REVIEW, {DIRECT_MODULATION, CHORUS_KEY_CHANGE}},
    {"Chord Review #27", ALL, FIRST_REVIEW,
     {DOMINANT_PREPARATION, RELATIVE_CADENCES, CHORUS_CHORDS}},
    {"Two Key Changes #1", NEAR, NEW_SOUND, {TWO_KEY_CHANGES}},
    {"Bass Through Changes #1", NEAR, NEW_SOUND, {BASS_THROUGH_CHANGES}},
    {"Melody Review #20", ALL, FIRST_REVIEW, {CHORUS_MELODY, II_V_MELODIES, MODULATING_MELODY}},
    {"Dictation Review #9", ALL, LAST_REVIEW, {MELODY_AND_CHORDS, MELODY_AND_BASS_LINE}},
    {"Melody Review #21", ALL, LAST_REVIEW, {BORROWED_NOTES, SIX_NOTE_TURNS, SEQUENCES}},
    {"Chromatic ii-V #1", NEAR, NEW_SOUND, {CHROMATIC_II_V}},
    {"Key Review #6", ALL, SECOND_REVIEW, {TONAL_CENTER, RELATED_KEYS}},
    {"Longer Key Changes #1", NEAR, NEW_SOUND, {LONGER_KEY_CHANGES}},
    {"Three Keys #1", NEAR, NEW_SOUND, {THREE_KEYS}},
    {"Modulating Phrases #1", NEAR, NEW_SOUND, {MODULATING_PHRASES}},
    {"Walking Modulations #1", NEAR, NEW_SOUND, {WALKING_MODULATIONS}},
    {"Combined Dictation #1", NEAR, NEW_SOUND, {COMBINED_DICTATION}},
    {"Chord Review #28", ALL, SECOND_REVIEW, {WALKING_BASS_LINES, CHORD_VOICINGS, PIVOT_CHORDS}},
    {"Dictation Review #10", ALL, SECOND_REVIEW, {MELODY_AND_CADENCE, MELODY_AND_BASS_LINE_3}},
    {"Changing Tonics #2", ALL, LESSON, {CHANGING_TONICS}},
    {"Two Key Changes #2", ALL, LESSON, {TWO_KEY_CHANGES}},
    {"Bass Through Changes #2", ALL, LESSON, {BASS_THROUGH_CHANGES}},
    {"Chromatic ii-V #2", ALL, LESSON, {CHROMATIC_II_V}},
    {"Longer Key Changes #2", ALL, LESSON, {LONGER_KEY_CHANGES}},
    {"Three Keys #2", ALL, LESSON, {THREE_KEYS}},
    {"Modulating Phrases #2", ALL, LESSON, {MODULATING_PHRASES}},
    {"Walking Modulations #2", ALL, LESSON, {WALKING_MODULATIONS}},
    {"Melody Review #22", ALL, SECOND_REVIEW, {TWELVE_NOTES, KEYS_A_THIRD_APART, RELATIVE_KEYS}},
    {"Chord Review #29", ALL, LAST_REVIEW, {NINTHS, PASSING_CHORDS, ADDED_NOTES}},
    {"Combined Dictation #2", ALL, LESSON, {COMBINED_DICTATION}},
    {"Song Melody #15", ALL, WHOLE_SONG(100, 1),
     {TWO_KEY_CHANGES, LONGER_KEY_CHANGES, MODULATING_PHRASES}},
    {"Song Dictation #3", ALL, WHOLE_SONG(100, 1),
     {CHROMATIC_II_V, THREE_KEYS, WALKING_MODULATIONS, COMBINED_DICTATION}},

    /* 16. Songs at first hearing */
    {"Key Review #7", ALL, FIRST_REVIEW, {DISTANT_KEYS, CHANGING_TONICS}},
    {"J-pop Melody #1", ALL, WHOLE_SONG(120, 1), .form = &pop, .format = "M10"},
    {"Bass Review #9", ALL, FIRST_REVIEW, {CHANGING_BASS, BASS_THROUGH_CHANGES}},
    {"Jazz Chords #1", ALL, WHOLE_SONG(120, 1), .form = &jazz, .format = "H4/3"},
    {"Melody Review #23", ALL, LAST_REVIEW, {EIGHT_NOTES, GUIDE_TONES, MELODY_OVER_CHORDS}},
    {"J-pop Dictation #1", ALL, WHOLE_SONG(120, 1), .form = &pop, .format = "M8+H2/4"},
    {"Chord Review #30", ALL, FIRST_REVIEW,
     {MODULATING_CHORDS, CONSECUTIVE_II_V, CHROMATIC_II_V, THREE_KEYS}},
    {"Jazz Melody #1", ALL, WHOLE_SONG(120, 1), .form = &jazz, .format = "M12"},
    {"Chord Review #31", ALL, LAST_REVIEW,
     {ALTERED_DOMINANTS, ALTERED_NINTHS, TRITONE_SUBSTITUTION}},
    {"J-pop Bass #1", ALL, WHOLE_SONG(120, 1), .form = &pop, .format = "B8"},
    {"Melody Review #24", ALL, FIRST_REVIEW, {TONICIZATION, MODULATING_PHRASES}},
    {"Jazz Moving Bass #1", ALL, WHOLE_SONG(120, 1), .form = &jazz, .format = "M6+W2/4"},
    {"Key Review #8", ALL, SECOND_REVIEW, {CHORUS_KEY_CHANGE, DIRECT_MODULATION}},
    {"J-pop Melody #2", ALL, WHOLE_SONG(120, 1), .form = &pop_minor, .format = "M10"},
    {"Dictation Review #11", ALL, FIRST_REVIEW, {MODULATION, COMBINED_DICTATION}},
    {"Jazz Voicings #1", ALL, WHOLE_SONG(120, 1), .form = &jazz, .format = "H2/5"},
    {"Melody Review #25", ALL, SECOND_REVIEW, {CHORUS_MELODY, MODULATING_MELODY, II_V_MELODIES}},
    {"J-pop Key Changes #1", ALL, WHOLE_SONG(120, 1), .form = &pop, .format = "M6+H3/3"},
    {"Chord Review #32", ALL, SECOND_REVIEW,
     {CHORUS_CHORDS, DOMINANT_PREPARATION, RELATIVE_CADENCES}},
    {"Jazz Melody #2", ALL, WHOLE_SONG(120, 1), .form = &jazz_minor, .format = "M12"},
    {"J-pop Chords #1", ALL, WHOLE_SONG(120, 1), .form = &pop, .format = "H3/4"},
    {"Jazz Chord Colors #1", ALL, WHOLE_SONG(120, 1), .form = &jazz, .format = "M4+H3/4"},
    {"Jazz Melody #3", ALL, WHOLE_SONG(120, 1), .form = &jazz_without_mercy, .format = "M10"},
    {"J-pop Chords #2", ALL, WHOLE_SONG(120, 1), .form = &pop_without_mercy, .format = "H4/3"},
    {"Jazz Dictation #1", ALL, WHOLE_SONG(120, 1),
     .form = &jazz_without_mercy, .format = "M8+H2/4"},
    {"Bass Review #10", ALL, LAST_REVIEW, {BASS_COUNTERPOINT, CHROMATIC_LINES, WALKING_BASS}},
    {"J-pop Melody #3", ALL, WHOLE_SONG(120, 1), .form = &pop_without_mercy, .format = "M12"},
    {"Jazz Bass #1", ALL, WHOLE_SONG(120, 1), .form = &jazz_without_mercy, .format = "B8"},
    {"J-pop Moving Bass #1", ALL, WHOLE_SONG(120, 1),
     .form = &pop_without_mercy, .format = "M6+W2/4"},
    {"Jazz Melody #4", ALL, WHOLE_SONG(120, 1), .form = &jazz_minor_changes, .format = "M10"},
    {"J-pop Voicings #1", ALL, WHOLE_SONG(120, 1), .form = &pop_without_mercy, .format = "H2/5"},
    {"Jazz Key Changes #1", ALL, WHOLE_SONG(120, 1),
     .form = &jazz_in_three_keys, .format = "M6+H3/3"},
    {"J-pop Melody #4", ALL, WHOLE_SONG(120, 1), .form = &pop_minor_changes, .format = "M12"},
    {"Dictation Review #12", ALL, LAST_REVIEW, {MELODY_AND_HARMONY, MELODY_AND_HARMONY_3}},
    {"Jazz Chords #2", ALL, WHOLE_SONG(120, 1), .form = &jazz_without_mercy, .format = "H3/4"},
    {"Melody Review #26", ALL, LAST_REVIEW,
     {ALTERED_SCALE, MELODIC_EXTENSIONS, WIDE_RANGE_MELODY}},
    {"J-pop Chord Colors #1", ALL, WHOLE_SONG(120, 1),
     .form = &pop_in_three_keys, .format = "M4+H3/4"},
#endif
};

int subject_count(const struct Lesson *lesson)
{
    int count = 0;
    while (count < MAX_SUBJECTS && lesson->subjects[count]) count++;
    return count;
}

const struct Subject *subject_in(const struct Lesson *lesson, int slot)
{
    if (lesson->kind == DUET) slot /= 2;
    return &subjects[lesson->subjects[slot % subject_count(lesson)]];
}

const char *degree_choices(const struct Lesson *lesson)
{
    if (lesson->kind != SUBJECT && lesson->kind != SOLO) return "";
    const char *line = subject_in(lesson, 0)->line;
    if (!line || *line != '*') return "";
    line++;
    if (!*line) return "1234567";
    size_t n = strspn(line, "1234567");
    if (n >= 2 && !line[n]) return line;
    if (lesson->kind == SOLO && n >= 2 && !strncmp(line + n, " *", 2) &&
        strlen(line + n + 2) == n && !strncmp(line, line + n + 2, n))
        return line + n + 2;
    return "";
}

static int models(const struct Subject *subject)
{
    const char *examples = subject->example_line ? subject->example_line : subject->example_harmony;
    return examples ? count_parts(text_in_mode(examples, 0), ';') : 1;
}

const struct Subject *example_subject(const struct Lesson *lesson, int *number)
{
    const struct Subject *subject = subject_in(lesson, lesson->new_subject - 1);
    if (subject->single) {
        const struct Subject *single = &subjects[subject->single];
        int count = models(single);
        if (*number < count) return single;
        *number -= count;
    }
    return subject;
}

int example_count(const struct Lesson *lesson)
{
    if (!lesson->new_subject) return 0;
    const struct Subject *subject = subject_in(lesson, lesson->new_subject - 1);
    return models(subject) + (subject->single ? models(&subjects[subject->single]) : 0);
}

struct Format format_in(const struct Lesson *lesson, int slot)
{
    return read_format(lesson->form ? lesson->format : subject_in(lesson, slot)->format);
}

static int parts_in(const struct Lesson *lesson, int slot)
{
    struct Format format = format_in(lesson, slot);
    return has_two_parts(&format) ? 2 : 1;
}

int rounds_in(const struct Lesson *lesson, int slot)
{
    if (lesson->kind == DUET) return 1;
    int has_pair = lesson->kind == REVIEW && subject_in(lesson, slot)->traits & IN_PAIRS;
    return parts_in(lesson, slot) * (has_pair ? 2 : 1);
}

int phrase_of_round(const struct Lesson *lesson, int slot, int round)
{
    return round / parts_in(lesson, slot);
}

int is_second_part(const struct Lesson *lesson, int slot, int round)
{
    if (lesson->kind == DUET) return slot % 2;
    return round % parts_in(lesson, slot);
}
