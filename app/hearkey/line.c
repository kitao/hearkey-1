/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "line.h"

#include <string.h>

#include "dice.h"

enum { MAX_SPAN = 2 * OCTAVE, SEMITONES = (1 << OCTAVE) - 1 };

static int sign_of(int number)
{
    return (number > 0) - (number < 0);
}

/* The note of a scale that lies this many steps up or down. */
static int step_from(int pitch, int steps, uint16_t scale)
{
    int side = sign_of(steps);
    for (steps *= side; steps; steps -= has_tone(scale, pitch)) pitch += side;
    return pitch;
}

static int steps_between(int from, int to, uint16_t scale)
{
    int side = sign_of(to - from), steps = 0;
    while (from != to) {
        from += side;
        steps += has_tone(scale, from);
    }
    return side * steps;
}

/* Collecting options. */

static void add(struct Options *options, int pitch, int target)
{
    if (options->count < MAX_OPTIONS)
        options->list[options->count++] = (struct Option){pitch, target};
}

static void add_steps(struct Options *options, int pitch, int least, int most, uint16_t scale)
{
    for (int steps = least; steps <= most; steps++)
        for (int side = -1; side <= 1; side += 2)
            add(options, step_from(pitch, side * steps, scale), 0);
}

/* The notes of a set that lie ahead on one side, up to so many semitones away. */
static void add_ahead(struct Options *options, int pitch, int side, int reach, uint16_t tones)
{
    for (int distance = 1; distance <= reach; distance++)
        if (has_tone(tones, pitch + side * distance)) add(options, pitch + side * distance, 0);
}

static void add_near(struct Options *options, int pitch, int reach, uint16_t tones)
{
    add_ahead(options, pitch, -1, reach, tones);
    add_ahead(options, pitch, 1, reach, tones);
}

/* A note and the two beside it, if there are any. */
static void add_around(struct Options *options, int middle, uint16_t beside)
{
    if (beside) add(options, step_from(middle, -1, beside), 0);
    add(options, middle, 0);
    if (beside) add(options, step_from(middle, 1, beside), 0);
}

/* Sets of notes. */

/* Not every chord has a third or a seventh. */
static uint16_t one_or_none(int pitch)
{
    return pitch == NONE ? 0 : one_tone(pitch);
}

static uint16_t tones_of_group(const struct Line *line)
{
    uint16_t tones = 0;
    for (int i = line->start_of_group; i < line->count; i++) tones |= one_tone(line->pitches[i]);
    return tones;
}

/* The ninth, the eleventh and the thirteenth, as far as the kind of chord has them. */
static uint16_t colors_of(const struct Chord *chord)
{
    int is_minor = has_tone(chord->upper, chord->root + 3);
    uint16_t colors = one_tone(chord->root + 2) | one_tone(chord->root + (is_minor ? 5 : 6));
    return is_minor ? colors : colors | one_tone(chord->root + 9);
}

static uint16_t tones_above(int root, const uint8_t *distances, int count)
{
    uint16_t tones = 0;
    for (int i = 0; i < count; i++) tones |= one_tone(root + distances[i]);
    return tones;
}

/* The altered scale of a dominant. */
static uint16_t altered_scale(int root)
{
    static const uint8_t distances[] = {0, 1, 3, 4, 6, 8, 10};
    return tones_above(root, distances, sizeof distances);
}

static uint16_t guide_tones_of(const struct Chord *chord)
{
    return one_or_none(chord->third) | one_or_none(chord->seventh);
}

/* The notes that a word walks on, or none. */
static uint16_t tones_to_walk(char word, const struct Cell *cell)
{
    static const uint8_t pentatonic[] = {0, 2, 4, 7, 9};
    const struct Chord *chord = &cell->chord;
    const int home = cell->key.tonic;
    switch (word) {
    case 'c': return tones_of(chord);
    case 'G': return guide_tones_of(chord) | one_or_none(chord->fifth);
    case 'p': return tones_above(home, pentatonic, sizeof pentatonic);
    case 'q': return altered_scale(chord->root);
    default: return 0;
    }
}

