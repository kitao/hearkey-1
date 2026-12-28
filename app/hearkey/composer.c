/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "composer.h"

#include "arranger.h"
#include "dice.h"
#include "pages.h"
#include "walk.h"

enum { SIGNATURES = OCTAVE, MOST_ACCIDENTALS = 6, FREE_DRAW = 4 };

/* One phrase of a lesson. */
struct Place {
    const struct Lesson *lesson;
    uint32_t seed;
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
static struct Key deal_key(const struct Place *place, int modes)
{
    int8_t fifths[SIGNATURES];
    uint8_t order[SIGNATURES], modes_first[SIGNATURES];
    int count = list_keys(place->lesson->keys, fifths);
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
    int count = list_keys(place->lesson->keys, fifths);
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
    int position = place->turn.place;
    dice_start(place->seed, HALF_PAGES + position / HALF);
    shuffle(order, HALF);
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
    shuffle(order, QUESTIONS);
    int pick = order[slot];
    int group = pick / (QUESTIONS / 3);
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
    if (counts_calls(notes) && !plan.is_example) deal_scale(&plan, place, subject);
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
    struct Place place = {.lesson = lesson, .seed = attempt->seed, .number = question,
                          .lower_chance = EITHER_WINDOW,
                          .note_plan = saved_plan(attempt), .second_call = round,
                          .redraw = turn.recent || (turn.misses && (attempt->note_plan & FRESH_RETURNS)),
                          .phrase = phrase_of_round(lesson, turn.slot, round), .turn = turn};
    int original = keeps_notes(&place) ? turn.first : question;
    if (original >= CHECKPOINT + attempt->first_misses) place.seed ^= attempt->variation;
    if (counts_calls(place.note_plan)) {
        place.call = call_number(attempt);
        place.lesson_seed = place.seed;
        if ((attempt->note_plan & COMPARE_MISSES) && attempt->misses) {
            int last = missed_question(attempt, attempt->misses - 1);
            int slot = turn.misses ? turn.slot : deck->slots[last];
            place.comparison = attempt->comparisons[slot];
        }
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
    struct Key start = lesson->kind == SONG ? compose_song(&phrase, attempt, &deck, &place)
                                            : compose_subject(&phrase, &place, place.note_plan);
    struct Arrangement arrangement = {
        .phrase = &phrase,
        .shift = pitch_class(start.tonic),
        .traits = lesson->form ? 0 : subject_in(lesson, slot)->traits,
        .is_busy = lesson->kind != SUBJECT || attempt->passed >= 2 * QUIET_OPENING,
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
    arrangement.bass_floor = roll(OCTAVE); /* Still from the page of the notes. */
    /* The players stay with the song. Every phrase still gets its own rhythm. */
    int song = lesson->kind == SONG;
    uint32_t seed = attempt->seed ^ attempt->variation;
    uint32_t page = ARRANGEMENT_PAGES + page_of_sound(&place);
    dice_start(song ? attempt->seed : seed, song ? BAND_PAGE : page);
    arrangement.band = draw_band();
    if (song) dice_start(seed, page);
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
