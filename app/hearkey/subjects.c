/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "subjects.h"

/* Any chord of the key. */
#define ANY "1|2|3|4|5|6|7"

#define SEVENTH_EXAMPLES "(1 4) 57 (1) ; (1) 4M (5 1) // (1 4) 57 (1) ; (1) 4m7 (5j 1)"

/* A degree of the key with its third. */
#define DYADS "1:3|2:3|3:3|4:3|5:3|6:3|7:3"

/* One digit for each neighboring scale degree. */
#define CONTRAST(count, line, degrees, plan) \
    .focus = {line, "*" degrees, count, sizeof(degrees) - 1}, .note_plan = plan
/* Each pattern offers the inflection in the learner's own part.
 * In other slots either neighbor can still come up. */
#define INFLECTED(first, second) \
    .note_plan = INFLECTED_LINES, .focus = {.line = first, .comparison = second}
/* The final note must be able to settle over the applied or borrowed
 * chord. Allow a wider step after either kind of comparison. */
#define OVER_CHORD(start, note, ending) \
    start " / " note " 2 234 ; " start " / 234 " note " " ending
#define CHORD_COMPARISONS(start) \
    INFLECTED(OVER_CHORD(start, "o'", "234"), OVER_CHORD(start, "o", "234"))
#define RE_FA CONTRAST(2, "*24", "135", FIVE_WITH_NEIGHBORS)
#define LA_TI CONTRAST(2, "*67", "15", SHARED_REGISTERS)

/* Chords for a way from home and back to it. */
#define HOME "1|6|3"
#define AWAY "4|2|6"
#define TENSE "5|3|7"

/* The key is left for one of these. */
#define ANY_KEY ">0,1,2,3,4,5,6,7,8,9,10,11"
#define OTHER_KEY ">1,2,3,4,5,6,7,8,9,10,11"
#define NEAR_KEY ">0,:4,:5,r"

/* The music confirms where it is, over any bass, and ends with a note that does not tell. */
#define CONFIRM "2|3^?|4|6 5j^? 1^?"
#define TAIL "0"

/* A chord that leads home in one of the two ways that share its tension. */
#define TO_HOME "57|b27"

/* Each position of a single seventh includes tonic, predominant and dominant choices. */
#define SEVENTHS(second) \
    "(1) 4*! (5j 1) ; (1 4) 57! (1) ; (1) " second " (5j 1) ; (4 5j) 1*! (4) ;" \
    " (1) 6*! (4 5j) ; (1) 57! (1 4) ; (1 4) " second " (5j) ; (5j) 1*! (4 5j) ; (1 4) 6*! (5j)"
#define HOME_II_V "2h! 5a? /1 (4) ; 2h! b2a? /1 (4) ;"
#define DOMINANT_EXTENSIONS "57.#11|57.b13|57.13"

/* Of two chords in minor the bass is held, and of two it moves. */
#define SLASHES "(1) 4^5|7^5|5s7 5s7! (1) ; (4) 4^5|7^5|5s7 /1 (4)"

#define MAJOR_PAIR "2m7? 57? (1) ; 4*? 3a? (6)"
#define MINOR_TO_THREE "4*? 77? (3)"
#define MINOR_TO_ONE "6*? 5a? (1)"
#define EARLIER_MINOR_PAIR MINOR_TO_THREE " ; " MINOR_TO_ONE
#define CHORDS_UNDER_A_MELODY MAJOR_PAIR " // " EARLIER_MINOR_PAIR

/* Keep the same thirteenth over three different ninths. */
#define UNDER_TOP(root) root "7.b9.13|" root "7.9.13|" root "7.#9.13"
#define NINTH_UNDER_TOP UNDER_TOP("5") " (1)"
#define SINGLE_EXTENSIONS(follow) \
    "(1) 57? (1) ; (4) 1*? (4) ; (1) 2m7? " follow " ; (1) 4*? (5j) ; (1) " NINTH_UNDER_TOP
#define WITH_TOP(pair) pair " ; 1*? " NINTH_UNDER_TOP
/* Cross both preparations with both dominants in each mode. */
#define MORE_CADENCES(preparation, dominant) \
    " ; 2h? " dominant " (1) ; 2h? 5s7? (1) ; " preparation " 5s7? (1)"

/* Each change is confirmed before or after the chord that is asked for. */
#define TWO_CHANGES \
    "1|6|4 " OTHER_KEY " (5j) 1 (5j 1) " OTHER_KEY " 1|5j|6 (5j 1) ; 1|6|4 " OTHER_KEY \
    " 1|4|2 (5j 1) " OTHER_KEY " (5j) 1 (5j 1)"

#define TRIADS_ON_ANY_BASS "1^? 4^? 5^? ; 6^? 2^? 5^? ; 4^? 5^? 1^?"
#define TWO_TRIADS_OF_A_SONG "1 4 ; 4 5 ; 5 1 ; 1 6 ; 6 2 ; 2 5"

