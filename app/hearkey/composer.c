/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "composer.h"

#include <string.h>

#include "arranger.h"
#include "dice.h"
#include "pages.h"
#include "walk.h"

enum { SIGNATURES = OCTAVE, MOST_ACCIDENTALS = 6, FREE_DRAW = 4 };

/* One phrase of a lesson. */
struct Place {
    const struct Lesson *lesson;
    uint32_t seed;
    const struct Attempt *attempt;
    const struct Deck *deck;
    uint8_t number; /* Of the question. */
    uint8_t note_plan;
    uint8_t redraw;
    uint8_t second_call;
    uint8_t call;
    uint8_t lower_chance;
    uint32_t lesson_seed; /* Shared by the two sets of calls. */
    struct Comparison comparison;
    uint8_t phrase; /* A question of a review may have two. */
    int8_t example; /* Its number, or NONE for a question. */
    struct Turn turn;
};

/* A spaced return can keep the phrase when it moves to another key. */
static int keeps_notes(const struct Place *place)
{
    return !place->redraw && place->lesson->kind == SUBJECT &&
           !format_in(place->lesson, place->turn.slot).asks_home;
}

static uint32_t page_of_notes(const struct Place *place)
{
    int question = keeps_notes(place) ? place->turn.first : place->number;
    return QUESTION_PAGES + 2 * question + place->phrase;
}

static uint32_t page_of_sound(const struct Place *place)
{
    return QUESTION_PAGES + 2 * place->number + place->phrase;
}

/* Keys. */

/* The major keys of a range on the circle of fifths. F sharp stands for G flat too. */
static int list_keys(struct KeyRange range, int8_t *fifths)
{
    int count = 0;
    for (int i = range.least; i <= range.most; i++) {
        fifths[count++] = i;
        if (i && i < MOST_ACCIDENTALS) fifths[count++] = -i;
    }
    return count;
}

static struct Key key_with(int fifths, int is_minor)
{
    struct Key key = key_on(PERFECT_FIFTH * fifths, 0);
    return is_minor ? relative_key(key) : key;
}

/* Every key of the lesson has its turn: two questions in a row if all have room in an attempt
 * then, or else one. */
static int turn_of_key(const struct Place *place, int count)
{
    int questions = 2 * count <= QUESTIONS ? 2 : 1;
    return place->turn.place / questions + place->phrase * count / 2;
}

/* Major and minor come equally often. What was missed returns in the next key. */
static struct KeyRange keys_for(const struct Place *place)
{
    const struct Lesson *lesson = place->lesson;
    if (lesson->kind == STUDY && subject_count(lesson) == 2 && place->turn.slot % 2)
        return lesson->return_keys;
    return lesson->keys;
}

static struct Key deal_key(const struct Place *place, int modes)
{
    int8_t fifths[SIGNATURES];
    uint8_t order[SIGNATURES], modes_first[SIGNATURES];
    int count = list_keys(keys_for(place), fifths);
    dice_start(place->seed, KEYS_PAGE);
    shuffle(order, count);
    shuffle(modes_first, count);
    int turn = turn_of_key(place, count);
    int alternates = (turn / count + modes_first[turn % count] + roll(2)) % 2;
    int is_minor = modes == ALL_KEYS ? alternates : modes == MINOR_KEYS;
    return key_with(fifths[order[(turn + place->turn.misses) % count]], is_minor);
}

/* Where the home note is asked for, no key can be expected. */
static struct Key draw_key(const struct Place *place, int modes)
{
    int8_t fifths[SIGNATURES];
    int count = list_keys(keys_for(place), fifths);
    dice_start(place->seed, KEY_PAGES + page_of_sound(place));
    int is_minor = modes == ALL_KEYS ? roll(2) : modes == MINOR_KEYS;
    return key_with(fifths[roll(count)], is_minor);
}

/* The key around C that lies to C as this one lies to the start of the phrase. */
static struct Key key_from(struct Key key, struct Key start)
{
    return key_on(key.tonic - start.tonic, key.is_minor);
}

/* Lessons and reviews. */

/* The ways in which a subject is written share the slots evenly, and those of its progressions
 * meet those of its lines. Another question of the same kind takes the next way. */
static void deal_ways(struct Plan *plan, const struct Place *place, const struct Subject *subject)
{
    int harmonies = harmony_ways(subject, plan->start.is_minor), lines = line_ways(subject);
    int slot = place->turn.slot, turn = slot / subject_count(place->lesson);
    int more = keeps_notes(place) ? 0 : place->turn.misses;
    dice_start(place->seed, WAYS_PAGE + place->phrase);
    int share = (slot + roll(QUESTIONS)) % QUESTIONS;
    plan->harmony_way = ((share * harmonies + roll(harmonies)) / QUESTIONS + more) % harmonies;
    plan->line_way = (turn + more + roll(lines)) % lines;
}

/* A fixed boundary lets a learner guess when the last new degree is due.
 * Prefer an early return without telling the player how long the opening is. */
static int opening_length(enum NotePlan notes, int degrees)
{
    if (notes == HALF_CONTRASTS) return QUESTIONS / 2;
    int length = QUESTIONS;
    for (int i = 0; i < degrees; i++) {
        int draw = roll_between(degrees + 1, QUESTIONS);
        if (draw < length) length = draw;
    }
    return length;
}

/* Move each first copy into a random place in the opening. The opening
 * has more positions than the number of copies being placed. */
