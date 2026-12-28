/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "songs.h"

#include <string.h>

#include "dice.h"

/* The chords are written without marks, four for a phrase, and what stands in parentheses
 * leads on. A form with one role has the same ways for all. */

/* Any key but the one before. */
#define AWAY ">1,2,3,4,5,6,-1,-2,-3,-4,-5"
#define LIFT ">1,2,3"

/* The roles of the twelve phrases. */
#define POP_ORDER "abacdedfghgi"
#define JAZZ_ORDER "abcabdefgabh"

/* Each column can put a different bass and different upper notes behind
 * the same dashes. Move and turn change key after chord two or three.
 * In the last phrase the resolution can fall on the heard chord. */
#define POP_PATHS(move, end) \
    " ; 1M 4M " move " 2m7 57 (" end ")" \
    " ; 4M 4m7 " move " 1M 4M (" end ")" \
    " ; 2m7 b7M " move " 4M 4m7 (" end ")" \
    " ; b6M b7M " move " 5s7 1M (" end ")" \
    " ; 4m7 1M " move " b6M b7M (" end ")" \
    " ; 1M 2m7 " move " 4m7 b77 (" end ")"
#define JAZZ_PATHS(move, turn, end) \
    " ; 2h 5a " move " 1M " turn " 4M (" end ")" \
    " ; 1M 4M " move " 2h " turn " 5a (" end ")" \
    " ; 4m7 b77 " move " 4M " turn " 4m7 (" end ")" \
    " ; b3M b6M " move " 4m7 " turn " b77 (" end ")" \
    " ; 5m7 1a " move " b6M " turn " b7M (" end ")" \
    " ; 4M 2h " move " 5a " turn " 1M (" end ")" \
    " ; b7M 5m7 " move " 2m7 " turn " 57 (" end ")" \
    " ; 2m7 57 " move " 4m7 " turn " 2h (" end ")"

#define MORE_POP \
    " ; 6m7 4m7 " LIFT " 2m7 4M (57 1M)"
#define POP_ROLES(plain, lift) \
    /* a */ "6m7 3m7 4M 1M^3 (4M) ; 1M 5^7 6m7 4M (2m7) ; 4M 57 3m7 6m7 (2m7)" plain, \
    /* b */ "2m7 3m7 4M 5s7 (6m7) ; 4M 1M^3 2m7 5s7 (1M)" plain, \
    /* c */ "4M 4m7 1M^5 57 (1M) ; 2m7 4m7 1M^3 4M (2m7)" plain, \
    /* d */ "2m7 3m7 4M 5s7 (57) ; 6m7 5^7 4M 1M^3 (4M)" plain, \
    /* e */ "4M 57 3m7 6m7 (2m7) ; 2m7 57 1M^3 4M (2m7)" plain, \
    /* f */ "4M 4m7 " LIFT " 57 1M (4M) ; 4M 57 " LIFT " 1M 4M (57 1M)" lift, \
    /* g */ "1M 57 6m7 4M (5) ; 1M 3m7 4M 57 (1M) ; 4M 57 3m7 6m7 (4M)" plain, \
    /* h */ "4M 4m7 1M^5 57 (1M) ; 2m7 57 3a 6m7 (4M)" plain, \
    /* i */ "4M 4m7 1M 1M (1M) ; b6M b7M 1M 1M (1M) ; 2m7 57 1M 1M (1M)" plain,
static const struct Form previous_pop = {MAJOR_KEYS, 0, POP_ORDER, {
    POP_ROLES("", "")
}};
static const struct Form last_pop = {MAJOR_KEYS, 0, POP_ORDER, {
    POP_ROLES("", MORE_POP)
}, VARIED_ROOTS, &previous_pop};
const struct Form pop = {MAJOR_KEYS, 0, POP_ORDER, {
    POP_ROLES(POP_PATHS("", "1M"),
        MORE_POP POP_PATHS(LIFT, "57 1M") POP_PATHS(LIFT, "1M"))
}, CHORD_CHOICES, &last_pop};
#undef MORE_POP
#undef POP_ROLES

