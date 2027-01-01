/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "arranger.h"

#include "dice.h"
#include "lesson.h"

/* The registers from low to high. The bass is always the lowest sound. Where it has to be
 * played, it gets more room, and the chords lie above it. */
enum {
    HIGHEST_BASS = LOWEST_BASS + OCTAVE - 1,
    LOWEST_PAD,
    LOWEST_COMPANION = 60, /* Of a second line beside a melody. */
    HIGHEST_BASS_LINE = 64,
    LOWEST_HIGH_PAD,
    LOWEST_LEAD = 67,
    LOWEST_SECOND_LINE = 72, /* Above a bass or chords to play. */
    HIGHEST_BELOW_LINE = 76, /* Of a melody that has another line above it. */
    LOWEST_LINE_ABOVE,
    HIGHEST_LEAD = 88
};

/* The time of every chord, in ticks. */
struct Bar {
    uint8_t at, length;
};

/* A line with its register and the times of its notes. */
struct Tune {
    const struct Line *line;
    int place; /* Semitones from the notes of the line to those that sound. */
    uint8_t times[MAX_LINE];
};

/* The notes of a chord to play above its bass. */
struct Voicing {
    uint8_t count;
    int8_t pitches[OCTAVE];
};

struct Score {
    const struct Arrangement *arrangement;
    const struct Phrase *phrase;
    struct Bar bars[MAX_CELLS];
    struct Voicing chords[MAX_CELLS];
    int8_t basses[MAX_CELLS];
    int8_t links[MAX_CELLS]; /* The second note of the bass in each chord, or NONE. */
    struct Tune tune, lead;
    int end;
};

static int is_bass_line(const struct Phrase *phrase)
{
    return phrase->format.bass && !phrase->format.melody && phrase->line.count;
}

/* The notes are written around C. This is where they really are. */
static struct Key moved_key(const struct Score *score, struct Key key)
{
    return key_on(key.tonic + score->arrangement->shift, key.is_minor);
}

/* Time. */

static int notes_in_cell(const struct Line *line, int cell)
{
    int count = 0;
    for (int i = 0; i < line->count; i++) count += line->cells[i] == cell;
    return count;
}

/* Two beats for a chord, or four where much has to be heard. */
static void lay_out(struct Score *score)
{
    enum { SHORT_BAR = 2 * TICKS_PER_BEAT, LONG_BAR = 2 * SHORT_BAR };
    const struct Phrase *phrase = score->phrase;
    for (int i = 0; i < phrase->harmony.count; i++) {
        const struct Cell *cell = &phrase->harmony.cells[i];
        int is_full = notes_in_cell(&phrase->line, i) > 2 || notes_in_cell(&phrase->lead, i) > 2;
        int is_rich = cell->is_asked && phrase->format.chords && phrase->format.width > 3;
        int is_long = is_full || is_rich || cell->link != NONE;
        score->bars[i] = (struct Bar){score->end, is_long ? LONG_BAR : SHORT_BAR};
        score->end += score->bars[i].length;
    }
}

/* The first note of a line comes with its chord, or after it where the line is off the beat.
 * When the others come is drawn. */
static void set_times(const struct Score *score, struct Tune *tune)
{
    const struct Line *line = tune->line;
    int lag = score->arrangement->traits & OFFBEAT ? 1 : 0;
    for (int i = 0; i < line->count;) {
        const struct Bar *bar = &score->bars[line->cells[i]];
        int resolves = i && line->is_held && line->cells[i] == line->cells[0] + 1;
        int tick = resolves ? TICKS_PER_BEAT : lag;
        int left = notes_in_cell(line, line->cells[i]) - 1;
        if (score->arrangement->scale_registers && line->count == 2 && left == 1) {
            tune->times[i++] = bar->at;
            tune->times[i++] = bar->at + bar->length / 2;
            continue;
        }
        tune->times[i++] = bar->at + tick++;
        for (; left; tick++)
            if (roll(bar->length - tick) < left) {
                tune->times[i++] = bar->at + tick;
                left--;
            }
    }
}

/* A note lasts until the next one, or until its chord ends. One that is held goes on into the
 * next chord. */