const int alterations[ALTERATIONS] = {3, 6, 10};

/* The middle notes that a word goes around, or none. */
static uint16_t tones_to_circle(char word, const struct Cell *cell)
{
    const struct Chord *chord = &cell->chord;
    const int home = cell->key.tonic;
    const uint16_t scale = scale_of(cell->key), foreign = chord->upper & ~scale;
    const uint16_t root = one_tone(chord->root);
    switch (word) {
    case 'x': {
        uint16_t group = 0;
        for (int i = 0; i < ALTERATIONS; i++) group |= one_tone(home + alterations[i]);
        return group;
    }
    case 'X': case 'Y': return ~scale & SEMITONES;
    case 'f': return one_tone(home + 9);
    case 'l': return one_tone(home + 11);
    case 'o': return foreign & ~root ? foreign & ~root : foreign;
    case 'j': return guide_tones_of(chord);
    case 'e': return colors_of(chord);
    case 'Q': return one_tone(chord->root + 3) | one_tone(chord->root + 6);
    default: return 0;
    }
}

/* What lies beside such a middle note. */
static uint16_t tones_beside(const char *word, const struct Cell *cell)
{
    if (word[1] == '\'') return 0;
    switch (*word) {
    case 'j': return scale_of(cell->key);
    case 'e': return tones_of(&cell->chord);
    case 'Q': return altered_scale(cell->chord.root);
    default: return SEMITONES;
    }
}

static void add_degrees(struct Options *options, const char *degrees, struct Key key)
{
    int shift = read_signs(&degrees);
    for (int step = 0; step < STEPS_PER_OCTAVE; step++)
        if (!*degrees || strchr(degrees, '1' + step))
            add(options, scale_pitch(key.tonic, key_scale(key), step) + shift, 0);
}

/* A line begins with each note equally often, however many ways lead to it. */
static void keep_different_notes(struct Options *options)
{
    uint16_t seen = 0;
    int count = 0;
    for (int i = 0; i < options->count; i++) {
        struct Option option = options->list[i];
        if (!has_tone(seen, option.pitch)) options->list[count++] = option;
        seen |= one_tone(option.pitch);
    }
    options->count = count;
}

static void add_first(struct Options *options, const char *word, const struct Cell *cell)
{
    uint16_t walked = tones_to_walk(*word, cell), circled = tones_to_circle(*word, cell);
    if (*word == 'g') walked = guide_tones_of(&cell->chord);
    if (!walked && !circled) add_degrees(options, word, cell->key);
    for (int pitch = cell->key.tonic; pitch < cell->key.tonic + OCTAVE; pitch++) {
        if (has_tone(walked, pitch)) add(options, pitch, 0);
        if (has_tone(circled, pitch)) add_around(options, pitch, tones_beside(word, cell));
    }
    keep_different_notes(options);
}

/* Keep the same range of motion as in Three Notes, including across Do. */
static int close_to(int pitch, int last)
{
    return within_octave(pitch, last - MAJOR_THIRD);
}

static void add_chromatic_steps(struct Options *options, int last, const struct Cell *cell)
{
    struct Options choices = {0};
    add_first(&choices, "x", cell);
    for (int i = 0; i < choices.count; i++) {
        int pitch = close_to(choices.list[i].pitch, last);
        if (pitch <= last + MAJOR_THIRD) add(options, pitch, 0);
    }
}

/* Draw only reachable steps. With two copies, the remaining copy of the
 * last pitch gets the same weight as a pitch still available twice. */
