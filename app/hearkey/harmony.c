/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "harmony.h"

#include <string.h>

#include "dice.h"

enum { MAX_CHORDS = 24 };

/* What a text says about a chord, in semitones: the root and the bass above the tonic, the
 * others above the root. */
struct Spelling {
    int8_t step; /* Of the key. */
    int root, third, fifth, seventh, bass;
    int is_altered;
    uint16_t colors;
};

struct Chords {
    int count;
    struct Chord list[MAX_CHORDS];
};

uint16_t one_tone(int pitch)
{
    return 1 << pitch_class(pitch);
}

int has_tone(uint16_t tones, int pitch)
{
    return tones >> pitch_class(pitch) & 1;
}

int count_tones(uint16_t tones)
{
    return __builtin_popcount(tones);
}

uint16_t tones_of(const struct Chord *chord)
{
    return chord->upper | 1 << chord->bass;
}

uint16_t scale_of(struct Key key)
{
    uint16_t tones = 0;
    for (int i = 0; i < STEPS_PER_OCTAVE; i++) tones |= one_tone(key.tonic + key_scale(key)[i]);
    return tones;
}

/* The third, the fifth, the seventh and the colors by their semitones above the root. */
static int steps_above_root(const struct Chord *chord, int semitones)
{
    static const uint8_t steps[OCTAVE] = {0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6};
    int third = pitch_class(chord->third - chord->root);
    int fifth = chord->fifth == NONE ? NONE : pitch_class(chord->fifth - chord->root);
    if (semitones == MINOR_THIRD && third == MAJOR_THIRD) return 1;
    if (semitones == DIMINISHED_FIFTH && fifth != DIMINISHED_FIFTH) return 3;
    if (semitones == MAJOR_SIXTH && fifth == DIMINISHED_FIFTH) return 6;
    return steps[semitones];
}

int written_step(const struct Cell *cell, int pitch)
{
    const struct Chord *chord = &cell->chord;
    int plain = step_in_key(pitch, cell->key);
    if (has_tone(scale_of(cell->key), pitch)) return plain;
    if (chord->step == NONE || !has_tone(tones_of(chord), pitch)) return plain;
    int above = steps_above_root(chord, pitch_class(pitch - chord->root));
    int step = scale_degree(chord->step + above);
    int needs_two_signs = distance(accidental_on_step(pitch, step, cell->key), 0) > 1;
    return needs_two_signs ? plain : step;
}

int step_in_moved_chord(const struct Cell *cell, int pitch, int shift)
{
    const struct Chord *chord = &cell->chord;
    struct Key key = key_on(cell->key.tonic + shift, cell->key.is_minor);
    if (chord->step == NONE || !has_tone(chord->upper, pitch)) {
        int bass = letter_on_step(pitch + shift, written_step(cell, pitch), key, 0);
        return scale_degree(bass - tonic_letter(key));
    }
    int root = letter_on_step(chord->root + shift, chord->step, key, 0);
    int above = steps_above_root(chord, pitch_class(pitch - chord->root));
    return scale_degree(root - tonic_letter(key) + above);
}

/* Reading a chord. */

/* Semitones above the tonic. Degrees count from one. */
static int degree_of(struct Key key, int number)
{
    return key_scale(key)[scale_degree(number - 1)];
}

static int read_degree(const char **text, struct Key key)
{
    int shift = read_signs(text);
    return degree_of(key, *(*text)++ - '0') + shift;
}

/* Semitones above the root, counted as in a major scale. */
static int read_color(const char **text)
{
    int shift = read_signs(text);
    return MAJOR[scale_degree(read_number(text) - 1)] + shift;
}

/* The notes that the key puts on one of its degrees. */
static struct Spelling chord_of_key(struct Key key, int number, int has_seventh)
{
    int root = degree_of(key, number);
    return (struct Spelling){
        .root = root,
        .step = scale_degree(number - 1),
        .third = pitch_class(degree_of(key, number + 2) - root),
        .fifth = pitch_class(degree_of(key, number + 4) - root),
        .seventh = has_seventh ? pitch_class(degree_of(key, number + 6) - root) : NONE,
        .bass = root,
    };
}