#define JAZZ_ROLES(plain, bridge, step, home) \
    /* a */ "2m7 57 1M 6a (2m7) ; 2m7 b27 1M 6a (2m7)" plain, \
    /* b */ "1M 6m7 2m7 5a (3m7) ; 3m7 6a 2m7 57 (1M) ; 3h b3a 2m7 b2a (1M)" plain, \
    /* c */ "3h 6a 2m7 57 (1M) ; 4M 4m7 1M 6a (2m7)" plain, \
    /* d */ "2m7 5a 1M >:4,-4,3 57 (1M) ; 2m7 b2a 1M >:4,-4,3 b27 (1M)" bridge, \
    /* e */ "2m7 57 1M 4M (2m7) ; 2m7 5a 1M 6m7 (2m7)" plain, \
    /* f */ "2m7 57 >-2,-1,1 2m7 57 (1M) ; 2m7 b27 >-2,-1,1 2m7 b27 (1M)" step, \
    /* g */ "2h 5a < 2m7 57 (1M) ; 4m7 b77 < 2h 5a (1M)" home, \
    /* h */ "4m7 b77 1M 1M (1M) ; 2m7 57 1M 1M (1M) ; 2m7 b2a 1M 1M (1M)" plain,
static const struct Form previous_jazz = {MAJOR_KEYS, 0, JAZZ_ORDER, {
    JAZZ_ROLES("", "", "", "")
}};
const struct Form jazz = {MAJOR_KEYS, 0, JAZZ_ORDER, {
    JAZZ_ROLES(JAZZ_PATHS("", "", "1M"),
        JAZZ_PATHS("", ">:4,-4,3", "1M"),
        JAZZ_PATHS(">-2,-1,1", "", "1M"),
        JAZZ_PATHS("<", "", "1M"))
}, CHORD_CHOICES, &previous_jazz};
#undef JAZZ_ROLES

#define MORE_POP_WITHOUT_MERCY \
    " ; 6m7 4m7 " AWAY " 2m7 4M (57 1M)"
#define POP_WITHOUT_MERCY_ROLES(away, chorus, home) \
    /* a */ "1M 4m7 " AWAY " 2m7 57 (1M) ; 6m7 b6M " AWAY " 4M 5s7 (1M)" away, \
    /* b */ "4M b7M " AWAY " 2m7 57 (1M) ; 4M b77 " AWAY " 6m7 5s7 (1M)" away, \
    /* c */ "4m7 b77 " AWAY " 4M 57 (1M) ; 1M b3M " AWAY " 2m7 57 (1M)" away, \
    /* d */ "6m7 4m7 " AWAY " 4M 57 (1M) ; 4M 4m7 " AWAY " 2m7 5s7 (1M)" away, \
    /* e */ "2m7 b6M " AWAY " 5s7 57 (1M) ; 1M b7M " AWAY " 4M 5s7 (1M)" away, \
    /* f */ "b6M b7M " AWAY " 5s7 57 (1M) ; 4M 4m7 " AWAY " 5s7 5a (1M)" away, \
    /* g */ "1M b3M " AWAY " 4M 57 (1M) ; 1M b6M " AWAY " 1M 4M (57 1M)" chorus, \
    /* h */ "4M 4m7 " AWAY " 2m7 5a (1M) ; b6M b7M " AWAY " 2m7 57 (1M)" away, \
    /* i */ "b6M b7M < 2m7 57 (1M) ; 4m7 b77 < 4M 5a (1M)" home,
static const struct Form previous_pop_without_mercy = {MAJOR_KEYS, 1, POP_ORDER, {
    POP_WITHOUT_MERCY_ROLES("", "", "")
}};
static const struct Form last_pop_without_mercy = {MAJOR_KEYS, 1, POP_ORDER, {
    POP_WITHOUT_MERCY_ROLES("", MORE_POP_WITHOUT_MERCY, "")
}, VARIED_ROOTS, &previous_pop_without_mercy};
const struct Form pop_without_mercy = {MAJOR_KEYS, 1, POP_ORDER, {
    POP_WITHOUT_MERCY_ROLES(POP_PATHS(AWAY, "1M"),
        MORE_POP_WITHOUT_MERCY POP_PATHS(AWAY, "57 1M") POP_PATHS(AWAY, "1M"),
        POP_PATHS("<", "1M"))
}, CHORD_CHOICES, &last_pop_without_mercy};
#undef MORE_POP_WITHOUT_MERCY
#undef POP_WITHOUT_MERCY_ROLES