static void make_room_for_returns(uint8_t order[QUESTIONS], int degrees, int length)
{
    uint8_t front[QUESTIONS];
    shuffle(front, length);
    int next = 0;
    for (int i = length; i < QUESTIONS; i++) {
        if (order[i] >= degrees) continue;
        while (order[front[next]] < degrees) next++;
        int j = front[next++];
        uint8_t swap = order[j];
        order[j] = order[i];
        order[i] = swap;
    }
}

/* Draw in slot order so that a return or a restart from storage cannot
 * change the remaining questions. Even the most heard note stays possible. */
static int draw_triad_note(int slot)
{
    enum { START = 9, MINIMUM = 3 };
    int weight[] = {START, START, START};
    for (int i = 0; ; i++) {
        int draw = roll(weight[0] + weight[1] + weight[2]);
        int note = draw < weight[0] ? 0 : draw < weight[0] + weight[1] ? 1 : 2;
        if (i == slot) return 1 + note;
        if (weight[note] > MINIMUM) weight[note]--;
    }
}

/* Mix both members of the contrast. When four more places have gone
 * to one, favor the other, but never make it a certainty. */
static int draw_contrast(struct Place *place, int position, int focus)
{
    int shared = place->note_plan == SHARED_REGISTERS;
    dice_start(shared ? place->lesson_seed : place->seed, PAIR_PAGE);
    int count[2] = {0}, note = 0, first = 0;
    for (int i = 0; i < focus; i++) {
        int balance = count[1] - count[0];
        int share = balance >= 4 ? 1 : balance <= -4 ? 3 : 2;
        int side = roll(4) < share;
        if (i == position) {
            note = side;
            first = !count[side];
        }
        count[side]++;
    }
    /* Prefer one low occurrence before shuffling. Either register can still sound. */
    if (shared || place->note_plan == BOTH_REGISTERS) {
        int other = shared ? 1 : REGISTER_CHANCES / 8;
        place->lower_chance = first && count[note] > 1 ? REGISTER_CHANCES - other : other;
    }
    return 1 + note;
}

/* Two independent shuffles of twelve and eight calls. Missing the
 * first call of a pair never uses up the still unheard second call. */
static void deal_scale(struct Plan *plan, struct Place *place, struct Subject *subject)
{
    int shared = place->note_plan == SHARED_REGISTERS;
    struct Comparison pair = place->comparison;
    if (pair.heard != pair.played) {
        dice_start(place->seed, COMPARISON_PAGES + place->number);
        if (place->turn.misses || roll(shared ? 4 : 2)) {
            int step = roll(2) ? pair.heard : pair.played;
            /* The first option has index zero. A zero plan means any note. */
            plan->first_note = step + (place->note_plan == FIVE_WITH_NEIGHBORS ? 5 : 7);
            return;
        }
    }
    enum {
        COMPARISONS = 3,
        FIRST_FOCUS = QUESTIONS / 2,
        SECOND_FOCUS = QUESTIONS - QUIET_OPENING - COMPARISONS,
        FIRST_OTHERS = QUESTIONS - FIRST_FOCUS
    };
    int second = place->second_call;
    int length = second ? QUESTIONS - QUIET_OPENING : QUESTIONS;
    int call = place->call;
    if (call >= length) return;
    dice_start(place->seed, DRAW_PAGES + call);
    if (!roll(QUESTIONS * QUESTIONS)) return;
    uint8_t order[QUESTIONS];
    dice_start(place->seed, STARTS_PAGE);
    shuffle(order, length);
    int position = order[call];
    int focus = second ? SECOND_FOCUS : FIRST_FOCUS;
    if (position < focus) {
        /* Share the low La and Ti across both orders. The first copy
         * in the draw can appear anywhere in either part. */
        if (shared) {
            dice_start(place->lesson_seed, CONTRAST_ORDER_PAGE);
            focus = FIRST_FOCUS + SECOND_FOCUS;
            shuffle(order, focus);
            position = order[position + (second ? FIRST_FOCUS : 0)];
        }
        subject->line = subject->focus.line;
        plan->first_note = draw_contrast(place, position, focus);
        return;
    }
    /* Split the same nine comparisons across both calls. In the full
     * scale three positions are for the middle notes Re, Mi and Fa. */
    dice_start(place->lesson_seed, NEIGHBOR_PAGE);
    shuffle(order, FIRST_OTHERS + COMPARISONS);
    int index = position - focus + (second ? FIRST_OTHERS : 0);
    int comparison = order[index];
    int middle = full_scale_calls(place->note_plan) && comparison < COMPARISONS;
    subject->line = middle ? "*234" : subject->focus.comparison;
    plan->first_note = 1 + comparison;
}

/* A fixed quota lets somebody count what is left. Plan an even spread, but give
 * every slot its own chance to draw freely, including the last one. */