static int length_of(const struct Score *score, const struct Tune *tune, int i)
{
    const struct Line *line = tune->line;
    const struct Bar *bar = &score->bars[line->cells[i]];
    int end = bar->at + bar->length;
    if (i + 1 < line->count && (tune->times[i + 1] < end || line->is_held))
        end = tune->times[i + 1];
    return end - tune->times[i];
}

/* A bass that moves on does so in the middle of its bar. */
static struct Bar time_of_bass(const struct Score *score, int cell)
{
    struct Bar bar = score->bars[cell];
    if (score->links[cell] != NONE) bar.length /= 2;
    return bar;
}

static struct Bar time_of_link(const struct Score *score, int cell)
{
    struct Bar bar = time_of_bass(score, cell);
    bar.at += bar.length;
    return bar;
}

/* Registers. */

/* Where a line lies. A single note lies in an octave that is drawn before it, or its register
 * would tell. */
struct Range {
    int lowest, highest;
    int is_high; /* As high as possible, or else the octave is drawn. */
    int is_even; /* Leave room for the alternatives to the second note. */
    int home;    /* When set, choose the octave of this tonic or the one above. */
};

/* A line that is too wide goes on above its range. */
static int place_line(const struct Line *line, int shift, struct Range range)
{
    int bottom = line->pitches[0], top = bottom;
    for (int i = 1; i < line->count; i++) {
        if (line->pitches[i] < bottom) bottom = line->pitches[i];
        if (line->pitches[i] > top) top = line->pitches[i];
    }
    if (range.is_even && line->count == 2) {
        /* Give every possible leap the same starting register in both
         * directions whenever it fits. Wider pairs need a whole octave
         * in the direction of travel, whatever distance was drawn. */
        int first = line->pitches[0], reach = line->reach;
        int start = within_octave(first + shift, range.lowest + reach);
        if (start + reach <= range.highest) {
            bottom = first - reach;
            top = first + reach;
        } else if (line->pitches[1] > first) top = first + OCTAVE;
        else bottom = first - OCTAVE;
    }
    int place = within_octave(bottom + shift, range.lowest);
    int room = range.highest - place - (top - bottom), octaves = room < 0 ? 0 : room / OCTAVE;
    return place + (range.is_high ? octaves : roll(octaves + 1)) * OCTAVE - bottom;
}

static int place_note(int note, struct Range range)
{
    if (range.home) return within_octave(note, range.home) + (roll(4) ? 0 : OCTAVE);
    int window = roll_between(range.lowest, range.highest - OCTAVE + 1);
    return within_octave(note, window);
}

static void place_tune(struct Score *score, struct Tune *tune, const struct Line *line,
                       struct Range range)
{
    int shift = score->arrangement->shift;
    tune->line = line;
    if (!line->count) return;
    tune->place = line->count > 1 ? place_line(line, shift, range)
                                  : place_note(line->pitches[0] + shift, range) - line->pitches[0];
    set_times(score, tune);
}

static void place_tunes(struct Score *score, int reference)
{
    const struct Phrase *phrase = score->phrase;
    struct Range melody = {LOWEST_KEY, HIGHEST_KEY, .is_high = has_two_parts(&phrase->format),
                           .is_even = 1};
    struct Range bass = {LOWEST_BASS, HIGHEST_BASS_LINE, .is_even = 1};
    struct Range lead = {LOWEST_LEAD, HIGHEST_LEAD};
    if (score->arrangement->traits & LINE_ABOVE) melody.highest = HIGHEST_BELOW_LINE;
    int low = is_bass_line(phrase);
    struct Range target = low ? bass : melody;
    if (score->arrangement->scale_registers) {
        int lower = roll(REGISTER_CHANCES) < score->arrangement->lower_chance;
        target.is_even = 0;
        target.lowest = reference - (lower ? PERFECT_FOURTH : 0);
        target.highest = target.lowest + OCTAVE - 1;
    }
    if (score->arrangement->upper_registers) {
        target.home = reference;
        /* Keep the lead above both groups, whatever the drawn answer. */
        if (low) lead.lowest = LOWEST_SECOND_LINE;
    }
    place_tune(score, &score->tune, &phrase->line, target);
    place_tune(score, &score->lead, &phrase->lead, lead);
}

/* Write the notes in the octave above a floor. Returns how often the line moves by more than a
 * fifth. */