void plan_chromatic(struct Outline *outline, struct Key key, int row, int copies)
{
    enum { CHOICES = SHORT_LINES * NOTES_PER_LINE, TRIES = 100 };
    struct Options choices = {0};
    add_first(&choices, "x", &(struct Cell){.key = key});
    for (int attempt = 0; attempt < TRIES; attempt++) {
        uint8_t remaining[CHOICES], notes[2 * CHOICES];
        memset(remaining, copies, sizeof remaining);
        int last = 0, n;
        for (n = 0; n < copies * CHOICES; n++) {
            uint8_t candidates[2 * CHOICES];
            int count = 0;
            for (int i = 0; i < CHOICES; i++) {
                if (!remaining[i]) continue;
                int pitch = choices.list[i].pitch;
                int follows = n % NOTES_PER_LINE;
                if (follows && close_to(pitch, last) > last + MAJOR_THIRD) continue;
                candidates[count++] = i;
                if (remaining[i] == 2 || (follows && pitch == last)) candidates[count++] = i;
            }
            if (!count) break;
            int index = candidates[roll(count)];
            remaining[index]--;
            last = notes[n] = choices.list[index].pitch;
        }
        if (n != copies * CHOICES) continue;
        for (int i = 0; i < NOTES_PER_LINE; i++)
            outline->pitches[i] = 1 + pitch_class(notes[row * NOTES_PER_LINE + i]);
        return;
    }
    /* No complete deal. The free line still has the same reach. */
}

/* Going on. */

/* All three notes lie on the same side of the note before. */
static void add_circles(struct Options *options, const char *word, int last,
                        const struct Cell *cell)
{
    uint16_t circled = tones_to_circle(*word, cell), beside = tones_beside(word, cell);
    int needs_leap = *word == 'Y';
    int nearest = needs_leap ? PERFECT_FOURTH : 1;
    int farthest = needs_leap ? MAJOR_SIXTH : DIMINISHED_FIFTH;
    for (int side = -1; side <= 1; side += 2)
        for (int distance = nearest; distance <= farthest; distance++) {
            int middle = last + side * distance;
            int inner = beside ? step_from(middle, -side, beside) : middle;
            if (has_tone(circled, middle) && sign_of(inner - last) == side)
                add_around(options, middle, beside);
        }
}

/* From the third of the chord before to the seventh of this one, or the other way round. */
static void add_guide_tones(struct Options *options, const struct Line *line,
                            const struct Harmony *harmony)
{
    const struct Chord *chord = &harmony->cells[line->cell].chord;
    int last = line->pitches[line->count - 1], landing = line->count - 1;
    while (landing && line->cells[landing - 1] == line->cells[landing]) landing--;
    int third = harmony->cells[line->cells[landing]].chord.third;
    uint16_t goal = one_or_none(pitch_class(line->pitches[landing]) == third ? chord->seventh
                                                                             : chord->third);
    if (has_tone(goal, last)) add(options, last, 0);
    add_near(options, last, DIMINISHED_FIFTH, goal);
}

/* Up to two semitones beside a note of the next chord, which becomes the goal. */
static void add_approaches(struct Options *options, int last, uint16_t next)
{
    for (int goal = last - PERFECT_FOURTH; goal <= last + PERFECT_FOURTH; goal++)
        for (int side = -2; has_tone(next, goal) && side <= 2; side++)
            if (side && goal + side != last) add(options, goal + side, goal);
}

/* The notes of a chord that go down by a step to a note of the next one. */
static uint16_t tones_to_hold(uint16_t own, uint16_t next, uint16_t scale)
{
    uint16_t tones = 0;
    for (int i = 0; i < OCTAVE; i++)
        if (has_tone(own & ~next, i) && has_tone(next, step_from(i, -1, scale)))
            tones |= one_tone(i);
    return tones;
}

/* The step at the same place of the first group, as large or up to so much larger or
 * smaller. */
static void add_imitations(struct Options *options, const struct Line *line, int tolerance,
                           const struct Harmony *harmony)
{
    int place = line->count - line->start_of_group, last = line->pitches[line->count - 1];
    uint16_t scale = scale_of(harmony->cells[line->cell].key);
    int step = steps_between(line->pitches[place - 1], line->pitches[place],
                             scale_of(harmony->cells[line->cells[0]].key));
    for (int change = -tolerance; change <= tolerance; change++)
        if (sign_of(step + change) == sign_of(step) && step)
            add(options, step_from(last, step + change, scale), 0);
}