#define JAZZ_WITHOUT_MERCY_ROLES(away, bridge, home) \
    /* a */ "2h 5a " AWAY " 2m7 57 (1M) ; 4m7 b77 " AWAY " 2m7 57 (1M)" away, \
    /* b */ "4m7 b77 " AWAY " 2m7 b2a (1M) ; 2h b2a " AWAY " 2m7 5a (1M)" away, \
    /* c */ "1M b6M " AWAY " 2h 5a (1M) ; 4M 4m7 " AWAY " 2m7 b27 (1M)" away, \
    /* d */ "4M b77 " AWAY " 2h b2a (1M) ; 1M b3M " AWAY " 2m7 57 (1M)" away, \
    /* e */ "2h 5a " AWAY " 2h b2a (1M) ; 4m7 b77 " AWAY " 4m7 b77 (1M)" away, \
    /* f */ "4M b77 >r 2h 5a (1m7) >r (57 1M) ; 2h b27 >r 2h 5a (1m7) >r (57 1M)" bridge, \
    /* g */ "1M b6M " AWAY " 2m7 5a (1M) ; b3M b6M " AWAY " 2m7 b2a (1M)" away, \
    /* h */ "4m7 b77 < 2h 5a (1M) ; b3M b6M < 2m7 b2a (1M)" home,
static const struct Form previous_jazz_without_mercy = {MAJOR_KEYS, 1, JAZZ_ORDER, {
    JAZZ_WITHOUT_MERCY_ROLES("", "", "")
}};
const struct Form jazz_without_mercy = {MAJOR_KEYS, 1, JAZZ_ORDER, {
    JAZZ_WITHOUT_MERCY_ROLES(JAZZ_PATHS(AWAY, "", "1M"),
        JAZZ_PATHS(AWAY, "", "1M 57 1M"),
        JAZZ_PATHS("<", "", "1M"))
}, CHORD_CHOICES, &previous_jazz_without_mercy};
#undef JAZZ_WITHOUT_MERCY_ROLES

#undef JAZZ_PATHS
#undef POP_PATHS

/* Degrees in these forms belong to natural minor. The dominant raises the
 * leading tone. A major IV or minor ii borrows the raised sixth. */
const struct Form pop_minor = {MINOR_KEYS, 0, POP_ORDER, {
    "1m7 6M 3M 77 (1m7) ; 1m7 77 6M 57 (1m7)",
    "4m7 77 3M 6M (2h) ; 6M 77 5m7 1m7 (4m7)",
    "2h 57 1m7 6M (4m7) ; 4m7 57 1m7 77 (6M)",
    "6M 77 1m7 4j (57) ; 4m7 3M 2h 57 (1m7)",
    "6M 4m7 2h 57 (1m7) ; 1m7 3M 4j 57 (1m7)",
    "4m7 57 " LIFT " 57 1m7 (6M) ; 6M 77 " LIFT " 2h 57 (1m7)",
    "6M 77 1m7 3M (4m7) ; 1m7 6M 4m7 57 (1m7)",
    "4j 4m7 1m7 57 (1m7) ; 6M 4m7 2h 57 (1m7)",
    "4m7 2h 57 1m7 (1m7) ; 6M 77 57 1m (1m)",
}};

const struct Form jazz_minor = {MINOR_KEYS, 0, JAZZ_ORDER, {
    "2h 5a 1m6 17 (4m7) ; 1m7 6M 2h 57 (1m6)",
    "4m7 77 3M 6M (2h) ; 6M 4m7 2h 5a (1m7)",
    "2h b27 1m6 5a (1m7) ; 4m7 2h 5a 1mM (2h)",
    "2h 57 1m6 >3,4,5 5a (1m7) ; 2h b27 1m7 >3,4,5 57 (1m6)",
    "2h 5a 1m7 6M (2h) ; 4m7 77 3M 6M (2h)",
    "2h 57 >-2,-1,1 2h 5a (1m6) ; 2h b27 >-2,-1,1 2h 57 (1m7)",
    "4m7 57 < 2h 5a (1m7) ; 2h b27 < 2h 57 (1m6)",
    "4m7 2h 5a 1m6 (1m6) ; 6M 2h 57 1m7 (1m7)",
}};