static int write_above(int8_t *line, const int8_t *notes, int count, int floor)
{
    int wide_moves = 0;
    for (int i = 0; i < count; i++) {
        line[i] = within_octave(notes[i], floor);
        wide_moves += i && distance(line[i - 1], line[i]) > PERFECT_FIFTH;
    }
    return wide_moves;
}

/* A bass goes up and down alike in every key. It is written around C, inside one octave and with
 * as few wide moves as possible there. Then it moves to its register as a whole. */
static void shape_bass(int8_t *line, int count, int floor, int shift)
{
    int8_t notes[2 * MAX_CELLS];
    int best = floor, fewest = count, bottom = INT8_MAX;
    for (int i = 0; i < count; i++) notes[i] = line[i];
    for (int i = 0; i < OCTAVE; i++) {
        int wide_moves = write_above(line, notes, count, floor + i);
        if (wide_moves >= fewest) continue;
        fewest = wide_moves;
        best = floor + i;
    }
    write_above(line, notes, count, best);
    for (int i = 0; i < count; i++)
        if (line[i] < bottom) bottom = line[i];
    int move = within_octave(bottom + shift, LOWEST_BASS) - bottom;
    for (int i = 0; i < count; i++) line[i] += move;
}

/* Under a melody the bass is not asked for and stays below the panel. */
static void place_basses(struct Score *score)
{
    const struct Phrase *phrase = score->phrase;
    int is_line = phrase->format.bass || phrase->format.chords;
    int shift = score->arrangement->shift, count = 0;
    int8_t line[2 * MAX_CELLS];
    for (int i = 0; i < phrase->harmony.count; i++) {
        const struct Cell *cell = &phrase->harmony.cells[i];
        line[count++] = cell->chord.bass;
        if (cell->link != NONE) line[count++] = cell->link;
    }
    if (phrase->format.bass && count == 1)
        line[0] = place_note(line[0] + shift, (struct Range){LOWEST_BASS, HIGHEST_BASS_LINE});
    else if (is_line) shape_bass(line, count, score->arrangement->bass_floor, shift);
    else for (int i = 0; i < count; i++) line[i] = within_octave(line[i] + shift, LOWEST_BASS);
    for (int i = 0, next = 0; i < phrase->harmony.count; i++) {
        score->basses[i] = line[next++];
        score->links[i] = phrase->harmony.cells[i].link == NONE ? NONE : line[next++];
    }
}

static int lies_below_bass(const struct Score *score)
{
    const struct Line *line = score->tune.line;
    for (int i = 0; i < line->count; i++) {
        int cell = line->cells[i], pitch = line->pitches[i] + score->tune.place;
        if (pitch < score->basses[cell] || pitch < score->links[cell]) return 1;
    }
    return 0;
}

/* Chords. */

/* How the notes of a chord are struck. */
enum Pattern { HELD, REPEATED, SYNCOPATED, SPREAD };

/* A chord to play has a single attack, also on the first hearing of a two-part question. */
static enum Pattern draw_pattern(const struct Arrangement *arrangement)
{
    if (arrangement->phrase->format.chords) return HELD;
    if (arrangement->traits & BROKEN) return SPREAD;
    return arrangement->is_busy ? roll_between(REPEATED, SPREAD) : HELD;
}

/* Use a softer, distinct instrument for every ungraded chord, including
 * its low note. Both parts of the passage keep the same orchestration. */
static enum Voice chord_voice(const struct Score *score, int i)
{
    if (SHORT_COURSE && score->phrase->format.chords && !score->phrase->harmony.cells[i].is_asked)
        return SECOND;
    return CHORDS;
}

static void strike(struct Question *question, enum Voice voice, const int8_t *pitches, int count,
                   struct Bar bar, enum Pattern pattern)
{
    int half = bar.length / 2, again = pattern == SYNCOPATED ? half - 1 : half;
    if (pattern == SPREAD) {
        for (int tick = 0; tick < bar.length; tick++)
            add_sound(question, voice, pitches[tick % count], bar.at + tick, 1);
        return;
    }
    for (int i = 0; i < count; i++) {
        int first_length = pattern == HELD ? bar.length : again;
        add_sound(question, voice, pitches[i], bar.at, first_length);
        if (pattern != HELD)
            add_sound(question, voice, pitches[i], bar.at + again, bar.length - again);
    }
}