static void deal_first_note(struct Plan *plan, const struct Place *place,
                            struct Subject *subject, enum NotePlan notes)
{
    enum { BASSES = 3, ANY_NUMBER = 2520 }; /* All up to ten divide it. */
    uint8_t order[QUESTIONS];
    int slot = place->turn.slot;
    dice_start(place->seed, STARTS_PAGE);
    if (notes == WEIGHTED_TRIAD || notes == TRIAD_REGISTERS || notes == TWO_CALLS) {
        plan->first_note = draw_triad_note(slot);
        return;
    }
    shuffle(order, QUESTIONS);
    int first = 1 + roll(ANY_NUMBER);
    int number = order[slot];
    int free_draw = notes == EVEN_NOTES ? FREE_DRAW : QUESTIONS;
    if (notes == EARLY_CONTRASTS || notes == HALF_CONTRASTS) {
        int degrees = subject->focus.count;
        make_room_for_returns(order, degrees, opening_length(notes, degrees));
        /* The place excludes repeats, so a return finds the original degree. */
        number = order[place->turn.place];
        if (number < subject->focus.count) free_draw *= QUESTIONS;
    }
    if (!subject->line) {
        /* Run through the three inversions of three chords in diagonal order. */
        int row = slot / BASSES, column = slot % BASSES;
        number = row * BASSES + column * (BASSES + 1);
    }
    dice_start(place->seed, DRAW_PAGES + slot);
    if (!roll(free_draw)) number = roll(ANY_NUMBER);
    else if (notes != EVEN_NOTES) {
        int pair = notes == FIVE_DEGREES || notes == SEVEN_DEGREES;
        /* Keep the first draw broad. Strengthen the new contrast on
         * the second call without fixing either pitch's share. */
        int focus = pair && place->second_call ? 3 * QUESTIONS / 4 : QUESTIONS / 2;
        if (number < focus) {
            subject->line = subject->focus.line;
            if (pair) number = roll(ANY_NUMBER);
        } else if (number < focus + subject->focus.neighbor_count)
            subject->line = subject->focus.comparison;
    }
    plan->first_note = first + number;
}

/* Shuffle each half independently. Only the old three-note plan splits
 * the second half into two groups. A fourth step can close the line. */
static void deal_chromatic(struct Plan *plan, const struct Place *place, enum NotePlan notes)
{
    enum { HALF = QUESTIONS / 2 };
    uint8_t order[HALF];
    int slot = place->turn.slot;
    int study = place->lesson->kind == STUDY;
    int position = study ? slot / subject_count(place->lesson) : place->turn.place;
    dice_start(place->seed, HALF_PAGES + position / HALF);
    shuffle(order, HALF);
    if (study && format_in(place->lesson, slot).melody == 2) {
        /* A truncated trio can lose the alteration. Choose the pair
         * and its inflected position, leaving the other note free. */
        int pick = order[position % HALF];
        dice_start(place->seed, DRAW_PAGES + slot);
        if (pick < ALTERATIONS && roll(QUESTIONS * NOTES_PER_LINE))
            plan->line.pitches[roll(2)] = 1 + alterations[pick];
        return;
    }
    int line = position / HALF * HALF + order[position % HALF];
    int copies = notes == SHORT_CHROMATIC_LINES && position >= HALF ? 1 : 2;
    int lines = SHORT_LINES * copies;
    dice_start(place->seed, CHROMATIC_PAGES + line / lines);
    plan_chromatic(&plan->line, plan->start, line % lines, copies);
    dice_start(place->seed, DRAW_PAGES + place->turn.slot);
    for (int i = 0; i < NOTES_PER_LINE; i++)
        if (!roll(QUESTIONS * NOTES_PER_LINE)) plan->line.pitches[i] = 0;
    /* About half the endings should be altered. A free draw gives one third.
     * Suggest an altered note one time in three, if the melody can reach it. */
    if (notes == CHANGING_CHORDS && !roll(3))
        plan->line.pitches[NOTES_PER_LINE] = 1 + alterations[roll(ALTERATIONS)];
}

static void deal_pair(struct Plan *plan, const struct Place *place)
{
    uint8_t degrees[STEPS_PER_OCTAVE];
    int slot = place->turn.slot;
    dice_start(place->seed, STARTS_PAGE);
    shuffle(degrees, STEPS_PER_OCTAVE);
    dice_start(place->seed, DRAW_PAGES + slot);
    int degree = roll(FREE_DRAW) ? degrees[slot % STEPS_PER_OCTAVE] : roll(STEPS_PER_OCTAVE);
    int goes_up = roll(2);
    plan->line = (struct Outline){.count = 2, .degree = degree,
                                  .directions = {0, goes_up ? 1 : -1}};
}

/* An example plays the new sound for certain. */
static void present(struct Subject *subject, struct Plan *plan, int number)
{
    plan->is_example = 1;
    if (subject->example_line) {
        subject->line = subject->example_line;
        plan->line_way = number;
    }
    if (subject->example_harmony) {
        subject->harmony = subject->example_harmony;
        plan->harmony_way = number;
    }
}

/* Mix the target with its neighbors. Longer phrases can have two
 * different comparisons and always keep a third of the slots open. */