static void add_next(struct Options *options, const char *word, const struct Line *line,
                     const struct Harmony *harmony)
{
    const struct Cell *cell = &harmony->cells[line->cell];
    uint16_t scale = scale_of(cell->key), own = tones_of(&cell->chord);
    uint16_t next = line->cell + 1 < harmony->count ? tones_of(&cell[1].chord) : 0;
    int first = line->pitches[0], last = line->pitches[line->count - 1];
    int before = line->count > 1 ? line->pitches[line->count - 2] : last;
    int direction = sign_of(last - before), to_target = sign_of(line->target - last);
    switch (*word) {
    case '1': if (has_tone(scale | own, last)) add(options, last, 0); break;
    case '2': case '3': case '4': case '5': case '6': case '7':
        add_steps(options, last, *word - '1', *word - '1', scale);
        break;
    case '8': add_steps(options, last, OCTAVE, OCTAVE, SEMITONES); break;
    case 'c': case 'q': add_steps(options, last, 1, 2, tones_to_walk(*word, cell)); break;
    case 'p': add_steps(options, last, 1, 3, tones_to_walk(*word, cell)); break;
    case 'G': add_steps(options, last, 1, 1, tones_to_walk(*word, cell)); break;
    case 'd': add_near(options, last, MAJOR_SEVENTH, own & ~tones_of_group(line)); break;
    case 'g': add_guide_tones(options, line, harmony); break;
    case 'r': add_near(options, last, 2, own); break;
    case 'R': add_ahead(options, last, direction, 2, own); break;
    case 's': add_near(options, last, 2, SEMITONES); break;
    case 'z': add_chromatic_steps(options, last, cell); break;
    case 'k': add_near(options, last, MAJOR_THIRD, ~scale); break;
    case '>': add_ahead(options, last, direction, 2, scale); break;
    case '<': add(options, before, 0); break;
    case 'n': add_approaches(options, last, next); break;
    case 'N':
        add(options, line->target + to_target, line->target);
        add(options, line->target + 2 * to_target, line->target);
        break;
    case 't': add(options, line->target, 0); break;
    case 'h': add_near(options, last, PERFECT_FIFTH, tones_to_hold(own, next, scale)); break;
    case 'w':
        for (int steps = 1; steps <= (word[1] == '\'' ? 1 : 3); steps++)
            add(options, step_from(last, -steps, scale), 0);
        break;
    case 'A':
        add(options, first, 0);
        add_steps(options, first, 1, 1, scale);
        break;
    case 'S': add_steps(options, first, 1, 3, scale); break;
    case '=': add_imitations(options, line, 0, harmony); break;
    case 'v': add_imitations(options, line, 1, harmony); break;
    default: add_circles(options, word, last, cell); break;
    }
}

void find_options(struct Options *options, const char *word, const struct Line *line,
                  const struct Harmony *harmony)
{
    options->count = 0;
    if (*word == '*') add_first(options, word + 1, &harmony->cells[line->cell]);
    else for (; *word; word++) add_next(options, word, line, harmony);
}

/* Drawing a line. */

void begin_group(struct Line *line, const struct Harmony *harmony)
{
    if (line->count) line->cell++;
    while (!harmony->cells[line->cell].is_asked) line->cell++;
    if (!line->count) line->key = harmony->cells[line->cell].key;
    line->start_of_group = line->count;
}

void add_note(struct Line *line, struct Option option)
{
    line->pitches[line->count] = option.pitch;
    line->cells[line->count++] = line->cell;
    line->target = option.target;
}

static int is_within_reach(const struct Line *line)
{
    int lowest = line->pitches[0], highest = lowest;
    for (int i = 1; i < line->count; i++) {
        int pitch = line->pitches[i];
        if (distance(line->pitches[i - 1], pitch) > OCTAVE) return 0;
        if (pitch < lowest) lowest = pitch;
        if (pitch > highest) highest = pitch;
    }
    return highest - lowest <= MAX_SPAN;
}

/* Exercises with a few notes over chords that nobody asks for take every distance. */
static int is_exercise(const struct Line *line, const struct Harmony *harmony)
{
    enum { MOST_NOTES = 4 };
    if (line->count > MOST_NOTES) return 0;
    for (int i = 0; i < line->count; i++)
        if (harmony->cells[line->cells[i]].rivals > 1) return 0;
    return 1;
}