static int collect(uint16_t tones, int lowest, int8_t *pitches)
{
    int count = 0;
    for (int pitch = lowest; pitch < lowest + OCTAVE; pitch++)
        if (has_tone(tones, pitch)) pitches[count++] = pitch;
    return count;
}

static uint16_t move_tones(uint16_t tones, int shift)
{
    uint16_t moved = 0;
    for (int i = 0; i < OCTAVE; i++)
        if (has_tone(tones, i)) moved |= one_tone(i + shift);
    return moved;
}

/* A chord in the middle. A single note sounds in two octaves. */
static void add_pad(struct Question *question, const struct Score *score, int cell,
                    enum Pattern pattern)
{
    int lowest = score->phrase->format.bass ? LOWEST_HIGH_PAD : LOWEST_PAD;
    if (score->phrase->format.bass && score->arrangement->upper_registers)
        lowest = LOWEST_SECOND_LINE;
    int8_t pitches[OCTAVE];
    uint16_t tones = score->phrase->harmony.cells[cell].chord.upper;
    int count = collect(move_tones(tones, score->arrangement->shift), lowest, pitches);
    if (count == 1) pitches[count++] = pitches[0] + OCTAVE;
    strike(question, CHORDS, pitches, count, score->bars[cell], pattern);
}

/* The upper notes of a chord to play, from the lowest to the highest. The highest is one that all
 * rivals of the chord have. It is placed first, or its octave would tell them apart, and the
 * others lie less than an octave below it. Where a ninth may rub against the third, the third
 * lies below all of them, right above the bass, or the others would come too high. */
static struct Voicing voice_chord(const struct Cell *cell, int shift, int floor, int lowest_third)
{
    struct Voicing voicing = {0};
    uint16_t tones = tones_of(&cell->chord) & ~one_tone(cell->chord.bass);
    int lowest = floor;
    if (may_rub_against_third(cell)) {
        int third = within_octave(cell->chord.third + shift, lowest_third);
        voicing.pitches[voicing.count++] = third;
        tones &= ~one_tone(cell->chord.third);
        lowest = third + 1;
    }
    if (cell->top != NONE) {
        lowest = within_octave(cell->top + shift, lowest + OCTAVE - 1) - OCTAVE + 1;
        tones |= one_tone(cell->top);
    }
    voicing.count += collect(move_tones(tones, shift), lowest, voicing.pitches + voicing.count);
    return voicing;
}

/* So high above the bass that the two do not blur. */
static int floor_over_bass(const struct Score *score, int cell)
{
    enum { LEAST_GAP = 3 };
    int bass = score->basses[cell], link = score->links[cell];
    int floor = (link > bass ? link : bass) + LEAST_GAP;
    return floor > LOWEST_PAD ? floor : LOWEST_PAD;
}

/* Only the bass is low, or the chords would blur. They lie above its whole line, so that they
 * stay together while it moves. Two notes alone lie close together on the panel. */
static void place_chords(struct Score *score)
{
    const struct Harmony *harmony = &score->phrase->harmony;
    int floor = LOWEST_PAD, shift = score->arrangement->shift;
    for (int i = 0; i < harmony->count; i++)
        if (floor < floor_over_bass(score, i)) floor = floor_over_bass(score, i);
    for (int i = 0; i < harmony->count; i++) {
        const struct Cell *cell = &harmony->cells[i];
        int is_pair = count_tones(tones_of(&cell->chord)) == 2;
        if (is_pair) score->basses[i] = within_octave(score->basses[i], LOWEST_KEY);
        score->chords[i] = voice_chord(cell, shift, is_pair ? score->basses[i] + 1 : floor,
                                       floor_over_bass(score, i));
    }
}

static void add_chords(struct Question *question, const struct Score *score)
{
    const struct Arrangement *arrangement = score->arrangement;
    enum Pattern pattern = draw_pattern(arrangement);
    if (arrangement->traits & (BARE | PEDAL)) return;
    for (int i = 0; i < score->phrase->harmony.count; i++) {
        const struct Voicing *chord = &score->chords[i];
        if (score->phrase->format.chords)
            strike(question, chord_voice(score, i), chord->pitches, chord->count, score->bars[i], pattern);
        else add_pad(question, score, i, pattern);
    }
}