static void deal_neighbors(struct Plan *plan, const struct Place *place, struct Subject *subject)
{
    uint8_t order[QUESTIONS];
    int slot = place->turn.slot;
    dice_start(place->seed, CHROMATIC_PAGES);
    int stride = subject_count(place->lesson);
    shuffle(order, QUESTIONS / stride);
    int pick = order[slot / stride];
    int group = pick / (QUESTIONS / stride / 3);
    if (has_inflected_lines(subject->note_plan)) {
        /* Mix a few fresh comparisons into the open turns. Neither
         * sixth has a fixed total that a learner could count down. */
        if (group == 2 && (subject->note_plan == PAIRED_SIXTHS || subject->note_plan == SHARED_DRAW)) {
            int separate = subject->note_plan == PAIRED_SIXTHS;
            if (separate) dice_start(place->seed, DRAW_PAGES + slot);
            if (roll(separate ? FREE_DRAW : 2)) group = roll(2);
        }
        const char *lines[] = {subject->focus.line, subject->focus.comparison, 0};
        const char *focus = lines[group];
        if (focus) {
            subject->line = focus;
            plan->line_way %= line_ways(subject);
        }
        return;
    }
    int first = pick % 2;
    int last = read_format(subject->format).melody - 1;
    int end = first ? 0 : last;
    plan->line_way = first % line_ways(subject);
    /* Two opportunities at either end, mixed with freely drawn comparisons. */
    if (subject->note_plan == MINOR_SEVENTHS) {
        if (group < 2) plan->line.pitches[end] = 1 + (group ? MINOR_SEVENTH : MAJOR_SEVENTH);
        return;
    }
    if (subject->note_plan == OUTSIDE_PAIRS) {
        if (!group) subject->line = subject->example_line;
        return;
    }
    dice_start(place->seed, DRAW_PAGES + slot);
    if (!roll(QUESTIONS)) return;
    int degree;
    if (pick < 2 * ALTERATIONS) {
        subject->line = subject->focus.line;
        plan->line_way = first;
        degree = alterations[pick / 2];
    } else {
        int neighbor = roll(2 * ALTERATIONS);
        degree = alterations[neighbor / 2] + (neighbor % 2 ? 1 : -1);
    }
    plan->line.pitches[end] = 1 + degree;
}

/* The music is written around C. */
/* Keep the original draw when resuming, even in a returning verse. */
static struct Subject subject_at(const struct Place *place)
{
    struct Subject subject = *subject_in(place->lesson, place->turn.slot);
    if (subject.earlier_harmony && place->note_plan < subject.note_plan)
        subject.harmony = subject.roots_harmony && place->note_plan >= VARIED_ROOTS
                              ? subject.roots_harmony : subject.earlier_harmony;
    return subject;
}

/* Reconstruct the practice history from the same draw and wrong turns. */
static int solo_note(const struct Place *place, const char *focus)
{
    const char *notes = degree_choices(place->lesson);
    const struct Attempt *attempt = place->attempt;
    const struct Deck *deck = place->deck;
    enum { NEW_NOTE = 8, EARLIER_NOTE = 6 };
    int n = strlen(notes), met[STEPS_PER_OCTAVE] = {0};
    int missed = 0, selected = 0;
    for (int q = 0; q <= place->number; q++) {
        struct Comparison pair = {0};
        /* Compare the confused notes on the return, leaving the other slots alone. */
        if (attempt->note_plan & COMPARE_MISSES) {
            for (int j = 0; j < missed; j++)
                if (deck->slots[missed_question(attempt, j)] == deck->slots[q])
                    pair = attempt->comparisons[j];
        }
        int compare = pair.heard != pair.played && strchr(notes, '1' + pair.played) &&
                      strchr(notes, '1' + pair.heard);
        int remaining = 0;
        for (int i = 0; i < n; i++)
            if (met[i] < 0 || (!met[i] && strchr(focus, notes[i]))) remaining++;
        int passed = q - missed;
        int protect = remaining && QUESTIONS - passed <= remaining + (missed ? 0 : HEARTS - 1);
        int total = 0, weights[STEPS_PER_OCTAVE];
        uint32_t seed = attempt->seed;
        if (q >= CHECKPOINT + attempt->first_misses) seed ^= attempt->variation;
        dice_start(seed, COMPARISON_PAGES + q);
        for (int i = 0; i < n; i++) {
            int added = strchr(focus, notes[i]) != NULL;
            int required = met[i] < 0 || (added && !met[i]);
            int confused = notes[i] == '1' + pair.heard || notes[i] == '1' + pair.played;
            if (protect) weights[i] = required;
            else if (compare) weights[i] = confused ? NEW_NOTE : required * 2;
            else if (required) weights[i] = NEW_NOTE * (2 + passed);
            else if (added) weights[i] = NEW_NOTE;
            else weights[i] = met[i] ? 1 : EARLIER_NOTE * (remaining ? 1 : 1 + passed / 3);
            total += weights[i];
        }
        int ticket = roll(total);
        for (selected = 0; selected < n - 1; selected++) {
            ticket -= weights[selected];
            if (ticket < 0) break;
        }
        if (missed < attempt->misses && missed_question(attempt, missed) == q) {
            if (!met[selected]) met[selected] = -1;
            missed++;
        } else met[selected] = 1;
    }
    return selected ? selected : n;
}

/* The contrasting sounds have to occur in the answer, including when a
 * subject comes back beside a new one. The other slots are free draws. */
enum Feature {
    ANY_SOUND, UNISON, OUTSIDE, LOWERED, RAISED_SIXTH, RAISED_SEVENTH, FLAT_FIFTH, ADDED_SIXTH,
    ADDED_NINTH, ALTERED_NINTH, ALTERED_FIFTH, INVERTED, SLASH_BASS, SUSPENSION, SUBSTITUTION, KEY_CHANGE
};