enum Quality {
    PLAIN_MAJOR, PLAIN_MINOR, DIMINISHED, SUSPENDED, SIXTH, MINOR_SIXTH, SEVENTH,
    MINOR_WITH_SEVENTH, MAJOR_WITH_SEVENTH, MINOR_WITH_MAJOR_SEVENTH, SUSPENDED_SEVENTH,
    HALF_DIMINISHED, DIMINISHED_SEVENTH
};

static void set_quality(struct Spelling *chord, enum Quality quality)
{
    static const struct {
        int8_t third, fifth, seventh;
    } intervals[] = {
        [PLAIN_MAJOR] = {MAJOR_THIRD, PERFECT_FIFTH, NONE},
        [PLAIN_MINOR] = {MINOR_THIRD, PERFECT_FIFTH, NONE},
        [DIMINISHED] = {MINOR_THIRD, DIMINISHED_FIFTH, NONE},
        [SUSPENDED] = {PERFECT_FOURTH, PERFECT_FIFTH, NONE},
        [SIXTH] = {MAJOR_THIRD, PERFECT_FIFTH, MAJOR_SIXTH},
        [MINOR_SIXTH] = {MINOR_THIRD, PERFECT_FIFTH, MAJOR_SIXTH},
        [SEVENTH] = {MAJOR_THIRD, PERFECT_FIFTH, MINOR_SEVENTH},
        [MINOR_WITH_SEVENTH] = {MINOR_THIRD, PERFECT_FIFTH, MINOR_SEVENTH},
        [MAJOR_WITH_SEVENTH] = {MAJOR_THIRD, PERFECT_FIFTH, MAJOR_SEVENTH},
        [MINOR_WITH_MAJOR_SEVENTH] = {MINOR_THIRD, PERFECT_FIFTH, MAJOR_SEVENTH},
        [SUSPENDED_SEVENTH] = {PERFECT_FOURTH, PERFECT_FIFTH, MINOR_SEVENTH},
        [HALF_DIMINISHED] = {MINOR_THIRD, DIMINISHED_FIFTH, MINOR_SEVENTH},
        [DIMINISHED_SEVENTH] = {MINOR_THIRD, DIMINISHED_FIFTH, MAJOR_SIXTH},
    };
    chord->third = intervals[quality].third;
    chord->fifth = intervals[quality].fifth;
    chord->seventh = intervals[quality].seventh;
}

/* Turn a chord of the key into another kind if the text names one. */
static void read_quality(const char **text, struct Spelling *chord)
{
    static const struct {
        char name[3];
        uint8_t quality;
    } names[] = {
        {"mM", MINOR_WITH_MAJOR_SEVENTH}, {"m7", MINOR_WITH_SEVENTH}, {"m6", MINOR_SIXTH},
        {"o7", DIMINISHED_SEVENTH}, {"s7", SUSPENDED_SEVENTH}, {"h", HALF_DIMINISHED},
        {"M", MAJOR_WITH_SEVENTH}, {"7", SEVENTH}, {"a", SEVENTH}, {"6", SIXTH},
        {"j", PLAIN_MAJOR}, {"m", PLAIN_MINOR}, {"o", DIMINISHED}, {"s", SUSPENDED},
    };
    for (int i = 0; i < (int)(sizeof names / sizeof *names); i++) {
        int length = strlen(names[i].name);
        if (strncmp(*text, names[i].name, length)) continue;
        chord->is_altered = **text == 'a';
        set_quality(chord, names[i].quality);
        *text += length;
        return;
    }
}