static int move_after(const struct Line *line, int i)
{
    return i + 1 < line->count ? line->pitches[i + 1] - line->pitches[i] : 0;
}

/* Does the line stay here or repeat the note, or leave it by more than it may? Only within a
 * chord it may go on by a third. */
static int rests_on(const struct Line *line, int i, const struct Harmony *harmony)
{
    const struct Cell *cell = &harmony->cells[line->cells[i]];
    if (!move_after(line, i)) return 1;
    int begins_chord = !i || line->cells[i] != line->cells[i - 1];
    int ends_chord = line->cells[i] != line->cells[i + 1];
    int must_step = begins_chord || ends_chord || has_tone(cell->rubbing, line->pitches[i]);
    return distance(move_after(line, i), 0) > (must_step ? 2 : MAJOR_THIRD);
}

int is_singable(const struct Line *line, const struct Harmony *harmony)
{
    if (!is_within_reach(line)) return 0;
    if (is_exercise(line, harmony)) return 1;
    for (int i = 0; i < line->count; i++) {
        uint16_t resting = harmony->cells[line->cells[i]].resting;
        if (rests_on(line, i, harmony) && !has_tone(resting, line->pitches[i])) return 0;
        int move = move_after(line, i), next = i + 1 < line->count ? move_after(line, i + 1) : 0;
        int is_wide = distance(move, 0) > PERFECT_FIFTH;
        if (is_wide && next && sign_of(move) == sign_of(next)) return 0;
    }
    return 1;
}

static int degree_in(int pitch, struct Key key)
{
    return steps_between(key.tonic, within_octave(pitch, key.tonic), scale_of(key));
}

struct Outline outline_of(const struct Line *line)
{
    enum { NEW_END = 2 };
    struct Outline outline = {0};
    if (line->count <= NEW_END) return outline;
    outline.count = line->count - NEW_END;
    outline.degree = degree_in(line->pitches[0], line->key);
    for (int i = 1; i < outline.count; i++)
        outline.directions[i] = sign_of(line->pitches[i] - line->pitches[i - 1]);
    return outline;
}

static int fits(const struct Outline *outline, const struct Line *line, int pitch)
{
    int i = line->count;
    if (i >= outline->count) return 1;
    if (!i) return outline->degree == NONE || degree_in(pitch, line->key) == outline->degree;
    return sign_of(pitch - line->pitches[i - 1]) == outline->directions[i];
}

static void keep_outline(struct Options *options, const struct Line *line,
                         const struct Outline *outline)
{
    /* A free draw on the preceding beat may have put the planned note
     * out of reach. In that case keep every legal step. */
    int planned = outline->pitches[line->count];
    if (planned) {
        for (int i = 0; i < options->count; i++)
            if (1 + pitch_class(options->list[i].pitch) == planned) {
                options->list[0] = options->list[i];
                options->count = 1;
                return;
            }
    }
    int count = 0;
    for (int i = 0; i < options->count; i++)
        if (fits(outline, line, options->list[i].pitch))
            options->list[count++] = options->list[i];
    options->count = count;
}

int draw_line(struct Line *line, struct Text text, const struct Harmony *harmony,
              const struct Outline *outline, int first_note)
{
    char word[MAX_WORD];
    struct Options options;
    *line = (struct Line){0};
    begin_group(line, harmony);
    while (next_word(&text, word)) {
        if (*word == '/') {
            begin_group(line, harmony);
            continue;
        }
        find_options(&options, word, line, harmony);
        if (line->count == 1) {
            for (int i = 0; i < options.count; i++) {
                int span = distance(line->pitches[0], options.list[i].pitch);
                if (span > line->reach) line->reach = span;
            }
        }
        keep_outline(&options, line, outline);
        if (!options.count) return 0;
        line->is_held |= *word == 'h';
        int is_counted = first_note && !line->count;
        add_note(line, options.list[is_counted ? first_note % options.count
                                               : roll(options.count)]);
    }
    return is_singable(line, harmony);
}