static int practice(const struct Place *place)
{
    const struct Lesson *lesson = place->lesson;
    if (place->example != NONE) return ANY_SOUND;
    if (lesson->kind != STUDY && lesson->kind != SOLO) return ANY_SOUND;
    int count = subject_count(lesson);
    int slot = place->turn.slot / count;
    if (slot >= 2) return ANY_SOUND;
    int subject = lesson->subjects[place->turn.slot % count];
#ifdef HEARKEY_SHORT_COURSE
    /* A negative entry protects a contrasting example without the color. */
#define BOTH(color) {color, -(color)}
    static const int8_t features[SUBJECTS][2] = {
        [TRIAD_PAIRS] = BOTH(UNISON), [LOW_TRIAD_PAIRS] = BOTH(UNISON),
        [FIVE_NOTE_PAIRS] = BOTH(UNISON), [LOW_FIVE_NOTE_PAIRS] = BOTH(UNISON),
        [MINOR_MELODY] = {RAISED_SIXTH, RAISED_SEVENTH},
        [MINOR_PHRASES] = {RAISED_SIXTH, RAISED_SEVENTH},
        [FIRST_CHROMATIC_PAIR] = BOTH(OUTSIDE),
        [FIRST_CHROMATIC_TRIO] = BOTH(OUTSIDE),
        [LOWERED_DEGREES] = BOTH(LOWERED),
        [MINOR_LEADING_TONE] = BOTH(RAISED_SEVENTH),
        [MINOR_SCALE_FORMS] = BOTH(RAISED_SIXTH),
        [DIMINISHED_TRIADS] = BOTH(FLAT_FIFTH),
        [INVERSIONS] = BOTH(INVERTED),
        [BASS_INVERSIONS] = {INVERTED},
        [SEVENTH_INVERSIONS] = {INVERTED},
        [CHROMATIC_PAIRS] = BOTH(OUTSIDE),
        [CHROMATIC_BASS] = BOTH(OUTSIDE),
        [CHROMATIC_MELODY] = BOTH(OUTSIDE),
        [MELODY_OVER_DOMINANTS] = BOTH(OUTSIDE),
        [CHROMATIC_LEAPS] = BOTH(OUTSIDE),
        [BLUE_NOTES] = BOTH(OUTSIDE),
        [BORROWED_NOTES] = BOTH(OUTSIDE),
        [MODAL_MIXTURE] = BOTH(OUTSIDE),
        [SIXTH_CHORDS] = BOTH(ADDED_SIXTH),
        [SEVENTH_QUALITIES] = BOTH(FLAT_FIFTH),
        [SUSPENDED_SEVENTHS] = BOTH(SUSPENSION),
        [SLASH_CHORDS] = BOTH(SLASH_BASS),
        [NINTHS] = BOTH(ADDED_NINTH),
        [ALTERED_NINTHS] = BOTH(ALTERED_NINTH),
        [ALTERED_DOMINANTS] = BOTH(ALTERED_FIFTH),
        [TRITONE_SUBSTITUTION] = BOTH(SUBSTITUTION),
        [ALTERED_SCALE] = {OUTSIDE},
        [CHROMATIC_LINES] = {OUTSIDE},
        [RELATIVE_CADENCES] = BOTH(KEY_CHANGE),
        [CHANGING_KEY] = BOTH(KEY_CHANGE),
        [RELATED_KEYS] = BOTH(KEY_CHANGE),
        [DIRECT_MODULATION] = BOTH(KEY_CHANGE),
        [CHORUS_KEY_CHANGE] = BOTH(KEY_CHANGE),
        [DISTANT_KEYS] = {KEY_CHANGE},
        [MELODY_IN_NEW_KEYS] = BOTH(KEY_CHANGE),
        [BASS_IN_NEW_KEYS] = BOTH(KEY_CHANGE),
        [KEYS_A_THIRD_APART] = BOTH(KEY_CHANGE),
        [RELATIVE_KEYS] = BOTH(KEY_CHANGE),
        [CHORUS_MELODY] = BOTH(KEY_CHANGE),
        [CHORUS_CHORDS] = BOTH(KEY_CHANGE),
        [PIVOT_CHORDS] = {KEY_CHANGE},
        [DOMINANT_PREPARATION] = BOTH(KEY_CHANGE),
        [CHANGING_BASS] = {KEY_CHANGE},
        [II_V_MELODIES] = BOTH(KEY_CHANGE),
        [CONSECUTIVE_II_V] = BOTH(KEY_CHANGE),
        [MODULATING_MELODY] = {KEY_CHANGE},
        [MODULATING_CHORDS] = {KEY_CHANGE},
        [MODULATION] = {KEY_CHANGE},
    };
#undef BOTH
    return features[subject][slot];
#else
    (void)subject;
    return ANY_SOUND;
#endif
}