static struct Spelling read_spelling(const char **text, struct Key key)
{
    int shift = read_signs(text), number = *(*text)++ - '0', has_seventh = **text == '*';
    if (has_seventh) (*text)++;
    struct Spelling chord = chord_of_key(key, number, has_seventh);
    if (shift) {
        chord.bass = chord.root += shift;
        chord.third = MAJOR_THIRD;
        chord.fifth = PERFECT_FIFTH;
        if (has_seventh) chord.seventh = MINOR_SEVENTH;
    }
    read_quality(text, &chord);
    if (**text == ':') {
        (*text)++;
        chord.third = pitch_class(degree_of(key, number + *(*text)++ - '1') - chord.root);
        chord.fifth = NONE;
    }
    if (**text == '.') chord.fifth = NONE;
    while (**text == '.') {
        (*text)++;
        if (**text && strchr("b#123456789", **text)) chord.colors |= one_tone(read_color(text));
    }
    return chord;
}

/* The rivals of a chord. */

static void add_chord(struct Chords *chords, struct Key key, struct Spelling chord, int width)
{
    if (width == 3 && chord.seventh != NONE) {
        chord.fifth = NONE;
        chord.colors = 0;
    }
    int root = key.tonic + chord.root;
    struct Chord result = {
        .root = pitch_class(root),
        .step = chord.step,
        .third = pitch_class(root + chord.third),
        .fifth = chord.fifth == NONE ? NONE : pitch_class(root + chord.fifth),
        .seventh = chord.seventh == NONE ? NONE : pitch_class(root + chord.seventh),
        .bass = pitch_class(key.tonic + chord.bass),
        .upper = one_tone(root) | one_tone(root + chord.third),
    };
    if (result.fifth != NONE) result.upper |= one_tone(result.fifth);
    if (result.seventh != NONE) result.upper |= one_tone(result.seventh);
    for (int i = 0; i < OCTAVE; i++)
        if (has_tone(chord.colors, i)) result.upper |= one_tone(root + i);
    if (chords->count < MAX_CHORDS) chords->list[chords->count++] = result;
}

/* Chords that a piece may put on the same root. Only the third changes, or only the seventh,
 * or where the fifth is lowered the fifth and the seventh. */
static void add_qualities(struct Chords *chords, struct Key key, struct Spelling chord, int width)
{
    enum { MEMBERS = 3 };
    static const uint8_t triads[MEMBERS] = {PLAIN_MAJOR, PLAIN_MINOR, SUSPENDED};
    static const uint8_t minor[MEMBERS] = {MINOR_WITH_SEVENTH, SEVENTH, SUSPENDED_SEVENTH};
    static const uint8_t major[MEMBERS] = {MAJOR_WITH_SEVENTH, SEVENTH, SIXTH};
    static const uint8_t lowered[MEMBERS] = {MINOR_WITH_SEVENTH, HALF_DIMINISHED,
                                             DIMINISHED_SEVENTH};
    const uint8_t *family = chord.seventh == NONE ? triads :
        chord.seventh == MAJOR_SEVENTH ? major :
        chord.fifth == DIMINISHED_FIFTH && width != 3 ? lowered : minor;
    for (int i = 0; i < MEMBERS; i++) {
        set_quality(&chord, family[i]);
        add_chord(chords, key, chord, width);
    }
}

static void add_colors(struct Chords *chords, struct Key key, struct Spelling chord, int width)
{
    static const uint8_t altered[] = {1, 2, 3}, half_diminished[] = {2, 5, 8};
    static const uint8_t suspended[] = {1, 2, 9}, minor[] = {2, 5, 9}, major[] = {2, 6, 9};
    int is_diminished = chord.fifth == DIMINISHED_FIFTH, is_minor = chord.third == MINOR_THIRD;
    int is_suspended = chord.third == PERFECT_FOURTH;
    if (width == 3 || (width == 4 && (is_diminished || is_suspended))) {
        add_qualities(chords, key, chord, width);
        return;
    }
    const uint8_t *family = chord.is_altered ? altered : is_diminished ? half_diminished :
        is_suspended ? suspended : is_minor ? minor : major;
    /* Four notes have room for the fifth or a color. The fifth takes the place of the raised
     * fourth, or in a minor chord of the sixth. */
    int fifth_replaces = width == 5 || chord.is_altered ? NONE : is_minor ? 2 : 1;
    for (int i = 0; i < 3; i++) {
        struct Spelling rival = chord;
        if (i != fifth_replaces) rival.colors = 1 << family[i];
        if (width == 4 && rival.colors) rival.fifth = NONE;
        add_chord(chords, key, rival, width);
    }
}