const struct Form pop_minor_changes = {MINOR_KEYS, 1, POP_ORDER, {
    "1m7 4j " AWAY " 4m7 57 (1m7) ; 6M 2m7 " AWAY " 2h 57 (1m7)",
    "3M 4j " AWAY " 2h 57 (1m7) ; 1m7 2m7 " AWAY " 4m7 57 (1m7)",
    "4j 4m7 " AWAY " 2h 57 (1m7) ; 2m7 57 " AWAY " 4m7 57 (1m7)",
    "6M 4j " AWAY " 2h 57 (1m7) ; 4j 57 " AWAY " 5s7 57 (1m7)",
    "2m7 4j " AWAY " 5s7 57 (1m7) ; 6M 4j " AWAY " 4m7 57 (1m7)",
    "1m7 4j " AWAY " 5s7 57 (1m7) ; 4j 4m7 " AWAY " 4m7 57 (1m7)",
    "4j 57 " AWAY " 1m7 4m7 (57 1m7) ; 2m7 57 " AWAY " 2h 57 (1m7)",
    "4j 4m7 " AWAY " 5s7 57 (1m7) ; 6M 2m7 " AWAY " 4m7 57 (1m7)",
    "4j 4m7 < 2h 57 (1m7) ; 6M 4j < 57 1m (1m)",
}};

const struct Form jazz_minor_changes = {MINOR_KEYS, 1, JAZZ_ORDER, {
    "1m7 2m7 " AWAY " 2h 5a (1m6) ; 2m7 57 " AWAY " 2h b27 (1m7)",
    "4j 4m7 " AWAY " 2h b27 (1m6) ; 2m7 5a " AWAY " 2h 57 (1m7)",
    "1m6 4j " AWAY " 2h 57 (1m6) ; 4m7 2m7 " AWAY " 2h 5a (1m7)",
    "2m7 b27 " AWAY " 2h 57 (1m7) ; 4j 57 " AWAY " 2h 5a (1m6)",
    "2m7 57 " AWAY " 4m7 5a (1m6) ; 1m7 4j " AWAY " 2h b27 (1m7)",
    "4j 4m7 " AWAY " 4m7 57 (1m6) ; 2m7 5a " AWAY " 2h b27 (1m7)",
    "6M 2m7 " AWAY " 2h 5a (1m7) ; 2m7 b27 " AWAY " 2h b27 (1m6)",
    "2m7 5a < 2h 57 (1m6) ; 4j 4m7 < 2h 5a (1m7)",
}};

#define POP_IN_THREE_KEYS_ROLES(more) \
    "(57 1M) 4m7 " AWAY " 2m7 (57 1M) " AWAY " 5a (1M) ;" \
    "(57 1M) b6M " AWAY " 5s7 (57 1M) " AWAY " 5a (1M) ;" \
    "(57 1M) b77 " AWAY " 4M (57 1M) " AWAY " 5a (1M) ;" \
    "(57 1M) b3M " AWAY " 5a (1M) " AWAY " 2m7 (57 1M)" more
static const struct Form earlier_pop_in_three_keys = {MAJOR_KEYS, 2, POP_ORDER, {POP_IN_THREE_KEYS_ROLES("")}};
#define POP_IV " ; (57 1M) 4m7 " AWAY " 2m7 (1M) " AWAY " 4M (57 1M)"
static const struct Form previous_pop_in_three_keys = {MAJOR_KEYS, 2, POP_ORDER, {
    POP_IN_THREE_KEYS_ROLES(POP_IV)
}, VARIED_ROOTS, &earlier_pop_in_three_keys};
#define MORE_POP_IN_THREE_KEYS \
    POP_IV \
        " ; (57 1M) b6M " AWAY " 4M (57 1M) " AWAY " 4m7 (1M)"