static int includes_feature(const struct Phrase *phrase, struct Key key, enum Feature feature)
{
    const struct Harmony *h = &phrase->harmony;
    if (feature == ANY_SOUND) return 1;
    if (feature == UNISON) return phrase->line.pitches[0] == phrase->line.pitches[1];
    if (feature == KEY_CHANGE)
        return key.tonic != h->last_key.tonic || key.is_minor != h->last_key.is_minor;
    uint16_t pitches = 0;
    for (int i = 0; i < phrase->line.count; i++)
        pitches |= 1 << pitch_class(phrase->line.pitches[i]);
    int previous = NONE;
    for (int i = 0; i < h->count; i++) {
        const struct Cell *cell = &h->cells[i];
        if (!cell->is_asked) continue;
        const struct Chord *chord = &cell->chord;
        int root = chord->root;
        uint16_t tones = tones_of(chord);
        if (phrase->format.chords) pitches |= tones;
        if (phrase->format.bass) pitches |= 1 << chord->bass;
        if (cell->link != NONE && (phrase->format.bass || phrase->format.has_links))
            pitches |= 1 << cell->link;
        if (feature == SLASH_BASS) return chord->bass != root;
        if (feature == INVERTED && chord->bass != root) return 1;
        if (feature == FLAT_FIFTH && has_tone(tones, root + 6)) return 1;
        if (feature == ADDED_SIXTH && has_tone(tones, root + 9)) return 1;
        if (feature == ADDED_NINTH && has_tone(tones, root + 2)) return 1;
        if (feature == SUSPENSION && has_tone(tones, root + 5)) return 1;
        if (feature == ALTERED_NINTH)
            return has_tone(tones, root + 1) || has_tone(tones, root + 3);
        if (feature == ALTERED_FIFTH)
            return has_tone(tones, root + 6) || has_tone(tones, root + 8);
        if (feature == SUBSTITUTION && previous != NONE)
            return pitch_class(previous - chord->bass) == 1;
        previous = chord->bass;
    }
    if (feature == OUTSIDE) return (pitches & ~scale_of(key)) != 0;
    if (feature == LOWERED) return has_tone(pitches, 1) || has_tone(pitches, 8);
    if (feature == RAISED_SIXTH) return has_tone(pitches, 9);
    if (feature == RAISED_SEVENTH) return has_tone(pitches, 11);
    return 0;
}

/* Reserve the last half of the draw budget for a sequence checked for
 * every subject, mode, contrast and starting note in short_fallback.c. */
enum { VARIED_DRAWS = 64, CHECKED_DRAWS = 64 };

static int redraw_contrast(struct Phrase *phrase, const struct Place *place, struct Key key,
                           int first_note, int required, int from)
{
    enum Feature feature = required < 0 ? -required : required;
    struct Subject due = subject_at(place);
    if (required == OUTSIDE && has_inflected_lines(due.note_plan) && due.focus.line)
        due.line = due.focus.line;
    for (int i = from; i < VARIED_DRAWS + CHECKED_DRAWS; i++) {
        if (i == VARIED_DRAWS) dice_start(0, 0);
        struct Plan plan = {.start = key, .home = key,
                            .first_note = feature == UNISON ? first_note : 0};
        plan.line_way = roll(line_ways(&due));
        plan.harmony_way = roll(harmony_ways(&due, key.is_minor));
        if (draw_phrase(phrase, &due, &plan) &&
            includes_feature(phrase, key, feature) == (required >= 0)) return i + 1;
    }
    return 0;
}

static struct Key compose_subject(struct Phrase *phrase, struct Place *place, enum NotePlan notes)
{
    struct Subject due = subject_at(place), *subject = &due;
    int example = place->example;
    if (notes == SHARED_SCALE_TONE) due = subjects[NEIGHBOR_TRIO];
    else if (example != NONE) due = *example_subject(place->lesson, &example);
    else if (due.pair && notes != due.note_plan) due = subjects[due.pair];
    else if (due.single && notes == SHORT_CHROMATIC_LINES) {
        due.format = "M3";
        due.line = "*x z z";
    } else if (due.single && notes != FREE_ENDING) due = subjects[due.single];
    struct Key start = read_format(subject->format).asks_home ? draw_key(place, subject->modes)
                                                              : deal_key(place, subject->modes);
    struct Plan plan = {.start = key_on(0, start.is_minor), .home = key_on(0, start.is_minor)};
    deal_ways(&plan, place, subject);
    if (place->example != NONE) present(subject, &plan, example);
    if (place->lesson->kind == SOLO && subject->focus.line) {
        plan.first_note = solo_note(place, subject->focus.line);
    } else if (place->lesson->kind == STUDY && !place->turn.misses) {
        if (notes == MINOR_SEVENTHS || notes == OUTSIDE_PAIRS || has_inflected_lines(notes))
            deal_neighbors(&plan, place, subject);
        else if (subject->traits & DEALT) deal_pair(&plan, place);
        else if (notes == SHUFFLED_CONTRASTS)
            deal_first_note(&plan, place, subject, notes);
        else if (notes == SHORT_CHROMATIC_LINES) deal_chromatic(&plan, place, notes);
    } else if (counts_calls(notes) && !plan.is_example) deal_scale(&plan, place, subject);
    else if (place->lesson->kind == SUBJECT && !place->redraw) {
        if (subject->single || notes == CHANGING_CHORDS) {
            if (!plan.is_example) deal_chromatic(&plan, place, notes);
        } else if (!plan.is_example && (notes == MIXED_NEIGHBORS || notes == SHARED_SCALE_TONE ||
                                        notes == MINOR_SEVENTHS || notes == OUTSIDE_PAIRS ||
                                        has_inflected_lines(notes))) {
            /* Earlier saves used a wider choice of partners for the raised sixth.
             * The first of those plans left the other eight slots free. */
            if (due.note_plan == PAIRED_SIXTHS && notes != PAIRED_SIXTHS) {
                due.note_plan = notes;
                if (notes != SHARED_DRAW) due.focus.line = "*f' 23 ; * f' ; *f' l ; *l f'";
                if (notes == INFLECTED_LINES) due.focus.comparison = 0;
            }
            deal_neighbors(&plan, place, subject);
        } else if (subject->traits & DEALT) deal_pair(&plan, place);
        /* A rotation gives away the next color in a series of three. */
        else if (notes != FULL_EXTENSIONS && notes != VARIED_ROOTS && notes != CHORD_CHOICES)
            deal_first_note(&plan, place, subject, plan.is_example ? EVEN_NOTES : notes);
    }
    dice_start(place->seed, page_of_notes(place));
    draw_phrase(phrase, subject, &plan);
    int required = practice(place);
    enum Feature feature = required < 0 ? -required : required;
    if (includes_feature(phrase, plan.start, feature) != (required >= 0)) {
        int draws = redraw_contrast(phrase, place, plan.start, plan.first_note, required, 0);
#if defined(FM1_HOST_TEST) && !defined(__EMSCRIPTEN__)
        if (!draws) __builtin_trap();
#else
        (void)draws;
#endif
    }
    return start;
}