static void add_basses(struct Chords *chords, struct Key key, struct Spelling chord, int width)
{
    const int members[] = {0, chord.third, chord.fifth};
    for (int i = 0; i < 3; i++) {
        chord.bass = chord.root + members[i];
        add_chord(chords, key, chord, width);
    }
}

static void add_single_notes(struct Chords *chords)
{
    for (int i = 0; i < OCTAVE; i++)
        chords->list[chords->count++] = (struct Chord){
            .root = i, .third = NONE, .fifth = NONE, .seventh = NONE, .bass = i, .step = NONE,
            .upper = one_tone(i)};
}

static void add_chords_over(struct Chords *chords, struct Key key, int number, int width)
{
    enum { FIFTH = 4, THIRD = 2 }; /* In steps of the scale. */
    for (int below = 0; below <= FIFTH; below += THIRD) {
        struct Spelling chord = chord_of_key(key, number + STEPS_PER_OCTAVE - below, width >= 4);
        chord.bass = degree_of(key, number);
        add_chord(chords, key, chord, width);
    }
}

static int skip_mark(const char **text, const char *mark)
{
    int length = strlen(mark);
    if (strncmp(*text, mark, length)) return 0;
    *text += length;
    return 1;
}

/* One chord with all its rivals. */
static void read_chord(struct Chords *chords, const char **text, struct Key key, int width)
{
    if (skip_mark(text, "0")) {
        add_single_notes(chords);
        return;
    }
    if (skip_mark(text, "/")) {
        add_chords_over(chords, key, *(*text)++ - '0', width);
        return;
    }
    struct Spelling chord = read_spelling(text, key);
    if (skip_mark(text, "!")) {
        add_qualities(chords, key, chord, width);
        return;
    }
    if (skip_mark(text, "?")) {
        add_colors(chords, key, chord, width);
        return;
    }
    if (chord.is_altered) chord.colors = one_tone(1);
    if (skip_mark(text, "^?")) {
        add_basses(chords, key, chord, width);
        return;
    }
    if (skip_mark(text, "^")) chord.bass = read_degree(text, key);
    add_chord(chords, key, chord, width);
}

/* Drawing. */

/* The notes of the chord, and the notes of the key that lie neither a semitone above one of
 * them nor right below its third or its major seventh. */
static uint16_t tones_at_rest(const struct Chord *chord, struct Key key)
{
    uint16_t avoided = one_tone(chord->third - 1);
    if (chord->seventh == pitch_class(chord->root + MAJOR_SEVENTH))
        avoided |= one_tone(chord->seventh - 1);
    for (int i = 0; i < OCTAVE; i++)
        if (has_tone(tones_of(chord), i)) avoided |= one_tone(i + 1);
    return tones_of(chord) | (scale_of(key) & ~avoided);
}

/* The notes of the key that lie beside a note of the chord from outside the key and are not part
 * of the chord themselves. */
static uint16_t tones_that_rub(const struct Chord *chord, struct Key key)
{
    uint16_t scale = scale_of(key), own = tones_of(chord), beside = 0;
    for (int i = 0; i < OCTAVE; i++)
        if (has_tone(own & ~scale, i)) beside |= one_tone(i - 1) | one_tone(i + 1);
    return scale & ~own & beside;
}