static const struct Form last_pop_in_three_keys = {MAJOR_KEYS, 2, POP_ORDER, {
    POP_IN_THREE_KEYS_ROLES(MORE_POP_IN_THREE_KEYS)
}, PLAGAL_ENDING, &previous_pop_in_three_keys};
const struct Form pop_in_three_keys = {MAJOR_KEYS, 2, POP_ORDER, {
    POP_IN_THREE_KEYS_ROLES(MORE_POP_IN_THREE_KEYS
        " ; (57 1M) 1M " AWAY " 4m7 (1M) " AWAY " 5s7 (57 1M)"
        " ; (57 1M) 2m7 " AWAY " 1M (57 1M) " AWAY " 4M (1M)"
        " ; (57 1M) b7M " AWAY " 4M (1M) " AWAY " 1M (57 1M)"
    )
}, CHORD_CHOICES, &last_pop_in_three_keys};
#undef MORE_POP_IN_THREE_KEYS
#undef POP_IV
#undef POP_IN_THREE_KEYS_ROLES

static const struct Form earlier_jazz_in_three_keys = {MAJOR_KEYS, 2, JAZZ_ORDER, {
    "(57 1M) 2h " AWAY " 2m7 (b27 1M) " AWAY " 5a (1M) ;"
    "(b27 1M) 4m7 " AWAY " 2h (5a 1M) " AWAY " 2m7 (57 1M) ;"
    "(57 1M) 2h " AWAY " 5a (1M) " AWAY " 2m7 (b27 1M) ;"
    "(b27 1M) b77 " AWAY " 2m7 (57 1M) " AWAY " 2h (5a 1M)"
}};

/* A shell leaves out the fifth. Put iiø7 in the heard cadence, in turn
 * in the first, second or third key, so its lowered fifth always sounds. */
#define JAZZ_IN_THREE_KEYS_ROLES(more) \
    "(2h 57 1M) 6m7 " AWAY " 2m7 (b27 1M) " AWAY " 5a (1M) ;" \
    "(b27 1M) 4m7 " AWAY " 6m7 (2h 5a 1M) " AWAY " 2m7 (57 1M) ;" \
    "(57 1M) 4m7 " AWAY " 5a (1M) " AWAY " 6m7 (2h b27 1M) ;" \
    "(2h b27 1M) b77 " AWAY " 2m7 (57 1M) " AWAY " 2m7 (5a 1M)" more
static const struct Form previous_jazz_in_three_keys = {MAJOR_KEYS, 2, JAZZ_ORDER, {JAZZ_IN_THREE_KEYS_ROLES("")}, FULL_CADENCES, &earlier_jazz_in_three_keys};
#define MORE_JAZZ_IN_THREE_KEYS \
    " ; (2h 57 1M) 4m7 " AWAY " 6m7 (b27 1M) " AWAY " 2m7 (1M)" \
        " ; (b27 1M) 6m7 " AWAY " 2m7 (2h 5a 1M) " AWAY " 4m7 (57 1M)" \
        " ; (57 1M) 6m7 " AWAY " 2m7 (1M) " AWAY " 4m7 (2h b27 1M)" \
        " ; (2h b27 1M) 4m7 " AWAY " 6m7 (57 1M) " AWAY " 4M (5a 1M)"
static const struct Form last_jazz_in_three_keys = {MAJOR_KEYS, 2, JAZZ_ORDER, {
    JAZZ_IN_THREE_KEYS_ROLES(MORE_JAZZ_IN_THREE_KEYS)
}, VARIED_ROOTS, &previous_jazz_in_three_keys};
const struct Form jazz_in_three_keys = {MAJOR_KEYS, 2, JAZZ_ORDER, {
    JAZZ_IN_THREE_KEYS_ROLES(MORE_JAZZ_IN_THREE_KEYS
        " ; (2h 57 1M) 1M " AWAY " 4M (b27 1M) " AWAY " 4M (1M)"
        " ; (b27 1M) 1M " AWAY " 4M (2h 5a 1M) " AWAY " 4M (57 1M)"
        " ; (57 1M) 1M " AWAY " 4M (1M) " AWAY " 4M (2h b27 1M)"
        " ; (2h b27 1M) 1M " AWAY " 4M (57 1M) " AWAY " 4M (5a 1M)"
    )
}, CHORD_CHOICES, &last_jazz_in_three_keys};
#undef MORE_JAZZ_IN_THREE_KEYS
#undef JAZZ_IN_THREE_KEYS_ROLES