/* Songs. */

/* The slot whose melody comes back in this one, or the same slot. Every other verse repeats the
 * one before. After a miss nothing does. */
static int model_of(const struct Place *place)
{
    const struct Lesson *lesson = place->lesson;
    int slot = place->turn.slot, verse = subject_count(lesson);
    if (place->turn.misses) return slot;
    if (lesson->form) return first_with_role(lesson->form, slot);
    return slot / verse % 2 ? slot - verse : slot;
}

/* The phrases of a form come home at the end of the song, the others stay where they start. */
static struct Plan plan_song_phrase(const struct Place *place, struct Key home, struct Key start)
{
    return (struct Plan){.start = key_on(0, start.is_minor),
                         .home = key_from(place->lesson->form ? home : start, start)};
}

static void compose_verse(struct Phrase *phrase, const struct Place *place, struct Plan *plan)
{
    const struct Lesson *lesson = place->lesson;
    if (lesson->form) {
        const struct Form *form = lesson->form;
        while (form->previous && form->note_plan != place->note_plan) form = form->previous;
        draw_song_phrase(phrase, form, lesson->format, place->turn.slot, place->seed,
                         page_of_notes(place), plan);
        return;
    }
    struct Subject subject = subject_at(place);
    dice_start(place->seed, page_of_notes(place));
    plan->harmony_way = roll(harmony_ways(&subject, plan->start.is_minor));
    plan->line_way = roll(line_ways(&subject));
    draw_phrase(phrase, &subject, plan);
}

static struct Place place_in(const struct Attempt *attempt, const struct Deck *deck, int question,
                             int round)
{
    const struct Lesson *lesson = &lessons[attempt->lesson];
    struct Turn turn = turn_at(deck, question);
    struct Place place = {.lesson = lesson, .attempt = attempt, .deck = deck,
                          .seed = attempt->seed, .number = question,
                          .lower_chance = EITHER_WINDOW,
                          .note_plan = saved_plan(attempt), .second_call = round,
                          .redraw = turn.recent || (turn.misses && (attempt->note_plan & FRESH_RETURNS)),
                          .phrase = phrase_of_round(lesson, turn.slot, round), .turn = turn};
    if (SHORT_COURSE && !lesson->form)
        place.note_plan = subject_in(lesson, turn.slot)->note_plan;
    if (lesson->kind == DUET) {
        /* Both halves reconstruct the original phrase, also after a miss. */
        int first = first_question_of(deck, turn.slot - turn.slot % 2);
        if (first >= CHECKPOINT + attempt->first_misses) place.seed ^= attempt->variation;
        place.number = turn.slot / 2;
        place.turn.place = place.number;
        place.turn.misses = 0;
        place.phrase = 0;
        return place;
    }
    int original = keeps_notes(&place) ? turn.first : question;
    if (original >= CHECKPOINT + attempt->first_misses) place.seed ^= attempt->variation;
    if (counts_calls(place.note_plan)) {
        place.call = call_number(attempt);
        place.lesson_seed = place.seed;
    }
    if (lesson->kind != SOLO && (attempt->note_plan & COMPARE_MISSES) && attempt->misses) {
        int last = missed_question(attempt, attempt->misses - 1);
        int slot = turn.misses ? turn.slot : deck->slots[last];
        place.comparison = attempt->comparisons[slot];
    }
    if (round && separate_calls(attempt)) place.seed = next_seed(place.seed);
    return place;
}

/* A melody that comes back keeps the outline that it had in this place and key. */
static void recall(struct Plan *plan, struct Phrase *phrase, struct Place then, struct Key home,
                   struct Key start)
{
    struct Plan earlier = plan_song_phrase(&then, home, start);
    compose_verse(phrase, &then, &earlier);
    plan->line = outline_of(&phrase->line);
    plan->lead = outline_of(&phrase->lead);
    /* Only the shape returns. The pitch that starts it must still be heard. */
    plan->line.degree = plan->lead.degree = NONE;
}

/* A song goes on in the key that it has come to, or in its relative where the subject needs the
 * other mode. */
static struct Key compose_song(struct Phrase *phrase, const struct Attempt *attempt,
                               const struct Deck *deck, const struct Place *place)
{
    const struct Lesson *lesson = place->lesson;
    struct Place first = {.lesson = lesson, .seed = attempt->seed};
    int modes = lesson->form ? lesson->form->mode : subject_in(lesson, place->turn.slot)->modes;
    struct Key home = deal_key(&first, lesson->form ? lesson->form->mode : ALL_KEYS);
    struct Key start = attempt->key.tonic ? attempt->key : home;
    if (!(modes & (start.is_minor ? MINOR_KEYS : MAJOR_KEYS))) start = relative_key(start);
    struct Plan plan = plan_song_phrase(place, home, start);
    int model = model_of(place);
    if (model != place->turn.slot)
        recall(&plan, phrase, place_in(attempt, deck, first_question_of(deck, model), 0), home,
               attempt->starts[model]);
    compose_verse(phrase, place, &plan);
    return start;
}