/* A chord that nobody has to play has no rivals. The chord is drawn if its number is zero. */
static struct Cell draw_cell(const char *text, struct Key key, int is_asked, int width, int number)
{
    enum { ANY_LINK = 0, ALL_TONES = (1 << OCTAVE) - 1 };
    struct Chords chords = {0};
    do read_chord(&chords, &text, key, is_asked ? width : 0);
    while (skip_mark(&text, "|"));
    /* A model names its extension within the same choices as the exercise.
     * The common tones and the registers still depend on all of them. */
    int choice = number ? number % chords.count : roll(chords.count);
    if (skip_mark(&text, "=")) {
        int color = read_color(&text);
        for (choice = 0; choice < chords.count; choice++) {
            const struct Chord *candidate = &chords.list[choice];
            if (has_tone(candidate->upper, candidate->root + color)) break;
        }
        if (choice == chords.count) return (struct Cell){0};
    }
    const struct Chord *chosen = &chords.list[choice];
    struct Cell cell = {
        .key = key,
        .chord = *chosen,
        .link = *text == '~' ? ANY_LINK : NONE,
        .top = NONE,
        .is_asked = is_asked,
        .common = width ? ALL_TONES : chosen->upper,
        .resting = ALL_TONES,
    };
    for (int i = 0; i < chords.count; i++) {
        const struct Chord *rival = &chords.list[i];
        if (width ? rival->bass != chosen->bass : rival != chosen) continue;
        cell.rivals++;
        cell.common &= tones_of(rival);
        cell.possible |= tones_of(rival);
        cell.resting &= tones_at_rest(rival, key);
        cell.rubbing |= tones_that_rub(rival, key);
    }
    return cell;
}

static int draw_tone(uint16_t tones)
{
    for (int skip = roll(count_tones(tones)); skip; skip--) tones &= tones - 1;
    return __builtin_ctz(tones);
}

/* The bass moves on to another note of the chord, or by a step within the key or a semitone
 * outside it to the next bass. A note that only some of the rivals have would give the chord
 * away, and one that the bass has elsewhere is known by its sound. Zero if none is left. */
static int draw_link(struct Harmony *harmony, int i)
{
    struct Cell *cell = &harmony->cells[i], *next = i + 1 < harmony->count ? cell + 1 : NULL;
    struct Key key = next ? next->key : cell->key;
    int goal = next ? next->chord.bass : key.tonic;
    uint16_t beside = one_tone(goal - 1) | one_tone(goal + 1);
    uint16_t steps = scale_of(key) & (one_tone(goal - 2) | one_tone(goal + 2));
    uint16_t tones = cell->common | steps | beside;
    for (int j = 0; j < harmony->count; j++) {
        tones &= ~one_tone(harmony->cells[j].chord.bass);
        if (j < i && harmony->cells[j].link != NONE) tones &= ~one_tone(harmony->cells[j].link);
    }
    if (tones) cell->link = draw_tone(tones);
    return tones != 0;
}

/* All rivals have it. Where it can be avoided it is no root right above a major seventh. */
uint16_t tops_of(const struct Cell *cell)
{
    uint16_t clear = cell->common;
    for (int i = 0; i < OCTAVE; i++)
        if (has_tone(cell->possible, i - 1)) clear &= ~one_tone(i);
    return clear ? clear : cell->common;
}

int may_rub_against_third(const struct Cell *cell)
{
    int major = cell->chord.root + MAJOR_THIRD, minor = cell->chord.root + MINOR_THIRD;
    return has_tone(cell->common, major) && has_tone(cell->possible, minor);
}

/* What a progression needs. */

static int is_step(int move)
{
    return move == 1 || move == 2 || move == OCTAVE - 1 || move == OCTAVE - 2;
}

static int goes_up(int move)
{
    return move >= 1 && move <= MINOR_THIRD;
}

static int goes_down(int move)
{
    return goes_up(OCTAVE - move);
}

/* How often the bass does these things in the chords that have to be played. */
struct BassLine {
    int moves, steps, ups, downs, inversions, foreign_links, passing_links;
};