/* A line to play may be the bass itself. */
static int has_basses(const struct Score *score)
{
    return !is_bass_line(score->phrase) && !(score->arrangement->traits & BARE);
}

/* A chord to play includes its bass. In a bass exercise the chord instrument also
 * takes the low note over a dash, so each bass attack calls for one key. */
static void add_basses(struct Question *question, const struct Score *score)
{
    const struct Format *format = &score->phrase->format;
    if (!has_basses(score)) return;
    for (int i = 0; i < score->phrase->harmony.count; i++) {
        int backing = format->bass && !score->phrase->harmony.cells[i].is_asked;
        enum Voice voice = format->chords || backing ? chord_voice(score, i) : BASS;
        struct Bar bar = time_of_bass(score, i), then = time_of_link(score, i);
        add_sound(question, voice, score->basses[i], bar.at, bar.length);
        if (score->links[i] != NONE)
            add_sound(question, voice, score->links[i], then.at, then.length);
    }
}

/* Lines. */

static void add_tune(struct Question *question, const struct Score *score,
                     const struct Tune *tune, enum Voice voice)
{
    for (int i = 0; i < tune->line->count; i++)
        add_sound(question, voice, tune->line->pitches[i] + tune->place, tune->times[i],
                  length_of(score, tune, i));
}

/* A line that competes has only notes that say nothing about the chord. */
static void add_second_line(struct Question *question, const struct Score *score, int lowest)
{
    int last = 0;
    for (int i = 0; i < score->phrase->harmony.count; i++) {
        struct Bar bar = score->bars[i];
        int8_t pitches[OCTAVE];
        uint16_t tones = score->phrase->harmony.cells[i].common;
        int count = collect(move_tones(tones, score->arrangement->shift), lowest, pitches);
        int at = roll(TICKS_PER_BEAT);
        while (at < bar.length) {
            int next = at + roll_between(2, 3), choice = roll(count);
            if (pitches[choice] == last) choice = (choice + 1) % count;
            if (next > bar.length) next = bar.length;
            add_sound(question, SECOND, last = pitches[choice], bar.at + at, next - at);
            at = next;
        }
    }
}

static void add_lines(struct Question *question, const struct Score *score)
{
    const struct Arrangement *arrangement = score->arrangement;
    const struct Phrase *phrase = score->phrase;
    int is_alone = !phrase->lead.count && !has_two_parts(&phrase->format);
    add_tune(question, score, &score->tune, is_bass_line(phrase) ? BASS : MELODY);
    add_tune(question, score, &score->lead, MELODY);
    if (arrangement->traits & LINE_ABOVE)
        add_second_line(question, score, LOWEST_LINE_ABOVE);
    else if (arrangement->is_busy && is_alone && phrase->format.melody)
        add_second_line(question, score, LOWEST_COMPANION + roll(OCTAVE));
    else if (arrangement->is_busy && is_alone)
        add_second_line(question, score, LOWEST_SECOND_LINE);
}

/* What is asked for. */

static void ask_note(struct Question *question, const struct Score *score, int cell,
                     struct Note note)
{
    const struct Cell *source = &score->phrase->harmony.cells[cell];
    note.step = written_step(source, note.pitch - score->arrangement->shift);
    ask(question, moved_key(score, source->key), note);
}

static void ask_line(struct Question *question, const struct Score *score)
{
    const struct Tune *tune = &score->tune;
    for (int i = 0; i < tune->line->count; i++)
        ask_note(question, score, tune->line->cells[i], (struct Note){
            .at = tune->times[i], .length = length_of(score, tune, i),
            .pitch = tune->line->pitches[i] + tune->place, .match = i ? FROM_LAST : ANYWHERE});
}

static void ask_link(struct Question *question, const struct Score *score, int i,
                     enum Match match)
{
    struct Bar bar = time_of_link(score, i);
    if (score->links[i] == NONE) return;
    ask_note(question, score, i, (struct Note){
        .at = bar.at, .length = bar.length, .pitch = score->links[i], .match = match});
}

static void ask_bass(struct Question *question, const struct Score *score, int i)
{
    struct Bar bar = time_of_bass(score, i);
    ask_note(question, score, i, (struct Note){
        .at = bar.at, .length = bar.length, .pitch = score->basses[i],
        .match = question->note_count ? FROM_LAST : ANYWHERE});
    ask_link(question, score, i, FROM_LAST);
}