/* The melody over so many chords, in songs that stay near home and in those that do not. */
static const struct Melody {
    const char *format, *line, *line_without_mercy;
} melodies[] = {
    {"M8+H2/4", "* 23 45 23 / 23 X 2 23",
     "* 23 k 2 / 23 X 2 23 ; * 23 45 23 / 23 k 2 23"},
    {"M6+W2/4", "* 23 23 / 23 X 2 ; * X 2 / 23 23 23",
     "* k 2 / 23 X 2 ; * X 2 / 23 k 2"},
    {"M6+H3/3", "* 23 / 23 X / 2 23",
     "* 23 / k 2 / X 2 ; * k / 2 X / 2 23 ; * X / 2 23 / k 2"},
    {"M4+H3/4", "* / 234 X / 2",
     "* / k 2 / 234 ; * / 23 k / 2"},
    {"M10", "* 23 / 23 45 23 / X 2 / 23 23 23",
     "* 23 / k 2 X / 2 678 / 23 X 2 ; * 23 / 23 X 2 / 678 23 / k 2 23"},
    {"M12", "* 23 23 / A = v / 23 45 23 / X 2 23",
     "* 23 23 / A = v / k 2 678 / 23 X 2 ; * 34 23 / A k 2 / 678 23 23 / X 2 23"},
};

/* Melodies that are only heard, with a note outside the key, over two, three or four chords. */
static const char *const leads[] = {"* 23 / k 2", "* / k 2 / 23", "* / 23 / k / 2"};

/* The four chords of a phrase, written one after the other. */
enum { CHORDS = 4 };

int first_with_role(const struct Form *form, int phrase)
{
    return strchr(form->order, form->order[phrase]) - form->order;
}

struct Text ways_of(const struct Form *form, int role)
{
    return whole_text(form->roles[role] ? form->roles[role] : form->roles[0]);
}

/* Some chords have too few colors that belong to the key. */
static int has_colors(const char *chord, int width)
{
    if (width == 5 && (*chord == '6' || strchr(chord, '^'))) return 0;
    return width < 4 || *chord != '3';
}

/* With three notes to a chord a dominant is told by nothing but its tritone, so it stays. */
static int is_fixed(const char *chord, int width)
{
    const char *quality = chord + strcspn(chord, "1234567") + 1;
    return width == 3 && (*quality == '7' || *quality == 'a');
}

static int chords_asked(struct Format format)
{
    return format.chords ? format.chords : CHORDS;
}

/* Reads the chords of a phrase. Those in parentheses are only heard. */
struct Reader {
    struct Text rest;
    char word[MAX_WORD];
    int chord;  /* The number of this chord, or NONE where the word is no chord to play. */
    int chords; /* So many have come. */
    int is_heard;
};

static int is_change(const char *word)
{
    return *word == '>' || *word == '<';
}

static int read_chord(struct Reader *reader)
{
    if (!next_word(&reader->rest, reader->word)) return 0;
    reader->is_heard |= *reader->word == '(';
    int is_to_play = !reader->is_heard && !is_change(reader->word);
    reader->chord = is_to_play ? reader->chords++ : NONE;
    if (strchr(reader->word, ')')) reader->is_heard = 0;
    return 1;
}

/* What a phrase asks for begins with one of its four chords. Where the key changes, both
 * sides are asked for. Returns the number of chords that it can begin with. */
static int list_starts(int starts[CHORDS], struct Text chords, struct Format format)
{
    struct Reader reader = {.rest = chords};
    int asked = chords_asked(format), fits[CHORDS], count = 0;
    int first_after_change = 0, has_changed = 0;
    while (read_chord(&reader)) {
        has_changed |= is_change(reader.word);
        if (reader.chord == NONE) continue;
        if (has_changed) first_after_change = reader.chord;
        has_changed = 0;
        fits[reader.chord] = has_colors(reader.word, format.width);
    }
    for (int start = 0; start + asked <= reader.chords; start++) {
        int is_possible = !first_after_change || (start < first_after_change &&
                                                  start + asked > first_after_change);
        for (int i = start; i < start + asked; i++) is_possible &= fits[i];
        if (is_possible) starts[count++] = start;
    }
    return count;
}

int song_ways(struct Text chords, const char *format)
{
    int starts[CHORDS];
    return list_starts(starts, chords, read_format(format));
}