static struct BassLine study_bass(const struct Harmony *harmony)
{
    struct BassLine line = {0};
    const struct Cell *before = NULL;
    for (int i = 0; i < harmony->count; i++) {
        const struct Cell *cell = &harmony->cells[i];
        if (!cell->is_asked) continue;
        line.inversions += cell->chord.bass != cell->chord.root;
        if (before) {
            int move = pitch_class(cell->chord.bass - before->chord.bass);
            line.moves++;
            line.steps += is_step(move);
            line.ups += goes_up(move);
            line.downs += goes_down(move);
        }
        before = cell;
        if (cell->link == NONE) continue;
        line.foreign_links += !has_tone(scale_of(cell->key), cell->link);
        if (i + 1 == harmony->count) continue;
        int in = pitch_class(cell->link - cell->chord.bass);
        int out = pitch_class(cell[1].chord.bass - cell->link);
        line.passing_links += is_step(in) && is_step(out) && goes_up(in) == goes_up(out);
    }
    return line;
}

static int count_keys(const struct Harmony *harmony)
{
    uint16_t tonics = 0;
    for (int i = 0; i < harmony->count; i++) tonics |= one_tone(harmony->cells[i].key.tonic);
    return count_tones(tonics);
}

static int has_what_it_needs(const struct Harmony *harmony, const char *need)
{
    struct BassLine line = study_bass(harmony);
    if (!strcmp(need, "steps")) return line.steps + 1 == line.moves;
    if (!strcmp(need, "run")) return line.ups == line.moves || line.downs == line.moves;
    if (!strcmp(need, "inversion")) return line.inversions > 0;
    if (!strcmp(need, "foreign")) return line.foreign_links > 0;
    if (!strcmp(need, "pass")) return line.passing_links > 0;
    if (!strcmp(need, "keys")) return count_keys(harmony) == 3;
    return 0;
}

/* The key of a degree is minor where its triad is. */
static struct Key key_on_degree(struct Key key, int number)
{
    struct Spelling chord = chord_of_key(key, number, 0);
    return key_on(key.tonic + chord.root, chord.third == MINOR_THIRD);
}

static struct Key move_key(struct Text moves, struct Key key)
{
    const char *move = part_of(moves, ',', roll(count_parts(moves, ','))).at;
    if (*move == 'r') return relative_key(key);
    if (*move == 'p') return key_on(key.tonic, !key.is_minor);
    if (*move == ':') return key_on_degree(key, move[1] - '0');
    return key_on(key.tonic + read_number(&move), key.is_minor);
}

int stays_in_key(const struct Harmony *harmony)
{
    for (int i = 0; i < harmony->count; i++)
        if (!is_same_key(harmony->cells[i].key, harmony->last_key)) return 0;
    return 1;
}

int draw_harmony(struct Harmony *harmony, struct Text text, struct Key start, struct Key home,
                 int width, int first_chord)
{
    char word[MAX_WORD], need[MAX_WORD] = "";
    struct Key key = start;
    int is_asked = 1;
    *harmony = (struct Harmony){0};
    while (next_word(&text, word)) {
        if (*word == '=') {
            strcpy(need, word + 1);
        } else if (*word == '<' || *word == '>') {
            key = *word == '<' ? home : move_key(whole_text(word + 1), key);
            harmony->last_change = harmony->count;
        } else {
            const char *chord = word;
            if (skip_mark(&chord, "(")) is_asked = 0;
            struct Cell cell = draw_cell(chord, key, is_asked, width, is_asked ? first_chord : 0);
            if (!cell.rivals) return 0;
            harmony->cells[harmony->count++] = cell;
            if (is_asked) first_chord = 0;
            if (strchr(word, ')')) is_asked = 1;
        }
    }
    harmony->last_key = key;
    for (int i = 0; i < harmony->count; i++)
        if (harmony->cells[i].link != NONE && !draw_link(harmony, i)) return 0;
    for (int i = 0; i < harmony->count; i++)
        if (width && harmony->cells[i].is_asked)
            harmony->cells[i].top = draw_tone(tops_of(&harmony->cells[i]));
    return !*need || has_what_it_needs(harmony, need);
}