/* The bass may lie on top once more. It is played once. The others stay while it moves on. */
static void ask_chord(struct Question *question, const struct Score *score, int i)
{
    const struct Cell *cell = &score->phrase->harmony.cells[i];
    const struct Voicing *chord = &score->chords[i];
    int shift = score->arrangement->shift, bass = score->basses[i];
    for (int j = -1; j < chord->count; j++) {
        int pitch = j < 0 ? bass : chord->pitches[j];
        if (j >= 0 && pitch_class(pitch) == pitch_class(bass)) continue;
        struct Bar bar = j < 0 ? time_of_bass(score, i) : score->bars[i];
        ask(question, moved_key(score, cell->key), (struct Note){
            .at = bar.at, .length = bar.length, .pitch = pitch,
            .match = j < 0 ? ANYWHERE : TOGETHER,
            .step = step_in_moved_chord(cell, pitch - shift, shift)});
    }
    ask_link(question, score, i, ANYWHERE);
}

static void ask_progression(struct Question *question, const struct Score *score)
{
    for (int i = 0; i < score->phrase->harmony.count; i++) {
        if (!score->phrase->harmony.cells[i].is_asked) continue;
        if (question->task == PLAY_CHORDS) ask_chord(question, score, i);
        else ask_bass(question, score, i);
    }
}

/* The learner sees which chords of the progression are not asked for. */
static void list_rests(struct Question *question, const struct Score *score)
{
    for (int i = 0; i < score->phrase->harmony.count; i++) {
        struct Bar bar = score->bars[i];
        if (score->phrase->harmony.cells[i].is_asked) continue;
        question->rests[question->rest_count++] = (struct Rest){bar.at, bar.length};
    }
}

/* The tonic follows when the music is over. */
static void ask_home(struct Question *question, const struct Score *score)
{
    ask(question, question->last_key, (struct Note){
        .at = score->end, .length = 2 * TICKS_PER_BEAT, .pitch = question->last_key.tonic});
}

static enum Task task_for(struct Format format, int second)
{
    if (format.asks_home) return PLAY_HOME;
    if (format.melody && !second) return PLAY_MELODY;
    return format.chords ? PLAY_CHORDS : PLAY_BASS;
}

static void ask_task(struct Question *question, const struct Score *score)
{
    if (question->task == PLAY_HOME) ask_home(question, score);
    else if (question->task == PLAY_MELODY || is_bass_line(score->phrase))
        ask_line(question, score);
    else ask_progression(question, score);
    if (question->task != PLAY_HOME) list_rests(question, score);
}

/* A lone target sounds by itself. In a phrase, keep the preceding chord
 * for context unless it would cut a short answer in two. */
static void plan_corrections(struct Question *question, const struct Score *score)
{
    const struct Harmony *harmony = &score->phrase->harmony;
    if (question->task == PLAY_HOME) {
        /* The last single note deliberately says nothing about the key.
         * Replay V and the chord it led to, even in a deceptive cadence. */
        for (int i = harmony->count - 2; i >= harmony->last_change; i--) {
            const struct Chord *chord = &harmony->cells[i].chord;
            if (chord->root != pitch_class(harmony->last_key.tonic + PERFECT_FIFTH) ||
                chord->third != pitch_class(harmony->last_key.tonic - 1) ||
                harmony->cells[i + 1].chord.third == NONE) continue;
            question->notes[0].context = score->bars[i].at;
            question->notes[0].until = score->bars[i + 1].at + score->bars[i + 1].length;
            return;
        }
    }
    if (is_single_note(question)) {
        question->notes[0].context = question->notes[0].at;
        question->notes[0].until = question->notes[0].at + question->notes[0].length;
        return;
    }
    int bar = 0, first = 0;
    for (int i = 0; i < question->note_count; i++) {
        struct Note *note = &question->notes[i];
        while (bar + 1 < harmony->count && score->bars[bar + 1].at <= note->at)
            bar++;
        if (!i) first = score->bars[bar].at;
        int end = score->bars[bar].at + score->bars[bar].length;
        int include_previous = bar && end - score->bars[bar - 1].at <= CORRECTION_TICKS;
        note->context = score->bars[bar - include_previous].at;
        if (question->note_count > 1) {
            const struct Note *last = &question->notes[question->note_count - 1];
            int finish = last->at + last->length;
            if (finish <= first + CORRECTION_TICKS && finish > note->context + CORRECTION_TICKS)
                note->context = first;
        }
        note->until = note->context + CORRECTION_TICKS;
        /* A suspension and its resolution need the same two chords. */
        if (i && question->task == PLAY_MELODY) {
            struct Note *previous = &question->notes[i - 1];
            int change = score->bars[bar].at;
            if (previous->at < change && previous->at + previous->length > change) {
                previous->context = note->context = score->bars[bar - 1].at;
                previous->until = note->until = end;
            }
        }
    }
}