/* Give a chord that is asked for the mark that calls up its rivals. */
static void append_marked(char *text, const char *chord, struct Format format)
{
    const char *bass = strchr(chord, '^');
    if (format.bass) {
        strncat(text, chord, strcspn(chord, "^"));
        strcat(text, "^?");
    } else if (format.chords && bass) {
        strcat(text, "/");
        strcat(text, bass + 1);
    } else {
        strcat(text, chord);
        if (format.chords && !is_fixed(chord, format.width))
            strcat(text, format.width == 3 ? "!" : "?");
    }
    if (format.has_links || format.bass == 2 * CHORDS) strcat(text, "~");
}

/* Write the chords once more. Those that are not asked for are only heard. */
static void mark_chords(char marked[MAX_TEXT], struct Text chords, struct Format format, int start,
                        int asked)
{
    struct Reader reader = {.rest = chords};
    marked[0] = '\0';
    while (read_chord(&reader)) {
        int is_to_play = reader.chord != NONE;
        if (is_to_play && reader.chord >= start && reader.chord < start + asked) {
            append_marked(marked, reader.word, format);
        } else {
            if (is_to_play) strcat(marked, "(");
            strcat(marked, reader.word);
            if (is_to_play) strcat(marked, ")");
        }
        strcat(marked, " ");
    }
}

static const char *find_melody(const struct Form *form, const char *format)
{
    for (int i = 0; i < (int)(sizeof melodies / sizeof *melodies); i++)
        if (!strcmp(melodies[i].format, format))
            return form->changes ? melodies[i].line_without_mercy : melodies[i].line;
    return NULL;
}

/* A role keeps the way of its chords for the whole song. */
static struct Text draw_role(const struct Form *form, int role, const char *format,
                             uint32_t seed)
{
    struct Text ways = ways_of(form, role), chords;
    dice_start(seed, role);
    do chords = part_of(ways, ';', roll(count_parts(ways, ';')));
    while (!song_ways(chords, format));
    return chords;
}

static int comes_to(const struct Harmony *harmony, struct Key key)
{
    for (int i = 0; i < harmony->count; i++)
        if (is_same_key(harmony->cells[i].key, key)) return 1;
    return is_same_key(harmony->last_key, key);
}

/* The third key is not the first one again. Once the music has left its home, only the last
 * phrase leads back. */
static int ends_well(const struct Form *form, const struct Harmony *harmony, int number,
                     const struct Plan *plan)
{
    int is_at_home = is_same_key(plan->start, plan->home);
    if (!form->changes) return 1;
    if (form->changes == 2 && is_same_key(harmony->last_key, plan->start)) return 0;
    if (number == PHRASES - 1) return is_same_key(harmony->last_key, plan->home);
    return is_at_home || !comes_to(harmony, plan->home);
}

void write_song_subject(struct Subject *subject, char chords_to_play[MAX_TEXT],
                        const struct Form *form, const char *format_text, struct Text chords,
                        int way)
{
    struct Format format = read_format(format_text);
    int asked = chords_asked(format), starts[CHORDS];
    list_starts(starts, chords, format);
    mark_chords(chords_to_play, chords, format, starts[way], asked);
    *subject = (struct Subject){.modes = form->mode, .format = format_text, .harmony = chords_to_play,
                                .line = find_melody(form, format_text),
                                .lead = format.melody ? NULL : leads[asked - 2]};
}

int draw_song_phrase(struct Phrase *phrase, const struct Form *form, const char *format,
                     int number, uint32_t seed, uint32_t page, struct Plan *plan)
{
    enum { TRIES = 200 };
    char chords_to_play[MAX_TEXT];
    struct Text chords = draw_role(form, form->order[number] - 'a', format, seed);
    int ways = song_ways(chords, format);
    dice_start(seed, page);
    for (int i = 0; i < TRIES; i++) {
        struct Subject subject;
        write_song_subject(&subject, chords_to_play, form, format, chords, roll(ways));
        plan->harmony_way = 0;
        plan->line_way = roll(line_ways(&subject));
        if (draw_phrase(phrase, &subject, plan) &&
            ends_well(form, &phrase->harmony, number, plan)) return 1;
    }
    return 0;
}