const struct Subject subjects[SUBJECTS] = {
#ifdef HEARKEY_SHORT_COURSE
    [DO_MI_SOL] = {"M1", MAJOR_KEYS, "*135", "1", .focus = {.line = "135"}},
    [LOW_DO_MI_SOL] = {"B1", MAJOR_KEYS, "*135", "1", .focus = {.line = "135"}},
    [LOW_FIVE] = {"B1", MAJOR_KEYS, "*12345", "1", .focus = {.line = "24"}},
    [UPPER_FIVE] = {"M1", MAJOR_KEYS, "*12345", "1", .focus = {.line = "24"}},
    [UPPER_SEVEN] = {"M1", MAJOR_KEYS, "*", "1", .focus = {.line = "67"}},
    [LOW_SEVEN] = {"B1", MAJOR_KEYS, "*", "1", .focus = {.line = "67"}},
    [TRIAD_PAIRS] = {"M2", MAJOR_KEYS, "*135 *135", "1", .focus = {.line = "135"}},
    [LOW_TRIAD_PAIRS] = {"B2", MAJOR_KEYS, "*135 *135", "1", .focus = {.line = "135"}},
    [FIVE_NOTE_PAIRS] = {"M2", MAJOR_KEYS, "*12345 *12345", "1", .focus = {.line = "24"}},
    [LOW_FIVE_NOTE_PAIRS] = {"B2", MAJOR_KEYS, "*12345 *12345", "1", .focus = {.line = "24"}},
    [OVER_PEDAL] = {"M2", MAJOR_KEYS, "* 23456", "1", .traits = PEDAL},
    [UNDER_HELD_NOTE] = {"B2", MAJOR_KEYS, "* 23456", "1", .lead = "*", .traits = BARE},
    [UNDER_TRIAD] = {"B2", MAJOR_KEYS, "* 23456", "1^?|4^?|5^?"},
    [LOW_WIDE_PAIR] = {"B2", MAJOR_KEYS, "* 5678", "1", .lead = "*", .traits = BARE},
    [LOW_PAIR_IN_KEYS] = {"B2", ALL_KEYS, "* / 2345678", ANY " " ANY},
    [FIRST_CHROMATIC_PAIR] = {"M2", MAJOR_KEYS, "*x z", "1", .note_plan = SHORT_CHROMATIC_LINES},
    [FIRST_CHROMATIC_TRIO] = {"M3", MAJOR_KEYS, "*x z z", "1|4|5|6", .note_plan = SHORT_CHROMATIC_LINES},
    [STEPWISE_LINE] = {"M3", ALL_KEYS, "* 2 2", ANY},
    [FIRST_BASS_PROGRESSION] = {"B3", ALL_KEYS, 0,
        "1^? 4^? 5^? ; 6^? 2^? 5^? ; 1^? 5^? 6^?"},
    [FIRST_MINOR_BASS] = {"B3", MINOR_KEYS, 0,
        "1^? 4^? 5^? =inversion ; 3^? 2^? 5^? =inversion ; 6^? 5^? 4^? =inversion"},
    [FIRST_DUET] = {"M3+B2", MAJOR_KEYS, "* 23 23",
        "1^? 4^? ; 4^? 5^? ; 5^? 1^?", .traits = PEDAL},
    [MINOR_DUET] = {"M3+B3", MINOR_KEYS, "* 23 345 ; * 345 23",
        "1^? 4^? 5^? ; 6^? 2^? 5^? ; 4^? 5^? 1^?", .traits = PEDAL},
    [TRIAD_DUET] = {"M4+H2/3", ALL_KEYS, "* 23 / 23 23", "/4 /5 (1) ; /6 /4 (5) ; /1 /4 (5)"},
    [SEVENTH_DUET] = {"M4+H1/3", ALL_KEYS, "* 23 23 23", "(1) 57! (1) ; (1) 4*! (5) ; (1) 2*! (5)"},
    [CHANGING_BASS_DUET] = {"M6+B3", ALL_KEYS, "* 23 / 23 23 / 23 23", "1^? 4^? >0,:4,:5,r 5^? ; 6^? 2^? >0,:4,:5,r 1^?"},
#endif

    /* 1. One and two notes in C */
    [SCALE_DEGREES_1] = {"M1", MAJOR_KEYS, "*135", "1", .traits = COMMON_HOME,
        .example_line = "*3 ; *5", .note_plan = TWO_CALLS},
    [LOW_NOTES_1] = {"B1", MAJOR_KEYS, "*135", "1", .lead = "*246", .traits = BARE | COMMON_HOME,
        .example_line = "*3 ; *5", .note_plan = TWO_CALLS},
    [SCALE_DEGREES_2] = {"M1", MAJOR_KEYS, "*12345", "1|5", .traits = COMMON_HOME,
        .example_line = "*4", RE_FA},
    [LOW_NOTES_2] = {"B1", MAJOR_KEYS, "*12345", DYADS, RE_FA},
    [SCALE_DEGREES_3] = {"M1", MAJOR_KEYS, "*", "1", .traits = PEDAL | COMMON_HOME,
        .example_line = "*6", LA_TI},
    [BASS_NOTES_1] = {"B1", MAJOR_KEYS, "*", DYADS, .traits = COMMON_HOME,
        .example_line = "*7", LA_TI},
    [SECONDS_TO_FOURTHS_1] = {"M2", MAJOR_KEYS, "* 234", "1", .traits = DEALT},
    [BASS_NOTES_2] = {"B1", MAJOR_KEYS, 0, "1^? ; 4^? ; 5^?"},
    [SECONDS_TO_FOURTHS_2] = {"M2", MAJOR_KEYS, "* 234", "4|5", .traits = DEALT},
    [BASS_MOTION_1] = {"B2", MAJOR_KEYS, "* 234", DYADS, .traits = DEALT},
    [SECONDS_TO_FOURTHS_3] = {"M2", MAJOR_KEYS, "* / 234", "1 4 ; 4 1", .traits = DEALT},
    [LOW_NOTES_3] = {"B1", MAJOR_KEYS, "*", "1", .lead = "* 234"},
    [SECONDS_TO_FOURTHS_4] = {"M2", MAJOR_KEYS, "* / 234", "5 1 ; 1 5", .traits = DEALT},
    [BASS_MOTION_2] = {"B2", MAJOR_KEYS, "* / 234", "1 4 ; 5 1", .traits = DEALT},
    [SECONDS_TO_FOURTHS_5] = {"M2", MAJOR_KEYS, "* 234", "1", .traits = DEALT | LINE_ABOVE},
    [BASS_NOTES_3] = {"B1", MAJOR_KEYS, 0,
        "1^? ; 2^? ; 3^? ; 4^? ; 5^? ; 6^? ; 7^?", .lead = "*c 23"},
    [SECONDS_TO_FOURTHS_6] = {"M2", MAJOR_KEYS, "* / 234", "6 4 ; 2 5", .traits = DEALT},
    [BASS_MOTION_3] = {"B2", MAJOR_KEYS,
        "* / 234", "1 5 ; 4 1", .lead = "* / 1234", .traits = DEALT},
    [SECONDS_TO_FOURTHS_7] = {"M2", MAJOR_KEYS, "* / 234", ANY " " ANY, .traits = DEALT | OFFBEAT},
    [FOURTHS_TO_SIXTHS_1] = {"M2", MAJOR_KEYS, "* 456", "1", .traits = DEALT},
    [BASS_MOTION_4] = {"B2", MAJOR_KEYS, "* 456", "1", .traits = DEALT},
    [FOURTHS_TO_SIXTHS_2] = {"M2", MAJOR_KEYS, "* 456", "4|5", .traits = DEALT},
    [TWO_NOTES_1] = {"M2", MAJOR_KEYS, "* 23456", "1|4|5", .traits = DEALT},
    [FOURTHS_TO_SIXTHS_3] = {"M2", MAJOR_KEYS, "* / 456", "1 4 ; 4 1", .traits = DEALT},
    [BASS_MOTION_5] = {"B2", MAJOR_KEYS, "* / 456", "1 4 ; 5 1", .traits = DEALT},
    [FOURTHS_TO_SIXTHS_4] = {"M2", MAJOR_KEYS, "* / 456", "2 5 ; 5 1", .traits = DEALT},
    [TWO_NOTES_2] = {"M2", MAJOR_KEYS, "* / 23456", "6 4 ; 2 5", .traits = DEALT | LINE_ABOVE},
    [FOURTHS_TO_SIXTHS_5] = {"M2", MAJOR_KEYS, "* / 456", "1 5^7 ; 4 1^3 ; 6 5", .traits = DEALT},
    [BASS_MOTION_6] = {"B2", MAJOR_KEYS,
        "* / 456", "1 5 ; 4 1", .lead = "* 23 / 23", .traits = DEALT},
    [FOURTHS_TO_SIXTHS_6] = {"M2", MAJOR_KEYS,
        "* / 456", "1 4 ; 6 2 ; 5 1", .traits = DEALT | BROKEN},
    [BASS_MOTION_7] = {"B2", MAJOR_KEYS, "* / 23456", "1 6 (4 5) ; (1 6) 4 5", .traits = DEALT},
    [FOURTHS_TO_SIXTHS_7] = {"M2", MAJOR_KEYS, "* / 456", ANY " " ANY, .traits = DEALT | OFFBEAT},
    [TWO_NOTES_3] = {"M2", MAJOR_KEYS,
        "* / 23456", "1 5 (6 4) ; (1) 5 6 (4) ; (1 5) 6 4", .traits = DEALT},

    /* 2. New keys, minor and wider distances */
    [SCALE_DEGREES_4] = {"M1", MAJOR_KEYS, "*", "1|4|5"},
    [TWO_NOTES_4] = {"M2", MAJOR_KEYS, "* 23456", "1|4", .traits = DEALT},
    [BASS_MOTION_8] = {"B2", MAJOR_KEYS, "* / 23456", ANY " " ANY, .traits = DEALT},
    [FINDING_THE_TONIC_1] = {"K1", MAJOR_KEYS, 0, "1^? 4|2 5^? 1^? " TAIL},
    [TWO_NOTES_5] = {"B2", MAJOR_KEYS, "* / 23456", "2 5 ; 5 1", .traits = DEALT},
    [SCALE_DEGREES_5] = {"M1", MAJOR_KEYS, "*", ANY " (" ANY ")"},
    [BASS_MOTION_9] = {"B2", MAJOR_KEYS,
        "* / 23456", ANY " " ANY, .lead = "* 23 / 23", .traits = DEALT},
    [TWO_NOTES_6] = {"M2", MAJOR_KEYS, "* / 23456", "(4) 5 1 (4)", .traits = DEALT},
    [FINDING_THE_TONIC_2] = {"K1", MAJOR_KEYS, 0, "4|2 5^? 1^? 6|3|4 " TAIL},
    [MINOR_SCALE_1] = {"M1", MINOR_KEYS, "*", "1|4|5",
        .example_line = "*5 ; *6"},
    [BASS_MOTION_10] = {"B2", MINOR_KEYS, "* / 23456", "1 4 ; 4 5 ; 5 1", .traits = DEALT},
    [TWO_NOTES_7] = {"M2", MINOR_KEYS, "* 23456", "1|4|5", .traits = DEALT},
    [SCALE_DEGREES_6] = {"M1", MAJOR_KEYS, "*", "1|6|4|5"},
    [FIFTHS_TO_OCTAVES_1] = {"M2", MAJOR_KEYS, "* 5678", "1", .traits = DEALT},
    [BASS_MOTION_11] = {"B2", MAJOR_KEYS,
        "* / 23456", "1 4 ; 6 2 ; 5 1", .traits = DEALT | BROKEN},
    [FIFTHS_TO_OCTAVES_2] = {"B2", MAJOR_KEYS, "* 5678", "4|5", .traits = DEALT},
    [MINOR_SCALE_2] = {"B1", MINOR_KEYS, "*", "1|4|5|6"},
    [FIFTHS_TO_OCTAVES_3] = {"M2", MINOR_KEYS, "* 5678", "1|4", .traits = DEALT},
    [BASS_MOTION_12] = {"B2", ALL_KEYS, "* / 45678", ANY " " ANY, .traits = DEALT},
    [SCALE_DEGREES_7] = {"M1", MAJOR_KEYS, "*", ANY " (" ANY ")"},
    [FIFTHS_TO_OCTAVES_4] = {"B2", MAJOR_KEYS, "* / 5678", "5 1 ; 1 5", .traits = DEALT},
    [BASS_MOTION_13] = {"B2", MAJOR_KEYS, "* / 2345678", "1 6 (4 5) ; (1 6) 4 5", .traits = DEALT},
    [FIFTHS_TO_OCTAVES_5] = {"M2", MAJOR_KEYS, "* 5678", "1", .traits = DEALT | LINE_ABOVE},
    [SCALE_DEGREES_8] = {"M1", MAJOR_KEYS, "*", "1|6|4|5"},
    [FIFTHS_TO_OCTAVES_6] = {"B2", MAJOR_KEYS,
        "* / 5678", ANY " " ANY, .traits = DEALT | LINE_ABOVE},
    [MINOR_SCALE_3] = {"M1", MINOR_KEYS, "*", "1|4|5|6"},
    [BASS_MOTION_14] = {"B2", ALL_KEYS,
        "* / 2345678", ANY " " ANY, .lead = "* 23 / 23", .traits = DEALT},
    [FIFTHS_TO_OCTAVES_7] = {"M2", ALL_KEYS, "* / 5678", ANY " " ANY, .traits = DEALT},
    [FINDING_THE_TONIC_3] = {"K1", ALL_KEYS, 0, "4|2 5j^? 1^? 4|6 " TAIL, .traits = IN_PAIRS},

    /* The later lessons of Two Notes */
    [TWO_NOTES_8] = {"M2", ALL_KEYS, "* / 2345678", ANY " " ANY, .traits = DEALT},
    [TWO_NOTES_9] = {"M2", ALL_KEYS, "* / 2345678", "(1) 4 5 (1)", .traits = DEALT | BROKEN},
    [TWO_NOTES_10] = {"M2", MINOR_KEYS, "* / 2345678", "5 1 ; 4 1", .traits = DEALT | LINE_ABOVE},
    [TWO_NOTES_11] = {"M2", ALL_KEYS, "* / 2345678", ANY " " ANY, .traits = DEALT | LINE_ABOVE},
    [TWO_NOTES_12] = {"M2", ALL_KEYS,
        "* / 2345678", "1 6 (4 5) ; (1) 6 4 (5) ; (1 6) 4 5", .traits = DEALT | OFFBEAT},
    [TWO_NOTES_13] = {"M2", ALL_KEYS, "* / 2345678", ANY " " ANY, .traits = DEALT},
    [TWO_NOTES_14] = {"M2", ALL_KEYS, "* / 2345678", "1 (4) 5", .traits = DEALT | LINE_ABOVE},

    /* 3. Three notes and two parts */
    [THREE_NOTES] = {"M3", ALL_KEYS, "* 23 23", ANY},
    [BASS_IN_TRIADS] = {"B3", ALL_KEYS, 0, TRIADS_ON_ANY_BASS},
    [CHROMATIC_NOTES] = {"M4", MAJOR_KEYS, "*x z z z", "1",
        .example_line = "*3 *3 *b3 *3", .single = SINGLE_CHROMATIC_NOTE,
        .note_plan = FREE_ENDING},
    [SINGLE_CHROMATIC_NOTE] = {"M1", MAJOR_KEYS, "*x", "1", .traits = COMMON_HOME,
        .example_line = "*b3 ; *#4 ; *b7", CONTRAST(3, "*x'", "234567", SHUFFLED_CONTRASTS)},
    [TWO_PART_HARMONY] = {"H1/2", MAJOR_KEYS, 0,
        "(1 5) 1:3|1:4|1:5 (5) ; (1 5) 4:3|4:4|4:5 (5) ; (1 4) 5:3|5:4|5:5 (1)",
        .traits = IN_PAIRS},
    [LEAPS] = {"M3", ALL_KEYS, "* 345 23 ; * 23 345", ANY},
    [LOWERED_DEGREES] = {"M1", MAJOR_KEYS, "*X", "1|4|5",
        .example_line = "*b2 ; *b6", CONTRAST(2, "*b26", "1256", SHUFFLED_CONTRASTS)},
    [MINOR_CADENCES] = {"B3", MINOR_KEYS, 0, "4^? 5^? 1^? ; 2^? 5^? 6^? ; 5^? 4^? 1^?"},
    [CHORD_TONES] = {"M3", ALL_KEYS, "*c d d ; *c 2 R ; *c d 2", ANY},

    /* 4. Triads, minor and notes between */
    [CHROMATIC_NEIGHBORS] = {"M4", MAJOR_KEYS, "*x z z z", "1|4|5|6",
        .example_line = "*3 *4 *3 *b3 ; *b3 *4 *3 *3",
        .pair = SONG_CHROMATIC_PAIR, .note_plan = CHANGING_CHORDS},
    [NEIGHBOR_TRIO] = {"M3", MAJOR_KEYS, "*x 23 x", "1|4|5|6",
        .example_line = "*3 *4 *b3 ; *b3 *4 *3", .focus = {.line = "*x 23 x' ; *x' 23 x"},
        .pair = SONG_CHROMATIC_PAIR, .note_plan = SHARED_SCALE_TONE},
    [SONG_CHROMATIC_PAIR] = {"M2", MAJOR_KEYS, "* x ; *x 23", "1|4|5|6",
        .focus = {.line = "* x' ; *x' 23"}},
    [BASS_PROGRESSIONS] = {"B4", ALL_KEYS, 0,
        "1^? 4^? 5^? 1^? ; 1^? 4^? 5^? 6^? ; 6^? 2^? 5^? 1^? ; 1^? 6^? 2^? 5^?"},
    [TRIADS] = {"H1/3", MAJOR_KEYS, 0,
        "(1) 4! (5 1) ; (1 4) 5! (1) ; (1) 6! (4 5) ; (1) 2! (5 1) ; (1) 3! (4 5) ;"
        "(4 5) 1! (4) ; (1 4) 7! (1)", .traits = IN_PAIRS},
    [WIDE_LEAPS] = {"M3", ALL_KEYS, "* 678 23 ; * 23 678", ANY},
    [MINOR_BASS] = {"B4", MINOR_KEYS, 0,
        "1^? 4^? 5^? 1^? =inversion ; 3^? 2^? 5^? 6^? =inversion ; 6^? 5^? 4^? 1^? =inversion"},
    [MINOR_LEADING_TONE] = {"M3", MINOR_KEYS, "*l 23 l", "1|4|6",
        .example_line = "*#7", .pair = SONG_LEADING_PAIR, .note_plan = MINOR_SEVENTHS},
    [SONG_LEADING_PAIR] = {"M2", MINOR_KEYS, "* l ; *l 23", "1|4|6"},
    [MELODIC_EMBELLISHMENT] = {"M3", MAJOR_KEYS, "*c s > ; *c s <", "1|4|5|6"},

    /* 5. Inversions and four notes */
    [FOUR_NOTES] = {"M4", ALL_KEYS, "* 23 / 23 23", HOME " " AWAY},
    [INVERSIONS] = {"H1/3", MAJOR_KEYS, 0,
        "(1 4) /1 (5) ; (1 4) /2 (5) ; (1 5) /3 (4) ; (1 5) /4 (5) ; (1 4) /5 (1) ;"
        "(1 5) /6 (4) ; (1 4) /7 (1)", .traits = IN_PAIRS,
        .example_harmony = "(1 4) 5^7 (1) ; (1 4) 1^5 (5)"},
    [PENTATONIC_MELODY] = {"M4", MAJOR_KEYS, "*p p / p p", "4 5 ; 5 4"},
    [MINOR_SCALE_FORMS] = {"M2", MINOR_KEYS, "*f 23 ; * f ; *f l ; *l f", "1^?",
        .example_line = "*#6",
        .note_plan = PAIRED_SIXTHS,
        .focus = {.line = "*#6 *7 ; *#6 *#7 ; *7 *#6 ; *#7 *#6",
                  .comparison = "*6 *7 ; *6 *#7 ; *7 *6 ; *#7 *6"}},
    [BASS_INVERSIONS] = {"B4", ALL_KEYS, 0, "1^? 5^? 6^? 4^? ; 4^? 5^? 3^? 6^? ; 6^? 4^? 1^? 5^?"},
    [DIMINISHED_TRIADS] = {"H1/3", ALL_KEYS, 0,
        "(1 4) 7o|7m|7s (1) // (1) 2o|2m|2s (5j 1)", .traits = IN_PAIRS,
        .example_harmony = "(1 4) 7o (1) // (1) 2o (5j 1)"},
    [MINOR_MELODY] = {"M3", MINOR_KEYS, "* f l ; *l f 23 ; *f 23 l", "1^?|4",
        INFLECTED("* f' l ; *l f' 23 ; *f' 23 l", "* f l' ; *l' f 23 ; *f 23 l'")},
    [TWO_TRIADS] = {"H2/3", ALL_KEYS, 0,
        "(1) /4 /5 (1) ; (1) /6 /4 (5) ; (4) /5 /1 (4) ; (4) /7 /1 (5)"},
    [BASS_UNDER_A_MELODY] = {"B4", ALL_KEYS, 0,
        "1^? 2^? 5^? 1^? ; 6^? 4^? 5^? 3^? ; 4^? 1^? 2^? 5^?",
        .lead = "* 23 / 23 23 / 23 23 / 23"},

    /* 6. Sevenths and longer progressions */
    [FOUR_NOTE_LEAPS] = {"M4", ALL_KEYS,
        "* 45678 / 23 23 ; * 23 / 45678 23 ; * 23 / 23 45678", HOME " " AWAY},
    [SEVENTH_CHORDS] = {"H1/3", ALL_KEYS, 0,
        SEVENTHS("2*!"),
        .note_plan = CHORD_CHOICES, .earlier_harmony =
        "(1) 4*! (5j 1) ; (1 4) 57! (1) ; (1) 2*! (5j 1) ; (4 5j) 1*! (4) ; (1) 6*! (4 5j)",
        .traits = IN_PAIRS,
        .example_harmony = SEVENTH_EXAMPLES},
    [CHROMATIC_PAIRS] = {"M2", ALL_KEYS, "* X ; *X 23", ANY, .traits = IN_PAIRS,
        .example_line = "* X' ; *X' 23", .note_plan = OUTSIDE_PAIRS},
    [BASS_BY_STEP] = {"B4", ALL_KEYS, 0,
        "1^? 5^? 6^? 4^? =steps ; 4^? 1^? 2^? 5^? =steps ; 6^? 3^? 4^? 1^? =steps ;"
        "1^? 2^? 3^? 4^? =steps ; 4^? 3^? 2^? 5^? =steps"},
    [SUSPENSIONS] = {"M4", ALL_KEYS, "*c 23 h / w", "4|2|6 5|3|1", .traits = IN_PAIRS,
        .example_line = "*c 23 h / w'"},
    [THREE_TRIADS] = {"H3/3", ALL_KEYS, 0,
        "/1 /4 /5 (1) ; /6 /4 /5 (1) ; /4 /3 /6 (4) ; /5 /1 /4 (1)"},
    [BROKEN_CHORDS] = {"M4", ALL_KEYS,
        "*c d / c 12 ; *c 12 / c d ; *c d / 2 R ; *c d d / c", HOME " " AWAY, .traits = IN_PAIRS},
    [FULL_SEVENTH_CHORDS] = {"H1/4", ALL_KEYS, 0,
        SEVENTHS("2m7!"),
        .note_plan = CHORD_CHOICES, .earlier_harmony =
        "(1) 4*! (5j 1) ; (1 4) 57! (1) ; (1) 2m7! (5j 1) ; (4 5j) 1*! (4) ; (1) 6*! (4 5j)",
        .traits = IN_PAIRS,
        .example_harmony = SEVENTH_EXAMPLES},
    [FINDING_THE_TONIC_4] = {"K1", ALL_KEYS, 0,
        "4|2|1^3 5j^? 1|6|4 2|4|5j " TAIL, .traits = IN_PAIRS,
        .example_harmony = "4 5j 6 4 " TAIL},
    [TWO_SEVENTH_CHORDS] = {"H2/3", ALL_KEYS, 0,
        "(1) 2*! 57! (1) ; (1) 6*! 2*! (5j) ; (5j) 1*! 6*! (5j) ; (1) 4*! 3*! (6)"},

    /* 7. ii–V–I and five notes */
    [SEVENTH_ARPEGGIOS] = {"M4", ALL_KEYS,
        "*c d d d ; *c d 2 R ; *c 2 R d", "1M|17|1m7 ; 4M|47|4m7 ; 5M|57|5m7", .traits = IN_PAIRS},
    [SEVENTH_QUALITIES] = {"H1/4", ALL_KEYS, 0,
        "(1) 2h! (5j 1) ; (1 4) 7h!|2h! (1) ; (1) #4h! (5 1) ; (1) #1h! (2 5) ; (1 2) #4h! (5) //"
        "(1) 2h! (5j 1) ; (1 4) #7h!|2h! (1) ; (1) #4h! (5j 1) ; (1) #6h! (6 5j) ; (1 2) #4h! (5j)",
        .note_plan = CHORD_CHOICES, .roots_harmony =
        "(1) 2h! (5j 1) ; (1 4) 7h!|2h! (1) ; (1) #4h! (5 1) ; (1) #1h! (2 5) // (1) 2h! (5j 1) ;"
        " (1 4) #7h!|2h! (1) ; (1) #4h! (5j 1) ; (1) #6h! (6 5j)", .earlier_harmony =
        "(1) 2h! (5j 1) ; (1 4) 7h! (1) ; (1) #4h! (5 1) ; (1) #1h! (2 5) // (1) 2h! (5j 1) ;"
        " (1 4) #7h! (1) ; (1) #4h! (5j 1) ; (1) #6h! (6 5j)", .traits = IN_PAIRS,
        .example_harmony = "(1 4) 7h (1) ; (1) #4o7 (5 1) // (1) 2h (5j 1) ; (1 4) #7o7 (1)"},
    [CHROMATIC_BASS] = {"B4", ALL_KEYS, 0, "1^5|1^6|1^7 1^6|1^b7|1^7 1^7|1|1^2 1|1^2|1^3 =run ;"
        "1^3|1^2|1 1^2|1^b2|1 1^7|1^b7|1 1^b7|1^6|1^5 =run ;"
        "4^1|4^2|4^3 4^2|4^b3|4^3 4^3|4|4^5 4|4^5|4^6 =run //"
        "1^5|1^6|1^7 1^#6|1^6|1^7 1^7|1^#7|1 1|1^2|1^3 =run ;"
        "1^3|1^2|1 1^2|1^b2|1 1^7|1^#7|1 1^7|1^6|1^5 =run ;"
        "4^1|4^2|4^3 4^2|4^#3|4^3 4^#3|4|4^5 4|4^5|4^6 =run",
        .example_harmony = "1 1^7 1^b7 1^6 // 1 1^#7 1^7 1^#6"},
    [FOUR_TRIADS] = {"H4/3", ALL_KEYS, 0, "/1 /5 /6 /4 ; /4 /5 /3 /6 ; /1 /3 /4 /5"},
    [CHROMATIC_MELODY] = {"M4", ALL_KEYS, "*X 2 / 23 2 ; * X / 2 23 ; * 23 / X 2 ;"
        "*c s > / 23 ; *c s < / 23 ; *c s / < 23", HOME " " AWAY, .traits = IN_PAIRS,
        .example_line = "* X' / 2 23",
        INFLECTED("*X' 2 / 23 2 ; * X' / 2 23 ; * 23 / X' 2", 0)},
    [MAJOR_II_V_I] = {"H3/3", MAJOR_KEYS, 0, "2*! 57 1*! ; 2*! 57 6*!",
        .example_harmony = "2m7 57 1M"},
    [FIVE_NOTES] = {"M5", ALL_KEYS, "* 23 / 23 34 23 ; * 34 23 / 23 23", HOME " " AWAY},
    [MELODY_OVER_II_V_I] = {"M5", MAJOR_KEYS, "* j / 23 j / j", "2* 57 1*", .traits = IN_PAIRS},
    [SEVENTH_INVERSIONS] = {"H2/4", ALL_KEYS, 0,
        "(1) /3 /4 (5) ; (1) /7 /1 (4) ; (4) /2 /5 (1) ; (4) /6 /3 (4)",
        .example_harmony = "(4) 57^7 1M (4) // (4) 57^#7 1m7 (4)"},
    [MELODY_AND_BASS] = {"M4+B3", ALL_KEYS, "* / 234 234 / 234", TRIADS_ON_ANY_BASS},

    /* 8. Secondary dominants and moving bass */
    [FIVE_NOTE_LEAPS] = {"M5", ALL_KEYS,
        "* 45678 / 23 45 23 ; * 23 / 45678 23 23 ; *c d / d 45678 23", HOME " " AWAY},
    [MINOR_II_V_I] = {"H3/4", MINOR_KEYS, 0, "2*! 57 /1",
        .example_harmony = "2h 57 1m7"},
    [BASS_EMBELLISHMENTS] = {"B4", ALL_KEYS, 0,
        "1^?~ 4^?~ (5) ; 5^?~ 1^?~ (6) ; 6^?~ 2^?~ (5) ; 4^?~ 5^?~ (1)"},
    [SIXTH_CHORDS] = {"H1/4", ALL_KEYS, 0,
        "(5) 16|17|1M (4 5) ; (1) 46|47|4M (5 1) ; (1) 4m6|4m7|4mM (5 1) ;"
        " (4) 2m6|2m7|2mM|6m6|6m7|6mM (5) ; (5) 16|17|1M (4) ; (1) 46|47|4M (5) ;"
        " (4) 2m6|2m7|2mM|6m6|6m7|6mM (5 1) // (5) 1m6|1m7|1mM (4 5) ;"
        " (1) 4m6|4m7|4mM (5j 1) ; (1) 66|67|6M (5j 1)",
        .note_plan = CHORD_CHOICES, .roots_harmony =
        "(5) 16|17|1M (4 5) ; (1) 46|47|4M (5 1) ; (1) 4m6|4m7|4mM (5 1) ;"
        " (4) 2m6|2m7|2mM|6m6|6m7|6mM (5) // (5) 1m6|1m7|1mM (4 5) ; (1) 4m6|4m7|4mM (5j 1) ;"
        " (1) 66|67|6M (5j 1)", .earlier_harmony =
        "(5) 16|17|1M (4 5) ; (1) 46|47|4M (5 1) ; (1) 4m6|4m7|4mM (5 1) ;"
        " (4) 2m6|2m7|2mM (5) // (5) 1m6|1m7|1mM (4 5) ; (1) 4m6|4m7|4mM (5j 1) ;"
        " (1) 66|67|6M (5j 1)", .traits = IN_PAIRS,
        .example_harmony = "(5) 16 (4 5) // (5) 1m6 (4 5)"},
    [MINOR_PHRASES] = {"M5", MINOR_KEYS,
        "* f / l 23 / 23 ; *l 23 / 23 f / 23", "4|2|6 5j|5 1|6", .traits = IN_PAIRS,
        INFLECTED("* f' / l 23 / 23 ; *l 23 / 23 f' / 23",
                  "* f / l' 23 / 23 ; *l' 23 / 23 f / 23")},
    [SECONDARY_DOMINANTS] = {"H2/3", MAJOR_KEYS, 0,
        "(1) 27! 57! (1) ; (1) 67! 2*! (5) ; (1) 37! 6*! (4)",
        .example_harmony = "(1) 27 57 (1)"},
    [MELODY_OVER_DOMINANTS] = {"M5", MAJOR_KEYS,
        OVER_CHORD("* 234", "o", "2"), "1|4 37 (6) ; 1|5 67 (2) ; 1|6 27 (5)",
        .traits = IN_PAIRS,
        .example_line = "* 234 / o' 2 234",
        CHORD_COMPARISONS("* 234")},
    [CHROMATIC_LEAPS] = {"M5", ALL_KEYS, "* Y 2 / X 2 ; * X / 2 Y 2", HOME " " AWAY,
        .example_line = "* Y' 2 / X' 2"},
    [SUSPENDED_SEVENTHS] = {"H2/4", ALL_KEYS, 0,
        "(4) 5s7! 1s7! (4) ; (1) 2s7! 5s7! (1) ; (1) 6s7! 2s7! (5j)",
        .example_harmony = "(1) 2m7 5s7 (1) // (1) 2h 5s7 (1)"},
    [MELODY_AND_TRIAD] = {"M4+H1/3", ALL_KEYS,
        "* 234 234 234", "(1 4) /5 (1) ; (1 5) /6 (4) ; (1 5) /4 (5) ; (5) /1 (4 5) ; (5) /6 (4 5)",
        .note_plan = VARIED_ROOTS, .earlier_harmony =
        "(1 4) /5 (1) ; (1 5) /6 (4) ; (1 5) /4 (5) ; (5) /1 (4 5)"},
    [SEVENTH_PROGRESSIONS] = {"H4/3", ALL_KEYS, 0,
        "1*! 4*! 3*! 6*! ; 1*! 6*! 2*! 57! ; 6*! 2*! 57! 1*!"},

    /* 9. Borrowed and slash chords */
    [SIX_NOTES] = {"M6", ALL_KEYS, "* 23 23 / A = v ; * 34 23 / A v 23", HOME " " AWAY},
    [SECONDARY_DOMINANTS_3] = {"H2/3", MAJOR_KEYS, 0,
        "(5) 17! 4*! (5) ; (1) 77! 3*! (6) ; (1) 27! 57! (1)",
        .example_harmony = "(5) 17 4M (5)"},
    [WALKING_BASS] = {"B6", ALL_KEYS, 0,
        "1^?~ 6^?~ 2^?~ (5) ; 1^?~ 4^?~ 5^?~ (1) ; 6^?~ 4^?~ 1^?~ (5)"},
    [BLUE_NOTES] = {"M5", MAJOR_KEYS, "* x / 23 x 23 ; * x 23 / x 23", "17 47 ; 47 17 ; 17 57",
        .example_line = "* x' / 23 x' 23"},
    [MODAL_MIXTURE] = {"H2/4", MAJOR_KEYS, 0,
        "(1) 4M|4m7|4m6 /1 (5) ; (1) 2h! 5s7! (1) ; (6) 4M|4m7|4m6 5s7! (1)",
        .example_harmony = "(1) 4m6 1M (5)"},
    [SLASH_CHORDS] = {"H2/4", ALL_KEYS, 0,
        "(1) 4^5|2^5|5s7 5s7! (1) ; (1) 4^5|2^5|5s7 1M|17|1m7 (4) ; (4) 5^1|17|1M 1M|17|1m7 (4) ;"
        " (4) 5^1|17|1M b7M|b77|b7m7 (4) ; (1) 17^b7|b7M|b77 b7M|b77|b7m7 (4) ;"
        " (1) 17^b7|b7M|b77 5s7! (1) // " SLASHES " ; " SLASHES " ; " SLASHES,
        .example_harmony = "(1) 4^5 57 (1)"},
    [BORROWED_NOTES] = {"M6", MAJOR_KEYS,
        OVER_CHORD("* 234 23", "o", "2"), "1|5 4m (1) ; 1|6 b6 (b7) ; 1|4 b7 (1)",
        .traits = IN_PAIRS,
        .example_line = "* 234 23 / o' 2 234",
        CHORD_COMPARISONS("* 234 23")},
    [SIX_NOTE_TURNS] = {"M6", ALL_KEYS, "* X 2 / X 2 23 ; * n N / t 45 23", HOME " " AWAY,
        .example_line = "* X' 2 / X' 2 23"},
    [BASS_AND_CHORDS] = {"W1/3", ALL_KEYS, 0,
        "(1) /1~ (4) ; (1) /6~ (4) ; (1) 2*!|4*!|6*!~ (5j 1) ; (1 4) 57!|2*!|1*!~ (1) ;"
        " (5j) 1*!~ (4 5j) ; (1 4) /6~ (5j) ; (5j) /1~ (4 5j)",
        .note_plan = CHORD_CHOICES, .roots_harmony =
        "(1) /1~ (4) ; (1) /6~ (4) ; (1) 2*!|4*!~ (5j 1) ; (1 4) 57!|2*!~ (1)", .earlier_harmony =
        "(1) /1~ (4) ; (1) /6~ (4) ; (1) 2*!~ (5j 1) ; (1 4) 57!~ (1)"},
    [MELODY_AND_CHORDS] = {"M4+H2/3", ALL_KEYS,
        "* 234 / 234 234", "/4 /5 (1) ; 2*! 57! (1) ; /6 /4 (5) ; 4*! 1*! (5j)"},
    [SECONDARY_II_V] = {"H3/4", MAJOR_KEYS, 0,
        "3h! 67 2*! (5) ; #4h! 77 3*! (6) ; 5h! 17 4*! (5) ; 6h! 27 57! (1) ; 7h! 37 6*! (4)"},

    /* 10. Eight notes and chord colors */
    [SEVEN_NOTES] = {"M7", ALL_KEYS, "* 23 23 / A = X 2 ; * 23 678 23 / A = v", HOME " " AWAY},
    [BORROWED_CHORDS] = {"H3/4", MAJOR_KEYS, 0,
        "/1 b3M! 4M|4m7|4m6 (1) ; 4*! b7M! /1 (5) ; 4M|4m7|4m6 b6M! 5s7! (1)"},
    [BASS_AND_CHORDS_3] = {"W2/3", ALL_KEYS, 0,
        "/1~ /4~ (5) ; 2*!~ 57!~ (1) ; /6~ /4~ (1) ; 4*!~ 3*!~ (6)"},
    [SEQUENCES] = {"M6", ALL_KEYS, "* 23 345 / S = v ; * 345 23 / S v =", HOME " " AWAY},
    [NINTHS] = {"H1/4", ALL_KEYS, 0,
        "(1) 57? (1) ; (1) 27? (5j) ; (4) 1M.5|1M.9|1M.13 (4) ; (1) 2m7.5|2m7.9|2m7.13 (5) //"
        "(1) 57? (1) ; (5j) 1m7.5|1m7.9|1m7.13 (4) ; (1) 4m7.5|4m7.9|4m7.13 (5j)",
        .traits = IN_PAIRS,
        .example_harmony = "(1) 57?=9 (1)"},
    [GUIDE_TONES] = {"M6", ALL_KEYS,
        "*g / g 2345 / g 2345 / G", "2* 57 1* 4* ; 6* 2* 57 1* // 4* 77 3* 6* ; 2* 57 1* 4*",
        .traits = IN_PAIRS},
    [CHROMATIC_LINES] = {"B8", ALL_KEYS, 0,
        "1^?~ 6^?~ 2^?~ 5^?~ (1) =foreign ; 1^?~ 3^?~ 4^?~ 5^?~ (6) =foreign ;"
        "6^?~ 4^?~ 1^?~ 5^?~ (1) =foreign"},
    [EIGHT_NOTES] = {"M8", ALL_KEYS,
        "* 23 45 23 / A = v 23 ; * 45 23 23 / A = v 23", HOME " " AWAY},
    [PASSING_CHORDS] = {"H3/4", ALL_KEYS, 0,
        "1M|17|16 #1o7|#1h|#1m7 2*! (5) ; 4M|47|46 #4o7|#4h|#4m7 1M^5|57|5s7 (1) ;"
        "5s7! #5o7|#5h|#5m7 6*! (4) // 1m7|1m6|1mM #1o7|#1h|#1m7 2h! (5j) ;"
        " 4m7|4m6|4mM #4o7|#4h|#4m7 5s7! (1)",
        .example_harmony = "1M #1o7 2m7 (5) // 1m7 #1o7 2h (5j)"},
    [MELODY_AND_SEVENTHS] = {"M4+H2/4", ALL_KEYS,
        "* 234 / 23 234", "2m7! 57! (1) ; 4*! 3*! (6) ; 6*! 4*! (5j)"},
    [MELODY_AND_BASS_LINE] = {"M4+W2/3", ALL_KEYS,
        "* 234 / 234 234", "2*!~ 57!~ (1) ; 4*!~ 3*!~ (6) ; 6*!~ 4*!~ (5j)"},

    /* 11. Altered chords and substitutes */
    [MELODY_OVER_CHORDS] = {"M8", ALL_KEYS,
        "* 23 / o 2 / 23 23 / X 2 ; * 23 / 2 o / 2 23 / X 2",
        "1 37 6 4|2 ; 1 67 2 5 ; 6 27 5 1 ; 1 4m 1 5 // 1 17 4 5|7 ; 1 5j 6 4 ; 6 47 7 1"},
    [ADDED_NOTES] = {"H2/4", ALL_KEYS, 0,
        "2m7? 57? (1) ; 6*? 4*? (5j) ; 4*? 2m7? (5j) ; 1*? 4*? (5j)",
        .example_harmony = "2m7?=11 57?=9 (1)"},
    [MELODIC_EXTENSIONS] = {"M8", ALL_KEYS,
        "* 234 / 23 e / 23 e / e 2", "2* 57 1* 4* ; 6* 2* 57 1* // 4* 77 3* 6* ; 1* 4* 77 3*",
        .example_line = "* 234 / 23 e' / 23 e' / e' 2"},
    [NINE_NOTES] = {"M9", ALL_KEYS,
        "* 23 23 / A = v / S v = ; * 34 23 / S = v / A v =", HOME " " AWAY " " TENSE},
    [ALTERED_NINTHS] = {"H2/4", ALL_KEYS, 0,
        "(4) 5a? /1 (4) ; (1) 6a? /2 (5) ; (1) 3a? /6 (5) // (4) 5a? /1 (4) ; (1) 1a? /4 (5j)",
        .example_harmony = "(4) 5a?=b9 1M (4) ; (4) 5a?=#9 1M (4) //"
                           " (4) 5a?=b9 1m7 (4) ; (4) 5a?=#9 1m7 (4)"},
    [MELODY_AND_HARMONY] = {"M6+H2/4", ALL_KEYS,
        "* 23 X / 2 23 23 ; * 23 23 / X 2 45",
        CHORDS_UNDER_A_MELODY},
    [TRITONE_SUBSTITUTION] = {"H3/4", ALL_KEYS, 0,
        HOME_II_V HOME_II_V HOME_II_V HOME_II_V HOME_II_V "3h! 6a? /2 (5) ; 3h! b3a? /2 (5) ;"
        " #4h! 7a? /3 (6) ; #4h! 4a? /3 (6) ; 5h! 1a? /4 (5) ; 5h! b5a? /4 (5) ; 6h! 2a? /5 (1) ;"
        " 6h! b6a? /5 (1) ; 7h! 3a? /6 (4) ; 7h! b7a? /6 (4) //" HOME_II_V HOME_II_V HOME_II_V
        "4h! 7a? /3 (6) ;"
        " 4h! #3a? /3 (6) ; 5h! 1a? /4 (5) ; 5h! b5a? /4 (5) ; 7h! 3a? /6 (4) ; 7h! #6a? /6 (4)",
        .example_harmony = "2m7 b2a?=9 1M (4) // 2h b2a?=9 1m7 (4)"},
    [ALTERED_SCALE] = {"M8", ALL_KEYS,
        "*q q q Q q q q / r", "57. 1 ; 37. 6 ; 67. 2 // 57. 1 ; 17. 4", .traits = IN_PAIRS},
    [ALTERED_DOMINANTS] = {"H2/4", ALL_KEYS, 0,
        "(4) " DOMINANT_EXTENSIONS " /1 (4) ; (1) 67.#11|67.b13|67.13 /2 (5) ;"
        "(1) 37.#11|37.b13|37.13 /6 (5) // (4) " DOMINANT_EXTENSIONS " /1 (4) ;"
        " (1) 17.#11|17.b13|17.13 /4 (5j)",
        .example_harmony = "(4) " DOMINANT_EXTENSIONS "=#11 1M (4) ; (4) " DOMINANT_EXTENSIONS "=b13 1M (4) //"
                           " (4) " DOMINANT_EXTENSIONS "=#11 1m7 (4) ; (4) " DOMINANT_EXTENSIONS "=b13 1m7 (4)"},

    /* 12. Long lines and full voicings */
    [TEN_NOTES] = {"M10", ALL_KEYS,
        "* 23 23 34 23 / 23 45 X 2 23 ; * 34 23 23 X / 2 23 45 23 23", HOME " " AWAY},
    [BASS_COUNTERPOINT] = {"B8", ALL_KEYS, 0,
        "1^?~ 6^?~ 4^?~ 5^?~ (1) ; 6^?~ 2^?~ 5^?~ 1^?~ (4) ; 4^?~ 1^?~ 2^?~ 5^?~ (6)",
        .lead = "* 23 / 23 X / 2 23 / X 2"},
    [WIDE_RANGE_MELODY] = {"M10", ALL_KEYS,
        "* 23 678 23 23 / 23 23 678 X 2 ; * 678 23 23 23 / 678 23 23 X 2", HOME " " AWAY},
    [EXTENDED_CHORDS] = {"H1/5", ALL_KEYS, 0,
        SINGLE_EXTENSIONS("(57)") " ; (1) 2h? (57) ; (1) 5s7? (1) ; (1) 5a? (1) ; "
        "(1) " UNDER_TOP("3") " (6) ; (1) 37? (6)",
        .example_harmony = "(1) 2h?=11 (57 1) ; (1) 5s7?=9 (57 1)",
        .note_plan = FULL_EXTENSIONS, .earlier_harmony = SINGLE_EXTENSIONS("(5)")},
    [TWELVE_NOTES] = {"M12", ALL_KEYS,
        "* 23 23 23 / A = v 23 / S = X 2 ; * 34 23 23 / A v = 23 / S = X 2",
        HOME " " AWAY " " TENSE},
    [TONAL_CENTER] = {"K1", ALL_KEYS, 0, "2|4 5j^? 6|1^? 4 5j^? 1^? " TAIL, .traits = IN_PAIRS},
    [WALKING_BASS_LINES] = {"W3/3", ALL_KEYS, 0,
        "6*!~ 1*!~ 3*!~ (5) =pass ; 4*!~ 6*!~ 1*!~ (3) =pass"},
    [MELODY_AND_HARMONY_3] = {"M8+H2/4", ALL_KEYS,
        "* 23 X 2 / 23 23 45 23 ; * 34 23 23 / 23 X 2 23",
        CHORDS_UNDER_A_MELODY},
    [MELODY_AND_CADENCE] = {"M4+H3/4", ALL_KEYS,
        "* / 2345 234 / 2345", "2h! 57 /1 (4) ; 2h! 57 /6 (4) ; 2h! 57 /4 (5j)"},
    [CHORD_VOICINGS] = {"H2/5", ALL_KEYS, 0,
        WITH_TOP(MAJOR_PAIR) MORE_CADENCES("2m7?", "57?") " // "
        WITH_TOP(MINOR_TO_ONE " ; " MINOR_TO_THREE) MORE_CADENCES("6*?", "5a?"),
        .example_harmony = "2h?=9 5s7?=13 (57 1) ; 2h?=b13 5s7?=b9 (57 1)",
        .note_plan = FULL_EXTENSIONS,
        .earlier_harmony = WITH_TOP(MAJOR_PAIR) " // " WITH_TOP(EARLIER_MINOR_PAIR)},

    /* 13. Related keys and shifts by a third */
    [RELATED_KEYS] = {"K1", ALL_KEYS, 0,
        "4^? 5j^? " NEAR_KEY " " CONFIRM " " TAIL, .traits = IN_PAIRS},
    [MELODY_IN_NEW_KEYS] = {"M4", ALL_KEYS,
        "* 23 / 234 23", "(1) 4|6|2 " NEAR_KEY " 5j|1|2 (5j 1)"},
    [BASS_IN_NEW_KEYS] = {"B4", ALL_KEYS, 0, "(1) 4^? 5^? " NEAR_KEY " 2^? 5j^? (1)"},
    [PIVOT_CHORDS] = {"H2/4", ALL_KEYS, 0,
        "(1) 1M^5|3m7^5|6m7^5 >:5 57? (1) ; (1) 2m7^6|4M^6|6m7 >:4 57? (1) ;"
        "(1) 1M|6m7^1|4M^1 >0,r 57? (1) // (1) 1m7^5|3M^5|5m7 >:5 5a? (1) ;"
        " (1) 1m7|4m7^1|6M^1 >:4 5a? (1) ; (1) 1m7|4m7^1|6M^1 >0,r 57? (1)"},
    [DIRECT_MODULATION] = {"K1", MAJOR_KEYS, 0,
        "1^?|4^?|5^?|6^? >0,3,-3 " CONFIRM " " TAIL, .traits = IN_PAIRS},
    [KEYS_A_THIRD_APART] = {"M6", MAJOR_KEYS,
        "* 23 23 / 1345 23 23", "(1) 4|2|6 >0,3,-3 1|4|6 (5j 1)"},
    [DOMINANT_PREPARATION] = {"H3/4", MAJOR_KEYS, 0,
        "(1) 4M|4m7|46 >0,3,-3 5a? /1 (5j 1) ; (1) 6*! >0,3,-3 57? /1 (5j 1)"},
    [RELATIVE_KEYS] = {"M6", ALL_KEYS, "* 23 23 / 2345 23 23", "(1) 4|2|6 >0,r,p 1|3|4 (5j 1)",
        .example_harmony = "(1) 4|2|6 >r 1|3|4 (5j 1)"},
    [CHANGING_KEY] = {"M4+H2/4", ALL_KEYS,
        "* 234 / 234 234",
        "(1) 4*! " NEAR_KEY " 5s7! (1 5j 1) ; (1) 2m7! " NEAR_KEY " 5s7! (1 5j 1)"},
    [MELODY_AND_BASS_LINE_3] = {"M6+W2/4", ALL_KEYS,
        "* 23 23 / 234 X 2 ; * 23 X / 2 23 234",
        "2m7!~ 57!~ (1) ; 4*!~ 3*!~ (6) ; 6*!~ 4*!~ (5j)"},
    [RELATIVE_CADENCES] = {"H4/3", ALL_KEYS, 0, "2*! 57 (1|6|4) >0,r,p 2*! 57 (1|6|4 5j 1)",
        .example_harmony = "2m7 57 (1) >r 2h 57 (1 5j 1) // 2h 57 (1) >r 2m7 57 (1 5j 1)"},

    /* 14. Changes to any key */
    [CHORUS_KEY_CHANGE] = {"K1", MAJOR_KEYS, 0,
        "4^?|5^?|6^? >0,1,2 1^?|2|3^?|4|6 5j^? 1^? " TAIL, .traits = IN_PAIRS},
    [CHORUS_MELODY] = {"M6", MAJOR_KEYS,
        "* 234 234 / A = v ; * 234 234 / 2345 23 =", "(1) 4|2|5 >0,1,2 1|4|6 (5j 1)"},
    [CHORUS_CHORDS] = {"H3/4", MAJOR_KEYS, 0,
        "(1) 5s7! >0,1,2 1*! 4*! (5 1) ; (1) 4M|4m7|46 >0,1,2 6*! 2*! (5 1)"},
    [DISTANT_KEYS] = {"K1", ALL_KEYS, 0, "1^? 4^? 5j^? " ANY_KEY " " CONFIRM " " TAIL},
    [CHANGING_BASS] = {"B6", ALL_KEYS, 0,
        "1^? 4^? 5^? " ANY_KEY " 2^? 5j^? 1^? (4) ; 6^? 4^? 1^? " ANY_KEY " 4^? 5j^? 1^? (5j) ;"
        "1^? 4^? 5^? " NEAR_KEY " 2^? 5j^? 1^? (4) ; 6^? 4^? 1^? " NEAR_KEY " 4^? 5j^? 1^? (5j)"},
    [II_V_MELODIES] = {"M8", ALL_KEYS, "* j / X 2 / 234 j / X 2", "2* 57 >0,2,-2,5,-5 2* 57 (1)"},
    [MODULATING_MELODY] = {"M8", ALL_KEYS,
        "* 23 23 23 / X 2 45 23",
        "(1) 4|2|6 " ANY_KEY " 1|4|5j (5j 1) ; (1) 4|2|6 " NEAR_KEY " 1|4|5j (5j 1)"},
    [MODULATING_CHORDS] = {"H4/3", ALL_KEYS, 0,
        "2*!|4*! " TO_HOME "|1*!|6*! " ANY_KEY " 2*!|4*! " TO_HOME " (1) ;"
        " 4*!|2*! 1*!|6*!|" TO_HOME " " ANY_KEY " (5j 1) 2*!|4*! " TO_HOME " (1)",
        .note_plan = CHORD_CHOICES, .roots_harmony =
        "2*!|4*! " TO_HOME " " ANY_KEY " 2*!|4*! " TO_HOME " (1) ;"
        " 4*!|2*! 1*!|6*! " ANY_KEY " (5j 1) 2*!|4*! " TO_HOME " (1)", .earlier_harmony =
        "2*! 57 " ANY_KEY " 2*! 57 (1) ; 4*! 1*! " ANY_KEY " (5j 1) 2*! b27 (1)"},
    [TONICIZATION] = {"M8", ALL_KEYS,
        "* 23 / 23 X / 2 23 / 23 23",
        "(1) 4|6|2 >:4,:5,:6 57 1 < 5j|2|4 (5j 1) ; (1) 4|6|2 >:4,:5,:6 57 1 5j|2|4 (5j 1)"},
    [MODULATION] = {"M6+H2/4", ALL_KEYS,
        "* 234 234 / 234 X 2 ; * 234 X / 2 234 234",
        "(1) 4*!|2m7! " ANY_KEY " 5s7!|1*! (1 5j 1) ; (1) 2m7!|4*! " ANY_KEY " 1*!|5s7! (5j 1) ;"
        " (1) 4*!|2m7! " NEAR_KEY " 5s7!|1*! (1 5j 1) ;"
        " (1) 2m7!|4*! " NEAR_KEY " 1*!|5s7! (5j 1)",
        .note_plan = VARIED_ROOTS, .earlier_harmony =
        "(1) 4*! " ANY_KEY " 5s7! (1 5j 1) ; (1) 2m7! " ANY_KEY " 1*! (5j 1) ; (1) 4*! " NEAR_KEY
        " 5s7! (1 5j 1) ;"
        " (1) 2m7! " NEAR_KEY " 1*! (5j 1)"},
    [CONSECUTIVE_II_V] = {"H4/3", ALL_KEYS, 0, "2*! 57 >0,2,-2,5,-5 2*! 57 (1|4 5j 1)",
        .example_harmony = "2m7 57 >2,-2 2m7 57 (1 5j 1) // 2h 57 >2,-2 2h 57 (1 5j 1)"},

    /* 15. One change after another */
    [CHANGING_TONICS] = {"K1", ALL_KEYS, 0,
        "1 5j " ANY_KEY " " CONFIRM " " ANY_KEY " " CONFIRM " " TAIL, .traits = IN_PAIRS},
    [TWO_KEY_CHANGES] = {"M9", ALL_KEYS,
        "* 23 23 / A = v / S v = ; * 23 34 / 234 X 2 / A = v",
        "1|6|4 " OTHER_KEY " 1|4|2 (5j 1) " OTHER_KEY " 1|5j|6 (5j 1)"},
    [BASS_THROUGH_CHANGES] = {"B6", ALL_KEYS, 0,
        "1^? 4^? " OTHER_KEY " 2^? 5j^? (1) " OTHER_KEY " 2^? 5j^? (1) =inversion"},
    [CHROMATIC_II_V] = {"H4/3", ALL_KEYS, 0,
        "2*! " TO_HOME " >1,-1,3,-3,4,-4 2*! " TO_HOME " (1)",
        .example_harmony = "2m7 57 >-1,1 2m7 b27 (1) // 2h 57 >-1,1 2h b27 (1)"},
    [LONGER_KEY_CHANGES] = {"M10", ALL_KEYS,
        "* 23 23 / 234 23 X 2 / A = v ; * 34 23 / A v 23 45 / S = v",
        TWO_CHANGES},
    [THREE_KEYS] = {"H4/3", ALL_KEYS, 0,
        "1*!|4*!|6*! " OTHER_KEY " b6M! b7M! (5j 1) " OTHER_KEY " 1*! (5j 1) =keys //"
        "1*!|4*!|6*! " OTHER_KEY " >p b6M! b7M! (5j 1) " OTHER_KEY " >p 1*! (5j 1) =keys"},
    [MODULATING_PHRASES] = {"M12", ALL_KEYS,
        "* 23 23 X / 2 23 678 23 / 234 23 X 2 ; * 34 23 23 / X 2 678 23 / S = X 2",
        TWO_CHANGES},
    [WALKING_MODULATIONS] = {"W3/3", ALL_KEYS, 0,
        "4*!|2*!~ " OTHER_KEY " 2*!|4*!|6*!~ (57 1) " OTHER_KEY " " TO_HOME "~ (1) =keys ;"
        " 4*!|2*!~ " OTHER_KEY " " TO_HOME "~ (1) " OTHER_KEY " 2*!|4*!|6*!~ (57 1) =keys ;"
        " 2*!|4*!~ (57 1) " OTHER_KEY " " TO_HOME "~ (1) " OTHER_KEY " 4*!|2*!|6*!~ (57 1) =keys ;"
        " 4*!|2*!~ " OTHER_KEY " " TO_HOME "~ (1 4) " OTHER_KEY " 4*!|2*!|6*!~ (1) =keys ;"
        " 4*!|2*!~ " OTHER_KEY " 4*!|2*!|6*!~ (1) " OTHER_KEY " " TO_HOME "~ (1 4) =keys ;"
        " 2*!|4*!~ (57 1) " OTHER_KEY " 4*!|2*!|6*!~ (1) " OTHER_KEY " " TO_HOME "~ (1 4) =keys",
        .note_plan = CHORD_CHOICES, .roots_harmony =
        "4*!|2*!~ " OTHER_KEY " 2*!~ (57 1) " OTHER_KEY " " TO_HOME "~ (1) =keys ;"
        " 4*!|2*!~ " OTHER_KEY " " TO_HOME "~ (1) " OTHER_KEY " 2*!~ (57 1) =keys ;"
        " 2*!|4*!~ (57 1) " OTHER_KEY " " TO_HOME "~ (1) " OTHER_KEY " 4*!~ (57 1) =keys", .earlier_harmony =
        "4*!~ " OTHER_KEY " 2*!~ (57 1) " OTHER_KEY " b27~ (1) =keys ; 4*!~ " OTHER_KEY
        " b27~ (1) " OTHER_KEY " 2*!~ (57 1) =keys ; 2*!~ (57 1) " OTHER_KEY " 57~ (1) " OTHER_KEY
        " 4*!~ (57 1) =keys"},
    [COMBINED_DICTATION] = {"M6+H3/3", ALL_KEYS,
        "* 234 / 234 X / 2 234",
        "1*!|4*!|6*! " OTHER_KEY " (1 4m) 57! (5j 1) " OTHER_KEY " 57! (5j 1) //"
        "1*!|4*!|6*! " OTHER_KEY " (1 4j) 57! (5j 1) " OTHER_KEY " 57! (5j 1)"},

    /* What only songs ask for */
    [SONG_LINE_IN_C] = {"M2", MAJOR_KEYS, "* / 23456", TWO_TRIADS_OF_A_SONG},
    [SONG_BASS_IN_C] = {"B2", MAJOR_KEYS, "* / 23456", TWO_TRIADS_OF_A_SONG},
    [SONG_TURN_IN_C] = {"M3", MAJOR_KEYS, "* / 23 23", TWO_TRIADS_OF_A_SONG},
    [SONG_LOW_TURN_IN_C] = {"B3", MAJOR_KEYS, "* / 23 23", TWO_TRIADS_OF_A_SONG},
    [SONG_TURN] = {"M3", ALL_KEYS, "* / 23 23", TWO_TRIADS_OF_A_SONG},
    [SONG_LOW_TURN] = {"B3", ALL_KEYS, "* / 23 23", TWO_TRIADS_OF_A_SONG},
    [SONG_LINE] = {"M2", ALL_KEYS, "* / 2345678", TWO_TRIADS_OF_A_SONG},
    [SONG_BASS] = {"B2", ALL_KEYS, "* / 2345678", TWO_TRIADS_OF_A_SONG},
    [CHAIN_OF_DOMINANTS] = {"H4/3", ALL_KEYS, 0,
        "37 6*! 27 57! (1) ; 1*! 17 4*! 57! (1) // 1*! 17 4*! 5m7! (1) ; 47 7*! 5m7! 17 (4)"},
    [THREE_ADDED_NOTES] = {"H3/4", ALL_KEYS, 0,
        "2m7? 57? 1*? (4) ; 6*? 2m7? 57? (1) // 4*? 77? 3*? (6) ; 1*? 4*? 77? (3)"},
    [LINKED_ALTERED_NINTHS] = {"W2/4", ALL_KEYS, 0,
        "6a?~ 2m7?~ (5) ; 5a?~ 1*?~ (4) ; 3a?~ 6*?~ (2) // 5a?~ 1*?~ (4) ; 1a?~ 4*?~ (7)"},
    [LINKED_ALTERED_DOMINANTS] = {"W2/4", ALL_KEYS, 0,
        "57.#11|57.b13|57.13~ 1*?~ (4) ; 67.#11|67.b13|67.13~ 2m7?~ (5) //"
        "57.#11|57.b13|57.13~ 1*?~ (4) ; 17.#11|17.b13|17.13~ 4*?~ (7)"},
    [MELODY_AND_PREPARATION] = {"M4+H3/4", MAJOR_KEYS,
        "* / 234 234 / 2345", "4M|4m7|46 >0,3,-3 5a? /1 (5j 1) ; 6*! >0,3,-3 57? /1 (5j 1)"},
    [MELODY_AND_BASS_THROUGH_A_CHANGE] = {"M6+W2/4", ALL_KEYS,
        "* 234 234 / 234 X 2 ; * 234 X / 2 234 234",
        "4*!~ >0,:4,:5,r 57!~ (1) ; 2m7!~ >0,:4,:5,r 57!~ (1)"},
};