/* Home is found from all voices. */
static int is_asked_for(const struct Question *question, enum Voice voice)
{
    return voice == question->voice || question->task == PLAY_HOME;
}

/* The part to play is as loud as the keys, and the backing together stays below it. */
static void balance(struct Question *question, int is_busy)
{
    static const uint8_t ahead[] = {[MELODY] = 100, [SECOND] = 100, [CHORDS] = 80, [BASS] = 100};
    static const uint8_t behind[] = {[MELODY] = 50, [SECOND] = 40, [CHORDS] = 25, [BASS] = 60};
    for (int voice = 0; voice < VOICES; voice++) {
        struct Instrument *instrument = &question->band.instruments[voice];
        int foreground = is_asked_for(question, voice);
        int percent = foreground ? ahead[voice] : behind[voice];
        instrument->level = instrument->level * percent / 100;
        if (!foreground && !is_busy) {
            int backing = question->task == PLAY_BASS ? 5 : 7;
            instrument->level = instrument->level * backing / 10;
        }
        /* A chord already sums several notes. Cancel the single-line
         * boost for its whole ensemble, preserving the internal balance. */
        if (SHORT_COURSE && (question->task == PLAY_CHORDS || question->task == PLAY_HOME))
            instrument->level = (instrument->level * 2 + 1) / 3;
    }
}

/* Where the home note is asked for and the music never leaves it, a note that is named gives
 * the pitch and nothing else. */
static void set_reference(struct Question *question, const struct Score *score)
{
    static const uint8_t named_notes[] = {0, PERFECT_FOURTH, PERFECT_FIFTH};
    const struct Harmony *harmony = &score->phrase->harmony;
    question->key = moved_key(score, harmony->cells[0].key);
    question->last_key = moved_key(score, harmony->last_key);
    question->hides_home = question->task == PLAY_HOME && !harmony->last_change;
    if (question->hides_home)
        question->key = key_on(SHORT_COURSE ? 0 : named_notes[roll(sizeof named_notes)], 0);
}

void arrange(struct Question *question, const struct Arrangement *arrangement)
{
    enum { LONGEST_SUNG_LINE = 5 };
    static const uint8_t voices[] = {
        [PLAY_MELODY] = MELODY, [PLAY_BASS] = BASS, [PLAY_CHORDS] = CHORDS, [PLAY_HOME] = MELODY};
    const struct Phrase *phrase = arrangement->phrase;
    static struct Score score;
    score = (struct Score){.arrangement = arrangement, .phrase = phrase};
    *question = (struct Question){.task = task_for(phrase->format, arrangement->asks_second),
                                  .beats = arrangement->beats};
    question->voice = voices[question->task];
    question->octave = question->task == PLAY_BASS ? -1 : 0;
    question->is_second_part = arrangement->asks_second;
    question->has_line_above = question->task == PLAY_MELODY && arrangement->traits & LINE_ABOVE;
    question->band = arrangement->band;
    balance(question, arrangement->is_busy);
    set_reference(question, &score);
    lay_out(&score);
    place_tunes(&score, reference_pitch(question));
    if (has_basses(&score)) {
        place_basses(&score);
        while (lies_below_bass(&score)) score.tune.place += OCTAVE;
    }
    if (phrase->format.chords) place_chords(&score);
    add_chords(question, &score);
    add_basses(question, &score);
    add_lines(question, &score);
    ask_task(question, &score);
    plan_corrections(question, &score);
    int is_line = question->task == PLAY_MELODY || question->task == PLAY_BASS;
    question->is_sung =
        is_line && question->note_count <= LONGEST_SUNG_LINE && stays_in_key(&phrase->harmony);
}