/* Reconstruct the key path in score order. An intervening correction must
 * never change the music of a pair, including after a checkpoint. */
static struct Key compose_duet(struct Phrase *phrase, const struct Attempt *attempt,
                               const struct Deck *deck, const struct Place *place)
{
    const struct Lesson *lesson = place->lesson;
    struct Place first = {.lesson = lesson, .seed = attempt->seed};
    struct Key start = deal_key(&first, subject_in(lesson, 0)->modes);
    for (int pair = 0; ; pair++) {
        struct Place part = place_in(attempt, deck, first_question_of(deck, 2 * pair), 0);
        int modes = subject_in(lesson, part.turn.slot)->modes;
        if (!(modes & (start.is_minor ? MINOR_KEYS : MAJOR_KEYS))) start = relative_key(start);
        struct Plan plan = plan_song_phrase(&part, start, start);
        compose_verse(phrase, &part, &plan);
        if (pair == place->number) return start;
        struct Key end = phrase->harmony.last_key;
        start = key_on(end.tonic + pitch_class(start.tonic), end.is_minor);
    }
}

/* A question. */

static void write_question(struct Question *question, const struct Attempt *attempt,
                           int example)
{
    static struct Phrase phrase;
    struct Deck deck = deck_of(attempt);
    struct Place place = place_in(attempt, &deck, question_number(attempt), attempt->round);
    place.example = example;
    const struct Lesson *lesson = place.lesson;
    if (example != NONE && lesson->kind == SONG) place.turn.slot = lesson->new_subject - 1;
    int slot = place.turn.slot;
    struct Key start;
    if (lesson->kind == SONG) {
        start = compose_song(&phrase, attempt, &deck, &place);
    } else if (lesson->kind == DUET) {
        start = compose_duet(&phrase, attempt, &deck, &place);
    } else {
        start = compose_subject(&phrase, &place, place.note_plan);
    }
    struct Arrangement arrangement = {
        .phrase = &phrase,
        .shift = pitch_class(start.tonic),
        .traits = lesson->form ? 0 : subject_in(lesson, slot)->traits,
        .is_busy = SHORT_COURSE ? lesson->kind == SONG :
                   lesson->kind != SUBJECT || attempt->passed >= 2 * QUIET_OPENING,
        .upper_registers = place.note_plan == FIVE_WITH_NEIGHBORS ||
                           (example == NONE && (place.note_plan == TRIAD_REGISTERS ||
                            place.note_plan == TWO_CALLS || place.note_plan == FIVE_DEGREES)),
        .scale_registers = full_scale_calls(place.note_plan) ||
                           (example == NONE && place.note_plan == SEVEN_DEGREES),
        /* Keep both sides of a missed comparison in the same octave. */
        .lower_chance = (place.comparison.played >= 4) != (place.comparison.heard >= 4)
                            ? 0 : place.lower_chance,
        .asks_second = is_second_part(lesson, slot, attempt->round),
        .beats = lesson->beats,
    };
    if (lesson->kind == STUDY && slot % 2) arrangement.traits |= lesson->return_traits;
    if (lesson->kind == SOLO) {
        arrangement.traits = BARE;
        arrangement.scale_registers = 1;
        arrangement.lower_chance = 0;
    }
    arrangement.bass_floor = roll(OCTAVE); /* Still from the page of the notes. */
    /* Keep an ensemble for the attempt while drawing the rhythm separately. */
    int fixed_band = SHORT_COURSE || lesson->kind == SONG;
    uint32_t seed = lesson->kind == DUET ? place.seed : attempt->seed ^ attempt->variation;
    uint32_t page = ARRANGEMENT_PAGES + page_of_sound(&place);
    dice_start(fixed_band ? attempt->seed : seed, fixed_band ? BAND_PAGE : page);
    arrangement.band = draw_band();
    if (fixed_band) dice_start(seed, page);
    arrange(question, &arrangement);
    question->parts = rounds_due(attempt);
    question->solo_attack = lesson->kind == SUBJECT && attempt->passed < QUIET_OPENING &&
                            question->parts == 1 && is_single_note(question) &&
                            question->notes[0].at == 0;
}

void compose(struct Question *question, const struct Attempt *attempt)
{
    write_question(question, attempt, NONE);
}

/* All of them stand at the beginning of an attempt of their own. */
void compose_example(struct Question *question, const struct Attempt *attempt, int number)
{
    struct Attempt other = attempt_start(attempt->lesson, ~attempt->seed);
    write_question(question, &other, number);

    /* A comparison of degrees uses the same home note in every example. */
    const struct Subject *subject = example_subject(&lessons[attempt->lesson], &number);
    if (!(subject->traits & COMMON_HOME)) return;
    int path[MAX_NOTES], count = pitches_home(question, path);
    if (!count) return;
    int move = reference_pitch(question) - path[count - 1];
    question->notes[0].pitch += move;
    for (int i = 0; i < question->sound_count; i++)
        if (question->sounds[i].voice == question->voice) question->sounds[i].pitch += move;
}
