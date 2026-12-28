/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Goes through everything that a lesson can ask. Listeners who hear all of it but the one
 * thing that the lesson is about take the best guess, and none of them may pass.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cases.h"
#include "check.h"
#include "hearkey/lesson.h"

/* The best guess. */

/* What a listener does not hear. Whoever does not hear where home is still knows how the last
 * note of the bass lies to the reference, and which notes of the bass come again. */
enum Gap { NO_LINE, NO_BASS, NO_CHORDS, NO_LINKS, NO_HOME, GAPS };

/* What a listener hears, an answer to it and how likely both are. Equal numbers mean equal
 * music. */
struct Case {
    uint64_t cue, answer;
    double chance;
};

enum { MAX_CASES = 1 << 20, SLOTS = 2 * MAX_CASES };

static struct Case cases[MAX_CASES];
static int case_count;
static int slots[SLOTS]; /* Hashed. The number of a case, counted from one. */

static uint64_t mix(uint64_t hash, int value)
{
    return (hash ^ (uint64_t)(value + 100)) * 1099511628211U;
}

/* Where this case is or could be entered. */
static int *slot_of(uint64_t cue, uint64_t answer)
{
    uint64_t hash = (cue ^ answer * 0x9e3779b97f4a7c15U) * 0xff51afd7ed558ccdU;
    for (int i = hash >> 40;; i++) {
        int *slot = &slots[i % SLOTS];
        const struct Case *entry = &cases[*slot - (*slot > 0)];
        if (!*slot || (entry->cue == cue && entry->answer == answer)) return slot;
    }
}

/* The same case adds to its chance. */
static void add_case(uint64_t cue, uint64_t answer, double chance)
{
    int *slot = slot_of(cue, answer);
    if (!*slot) {
        if (case_count == MAX_CASES) abort();
        cases[case_count++] = (struct Case){.cue = cue, .answer = answer};
        *slot = case_count;
    }
    cases[*slot - 1].chance += chance;
}

/* The same cues lie together, and the likeliest answer to each comes first. */
static int compare_cases(const void *a, const void *b)
{
    const struct Case *x = a, *y = b;
    if (x->cue != y->cue) return x->cue < y->cue ? -1 : 1;
    return (x->chance < y->chance) - (x->chance > y->chance);
}

/* How often the likeliest answer to each cue is right, or zero without cases. */
static double best_guess(void)
{
    double all = 0, hits = 0;
    for (int i = case_count - 1; i >= 0; i--) *slot_of(cases[i].cue, cases[i].answer) = 0;
    qsort(cases, case_count, sizeof *cases, compare_cases);
    for (int i = 0; i < case_count; i++) {
        all += cases[i].chance;
        if (!i || cases[i].cue != cases[i - 1].cue) hits += cases[i].chance;
    }
    case_count = 0;
    return all > 0 ? hits / all : 0;
}

/* Somebody passes with twelve right answers before the third miss. In a review only some of
 * the questions are about the thing that is not heard. */
static double chance_to_pass(double hit, int questions)
{
    double miss = 1 - hit, n = questions;
    return pow(hit, n) * (1 + n * miss + n * (n + 1) / 2 * miss * miss);
}

/* The same for somebody who knows every question that returns and remembers its answer. */
static double chance_with_memory(double hit, int questions)
{
    double miss = 1 - hit, n = questions;
    return pow(hit, n) + n * pow(hit, n - 1) * miss +
           n * (n - 1) / 2 * pow(hit, n - 2) * miss * miss;
}

/* Chords. */

/* Every note of the bass by the place where it was heard first. */
static uint64_t mix_repeats(uint64_t cue, const struct Harmony *harmony)
{
    int8_t basses[2 * MAX_CELLS];
    int count = 0;
    for (int i = 0; i < harmony->count; i++) {
        const int8_t notes[] = {harmony->cells[i].chord.bass, harmony->cells[i].link};
        for (int j = 0; j < 2; j++) {
            int first = 0;
            if (notes[j] == NONE) continue;
            basses[count++] = notes[j];
            while (basses[first] != notes[j]) first++;
            cue = mix(cue, first);
        }
    }
    return cue;
}

static void add_harmony(const struct Harmony *harmony, enum Gap gap)
{
    uint64_t cue = 1, answer = 1;
    if (gap != NO_CHORDS) cue = mix_repeats(cue, harmony);
    if (gap == NO_HOME) {
        cue = mix(cue, harmony->cells[harmony->count - 1].chord.bass);
        add_case(cue, harmony->last_key.tonic, every.chance);
        return;
    }
    for (int i = 0; i < harmony->count; i++) {
        const struct Cell *cell = &harmony->cells[i];
        const struct Chord *chord = &cell->chord;
        int hides_bass = gap == NO_BASS && cell->is_asked;
        int hides_tones = gap == NO_CHORDS && cell->is_asked;
        int hides_link = hides_bass || gap == NO_LINKS;
        if (hides_bass) answer = mix(answer, chord->bass);
        else cue = mix(cue, chord->bass);
        if (hides_tones) answer = mix(answer, tones_of(chord));
        cue = mix(cue, hides_tones ? cell->top : chord->upper);
        if (hides_link) answer = mix(answer, cell->link);
        else cue = mix(cue, cell->link);
    }
    add_case(cue, answer, every.chance);
}

/* Goes through all cases of a progression. */
static double enumerate_harmony(struct Text text, int is_minor, int width, enum Gap gap)
{
    struct Key key = key_on(0, is_minor);
    first_case();
    do {
        struct Harmony harmony;
        if (draw_harmony(&harmony, text, key, key, width, 0)) add_harmony(&harmony, gap);
    } while (next_case());
    return best_guess();
}

enum { MAX_FIXED = 1024 };

/* Identical text in another lesson can describe the same exhaustive draw.
 * It uses the enumerator, never the random stream that selects the text.
 * Keep the comparisons and their weights even when the draw is repeated. */
static double guess_harmony(struct Text text, int is_minor, int width, enum Gap gap)
{
    enum { CAPACITY = 256 };
    static struct Enumeration {
        char words[MAX_FIXED];
        int length, minor, width;
        enum Gap gap;
        double hit;
    } recent[CAPACITY];
    static int next, count;
    int length = (int)(text.end - text.at);
    for (int i = 0; i < count; i++) {
        const struct Enumeration *e = &recent[i];
        if (e->minor == is_minor && e->width == width && e->gap == gap &&
            e->length == length && !memcmp(e->words, text.at, length)) return e->hit;
    }
    double hit = enumerate_harmony(text, is_minor, width, gap);
    if (length <= MAX_FIXED) {
        struct Enumeration *e = &recent[next];
        *e = (struct Enumeration){.length = length, .minor = is_minor, .width = width,
                                  .gap = gap, .hit = hit};
        memcpy(e->words, text.at, length);
        next = (next + 1) % CAPACITY;
        if (count < CAPACITY) count++;
    }
    return hit;
}

/* The listener knows by how much the key changes, so one distance is drawn for each change. The
 * last changes may stay open. */
static struct Text fix_changes(char fixed[MAX_FIXED], struct Text text, int open_changes)
{
    char word[MAX_WORD], *end = fixed;
    int changes = count_parts(text, '>') - 1;
    while (next_word(&text, word)) {
        struct Text rest = whole_text(word);
        if (*word == '>' && changes-- > open_changes) {
            rest.at++;
            rest = part_of(rest, ',', roll(count_parts(rest, ',')));
            *end++ = '>';
        }
        end += snprintf(end, fixed + MAX_FIXED - end, "%.*s ", (int)(rest.end - rest.at), rest.at);
    }
    return (struct Text){fixed, end};
}

/* The home notes of a lesson that begins with the name of another note. */
static struct Text add_homes(char moved[MAX_FIXED], struct Text text, struct KeyRange keys)
{
    char homes[MAX_WORD] = ">", *end = homes + 1;
    uint16_t known = 0;
    for (int fifths = -keys.most; fifths <= keys.most; fifths++) {
        int tonic = pitch_class(PERFECT_FIFTH * fifths);
        if (abs(fifths) < keys.least || has_tone(known, tonic)) continue;
        end += snprintf(end, homes + sizeof homes - end, known ? ",%d" : "%d", tonic);
        known |= one_tone(tonic);
    }
    int length = snprintf(moved, MAX_FIXED, "%s %.*s", homes, (int)(text.end - text.at), text.at);
    return (struct Text){moved, moved + length};
}

/* Lines. */

struct Hunt {
    const struct Harmony *harmony;
    const struct Line *model; /* The line that sounds. */
    struct Outline dealt;     /* Its first degree and its direction, if they were not drawn. */
};

static int direction(int from, int to)
{
    return (to > from) - (to < from);
}

/* The listener notices when a note comes again at once or after another one. */
static int repeats_alike(const struct Line *line, int pitch, const struct Line *model)
{
    enum { SPAN = 2 };
    for (int i = line->count - 1; i >= 0 && i >= line->count - SPAN; i--) {
        int is_same = pitch_class(line->pitches[i]) == pitch_class(pitch);
        int is_same_in_model =
            pitch_class(model->pitches[i]) == pitch_class(model->pitches[line->count]);
        if (is_same != is_same_in_model) return 0;
    }
    return 1;
}

static int has_same_outline(const struct Line *line, int pitch, const struct Line *model)
{
    int at = line->count;
    if (!at) return model->count == 1 || pitch_class(pitch) == pitch_class(model->pitches[0]);
    return direction(line->pitches[at - 1], pitch) ==
           direction(model->pitches[at - 1], model->pitches[at]);
}

/* The listener knows the first note, the ups and downs and the chord below each note. */
static int sounds_alike(const struct Line *line, int pitch, const struct Line *model)
{
    return line->cell == model->cells[line->count] && repeats_alike(line, pitch, model) &&
           has_same_outline(line, pitch, model);
}

/* So many notes take part in the draw. */
static int count_drawn(const struct Hunt *search, const struct Line *line,
                       const struct Options *options)
{
    int count = 0;
    for (int i = 0; i < options->count; i++)
        count += !search->dealt.count ||
                 has_same_outline(line, options->list[i].pitch, search->model);
    return count;
}

/* All lines that could have come instead. */
static void hunt(const struct Hunt *search, struct Text words, struct Line line, double chance)
{
    char word[MAX_WORD];
    int has_word = next_word(&words, word);
    while (has_word && *word == '/') {
        begin_group(&line, search->harmony);
        has_word = next_word(&words, word);
    }
    if (!has_word) {
        uint64_t answer = 0;
        if (!is_singable(&line, search->harmony)) return;
        for (int i = 0; i < line.count; i++)
            answer = answer * 13 + pitch_class(line.pitches[i]) + 1;
        add_case(0, answer, chance);
        return;
    }
    struct Options options;
    find_options(&options, word, &line, search->harmony);
    for (int i = 0; i < options.count; i++) {
        struct Line longer = line;
        if (!sounds_alike(&line, options.list[i].pitch, search->model)) continue;
        add_note(&longer, options.list[i]);
        hunt(search, words, longer, chance / count_drawn(search, &line, &options));
    }
}

/* A line that cannot be sung is drawn again in the same way. Where no sample can be sung, the way
 * is rare, but the line that sounds may have come from it. */
static double chance_to_be_sung(const struct Hunt *search, struct Text words)
{
    enum { SAMPLES = 60 };
    struct Line line;
    int sung = 0;
    for (int i = 0; i < SAMPLES; i++)
        sung += draw_line(&line, words, search->harmony, &search->dealt, 0);
    return (double)(sung ? sung : 1) / SAMPLES;
}

/* An outline leaves the last two notes open, so two more follow the pair. */
static struct Outline outline_of_pair(struct Line line)
{
    line.count += 2;
    return outline_of(&line);
}

static double guess_line(const struct Phrase *phrase, const struct Subject *subject)
{
    struct Hunt search = {.harmony = &phrase->harmony, .model = &phrase->line};
    struct Text text = whole_text(subject->line);
    int ways = count_parts(text, ';');
    if (subject->traits & DEALT) search.dealt = outline_of_pair(phrase->line);
    for (int i = 0; i < ways; i++) {
        struct Line line = {0};
        struct Text words = part_of(text, ';', i);
        double sung = ways > 1 ? chance_to_be_sung(&search, words) : 1;
        begin_group(&line, &phrase->harmony);
        hunt(&search, words, line, 1 / (ways * sung));
    }
    double hit = best_guess();
    CHECK(hit > 0, "the line that sounds is not among those that could sound");
    return hit;
}

/* Subjects. */

/* How often each listener is right. Zero where the subject does not ask for what is missed. */
struct Rates {
    double hits[GAPS];
};

struct Mean {
    double sum;
    int count;
};

static void add_hit(struct Mean *mean, double hit)
{
    mean->sum += hit;
    mean->count++;
}

static double mean_of(struct Mean mean)
{
    return mean.count ? mean.sum / mean.count : 0;
}

static int is_bass_line(const struct Subject *subject)
{
    return subject->line && !read_format(subject->format).melody;
}

static void check_format(const char *title, const struct Subject *subject,
                         const struct Phrase *phrase)
{
    struct Format format = phrase->format;
    int asked = 0, links = 0;
    for (int i = 0; i < phrase->harmony.count; i++) {
        const struct Cell *cell = &phrase->harmony.cells[i];
        if (!cell->is_asked) continue;
        asked++;
        links += cell->link != NONE;
        CHECK(!format.chords || count_tones(tones_of(&cell->chord)) == format.width,
              "%s has a chord with %d notes", title, count_tones(tones_of(&cell->chord)));
    }
    if (subject->line)
        CHECK(phrase->line.count == (format.melody ? format.melody : format.bass),
              "%s has a line of %d notes", title, phrase->line.count);
    if (format.chords)
        CHECK(asked == format.chords && links == (format.has_links ? asked : 0),
              "%s asks for %d chords and %d links", title, asked, links);
    if (format.bass && !is_bass_line(subject))
        CHECK(asked + links == format.bass, "%s asks for %d notes of the bass", title,
              asked + links);
}

/* Draws many phrases and looks at their lines. Among short ones the hits differ most, so they
 * need more draws, and they take less time. */
static double rate_lines(const char *title, const struct Subject *subject, int is_minor)
{
    enum { SHORT = 6 };
    struct Format format = read_format(subject->format);
    int samples = format.melody + format.bass <= SHORT ? 1000 : 300;
    struct Key key = key_on(0, is_minor);
    struct Mean mean = {0};
    for (int i = 0; i < samples; i++) {
        struct Phrase phrase;
        struct Plan plan = {.start = key, .home = key,
                            .harmony_way = roll(harmony_ways(subject, is_minor)),
                            .line_way = roll(line_ways(subject))};
        int is_drawn = draw_phrase(&phrase, subject, &plan);
        CHECK(is_drawn, "%s has no music", title);
        if (!is_drawn) break;
        check_format(title, subject, &phrase);
        if (subject->line) add_hit(&mean, guess_line(&phrase, subject));
    }
    return mean_of(mean);
}

/* Tries several distances for the changes of the key. Not all of them go together. */
static double rate_changes(const char *title, struct Text chords, int is_minor, int width,
                           enum Gap gap)
{
    enum { SAMPLES = 3, MOST_TRIES = 500 };
    struct Mean mean = {0};
    for (int i = 0; i < MOST_TRIES && mean.count < SAMPLES; i++) {
        char fixed[MAX_FIXED];
        struct Text heard = fix_changes(fixed, chords, gap == NO_HOME);
        double hit = guess_harmony(heard, is_minor, width, gap);
        if (hit > 0) add_hit(&mean, hit);
    }
    CHECK(mean.count == SAMPLES, "%s has changes that do not go together", title);
    return mean_of(mean);
}

static double rate_chords(const char *title, const struct Subject *subject, int is_minor,
                          struct KeyRange keys, enum Gap gap)
{
    struct Text text = text_in_mode(subject->harmony, is_minor);
    int width = read_format(subject->format).width;
    struct Mean mean = {0};
    for (int way = 0; way < count_parts(text, ';'); way++) {
        char moved[MAX_FIXED];
        struct Text chords = part_of(text, ';', way);
        if (count_parts(chords, '>') > 1) {
            add_hit(&mean, rate_changes(title, chords, is_minor, width, gap));
            continue;
        }
        if (gap == NO_HOME) chords = add_homes(moved, chords, keys);
        double hit = guess_harmony(chords, is_minor, width, gap);
        CHECK(hit > 0, "%s has a progression without music", title);
        add_hit(&mean, hit);
    }
    return mean_of(mean);
}

static int asks_for(const struct Subject *subject, enum Gap gap)
{
    struct Format format = read_format(subject->format);
    switch (gap) {
    case NO_LINE: return subject->line != NULL;
    case NO_BASS: return format.bass && !is_bass_line(subject);
    case NO_CHORDS: return format.chords > 0;
    case NO_LINKS: return format.has_links;
    default: return format.asks_home;
    }
}

/* In the mode that is easier to guess. */
static struct Rates rate_subject(const char *title, const struct Subject *subject,
                                 struct KeyRange keys)
{
    struct Rates rates = {0};
    for (int is_minor = 0; is_minor < 2; is_minor++) {
        if (!(subject->modes & (is_minor ? MINOR_KEYS : MAJOR_KEYS))) continue;
        rates.hits[NO_LINE] = fmax(rates.hits[NO_LINE], rate_lines(title, subject, is_minor));
        for (int gap = NO_BASS; gap < GAPS; gap++)
            if (asks_for(subject, gap))
                rates.hits[gap] = fmax(rates.hits[gap],
                                       rate_chords(title, subject, is_minor, keys, gap));
    }
    return rates;
}

/* Lessons. */

static void check_guess(const char *title, double hit, int questions)
{
    const double LIMIT = .02;
    double chance = chance_to_pass(hit, questions);
    CHECK(chance < LIMIT, "%s is passed by guessing %.3f of its answers", title, hit);
}

/* A conservative bound even if every subject return could be answered from memory. */
static void check_memory(const char *title, double hit, enum Gap gap)
{
    const double LIMIT = .03;
    double chance = gap == NO_HOME ? 0 : chance_with_memory(hit, QUESTIONS);
    CHECK(chance < LIMIT, "%s is passed by remembering, %.3f of its answers are guessed", title,
          hit);
}

/* In a review a listener may miss any subject. */
static void check_review(const struct Lesson *lesson, const struct Rates *rates)
{
    int count = subject_count(lesson);
    for (int i = 0; i < count; i++)
        for (int gap = 0; gap < GAPS; gap++) {
            const struct Subject *subject = &subjects[lesson->subjects[i]];
            double hit = rates[lesson->subjects[i]].hits[gap];
            int last_round = rounds_in(lesson, i) - 1;
            hit = pow(hit, 1 + phrase_of_round(lesson, i, last_round));
            if (!asks_for(subject, gap)) continue;
            check_guess(lesson->title, hit, QUESTIONS / count);
            if (lesson->kind == SUBJECT) check_memory(lesson->title, hit, gap);
        }
}

/* In a song a listener misses the same in all of its phrases. What few of them ask for has been
 * a lesson of its own. */
static void check_song(const struct Lesson *lesson, const struct Rates *rates)
{
    for (int gap = 0; gap < GAPS; gap++) {
        struct Mean mean = {0};
        for (int slot = 0; slot < QUESTIONS; slot++) {
            int subject = lesson->subjects[slot % subject_count(lesson)];
            if (asks_for(&subjects[subject], gap)) add_hit(&mean, rates[subject].hits[gap]);
        }
        if (mean.count * 3 >= QUESTIONS) check_guess(lesson->title, mean_of(mean), mean.count);
    }
}

static void add_rates(struct Rates *sum, struct Rates rates, double share)
{
    for (int gap = 0; gap < GAPS; gap++) sum->hits[gap] += share * rates.hits[gap];
}

/* The phrases over one progression, from every chord that they can begin with. */
static struct Rates rate_progression(const struct Lesson *lesson, struct Text chords)
{
    struct Rates mean = {0};
    int ways = song_ways(chords, lesson->format);
    for (int way = 0; way < ways; way++) {
        struct Subject subject;
        char text[MAX_TEXT];
        write_song_subject(&subject, text, lesson->form, lesson->format, chords, way);
        add_rates(&mean, rate_subject(lesson->title, &subject, lesson->keys), 1.0 / ways);
    }
    return mean;
}

/* So many phrases of a song take one of these progressions. */
static int phrases_over(const struct Form *form, const char *progressions)
{
    int count = 0;
    for (int i = 0; i < PHRASES; i++)
        count += ways_of(form, form->order[i] - 'a').at == progressions;
    return count;
}

/* So many progressions of a role have room for what is asked. Only these are drawn. */
static int count_possible(struct Text ways, const char *format)
{
    int count = 0;
    for (int i = 0; i < count_parts(ways, ';'); i++)
        count += song_ways(part_of(ways, ';', i), format) > 0;
    return count;
}

static void check_form(const struct Lesson *lesson)
{
    const struct Form *form = lesson->form;
    struct Rates mean = {0};
    for (int role = 0; role < MAX_ROLES && form->roles[role]; role++) {
        struct Text ways = whole_text(form->roles[role]);
        int count = count_possible(ways, lesson->format);
        CHECK(count, "%s has no chords for role %d", lesson->title, role);
        double share = (double)phrases_over(form, form->roles[role]) / (PHRASES * fmax(count, 1));
        for (int i = 0; i < count_parts(ways, ';'); i++)
            add_rates(&mean, rate_progression(lesson, part_of(ways, ';', i)), share);
    }
    for (int gap = 0; gap < GAPS; gap++)
        if (mean.hits[gap] > 0) check_guess(lesson->title, mean.hits[gap], QUESTIONS);
}

/* The keys count only where home is asked for. */
static void rate_once(struct Rates *rates, const struct Lesson *lesson, int name)
{
    static struct KeyRange rated_keys[SUBJECTS];
    static uint8_t is_rated[SUBJECTS];
    struct KeyRange *known = &rated_keys[name], keys = lesson->keys;
    int is_same = known->least == keys.least && known->most == keys.most;
    if (is_rated[name] && (is_same || !asks_for(&subjects[name], NO_HOME))) return;
    rates[name] = rate_subject(lesson->title, &subjects[name], keys);
    is_rated[name] = 1;
    *known = keys;
}

static void check_lesson(const struct Lesson *lesson)
{
    static struct Rates rates[SUBJECTS];
    for (int i = 0; i < subject_count(lesson); i++)
        rate_once(rates, lesson, lesson->subjects[i]);
    if (lesson->form) check_form(lesson);
    else if (lesson->kind == SONG) check_song(lesson, rates);
    else check_review(lesson, rates);
}

/* What a melody may do. */

static int is_allowed(const char *chords, const char *notes)
{
    struct Harmony harmony;
    struct Line line = {0};
    struct Text words = whole_text(notes);
    struct Key key = key_on(0, 0);
    char word[MAX_WORD];
    CHECK(draw_harmony(&harmony, whole_text(chords), key, key, 0, 0), "%s are no chords", chords);
    begin_group(&line, &harmony);
    while (next_word(&words, word)) {
        if (*word == '/') begin_group(&line, &harmony);
        else add_note(&line, (struct Option){.pitch = atoi(word)});
    }
    return is_singable(&line, &harmony);
}

/* Semitones above C. The rule about them is stated here once more. */
static void test_melodies(void)
{
    static const struct {
        const char *chords, *notes, *name;
        int is_allowed;
    } melodies[] = {
        {"1 5", "4 5 7 / 7 2", "a passing note", 1},
        {"1 5", "7 4 5 / 11 7", "a leap from a note that needs a step", 0},
        {"1 5", "4 5 5 / 7 2", "a repeated note that needs a step", 0},
        {"1 5", "4 7 7 / 7 2", "a repeated note of the chord", 1},
        {"6 b3", "2 4 5 / 5 4 2", "a note that rubs against two chords in a row", 0},
        {"1 5", "4 0 5 / 4 2", "a note that rests above the third", 1},
        {"1 5", "4 2 0 / 2 -1", "an end on a note of the chord", 1},
        {"1 5", "4 2 0 / 2 0", "an end above the third", 0},
        {"1 5", "0 9 7 / 7 2", "a wide leap that turns back", 1},
        {"1 5", "0 9 11 / 7 2", "a wide leap that goes on", 0},
        {"1 5", "0 7 9 / 7 2", "a fifth that goes on", 1},
        {"1 5", "0 14 12 / 7 2", "a leap of more than an octave", 0},
        {"1 5", "0 9 11 / 5", "an exercise of four notes", 1},
    };
    for (int i = 0; i < (int)(sizeof melodies / sizeof *melodies); i++)
        CHECK(is_allowed(melodies[i].chords, melodies[i].notes) == melodies[i].is_allowed,
              "%s: %s over %s", melodies[i].name, melodies[i].notes, melodies[i].chords);
}

/* The examples. */

static int has_note_outside(const struct Phrase *phrase)
{
    for (int i = 0; i < phrase->line.count; i++) {
        struct Key key = phrase->harmony.cells[phrase->line.cells[i]].key;
        if (!has_tone(scale_of(key), phrase->line.pitches[i])) return 1;
    }
    return 0;
}

/* They have music, they leave the key where the questions may, and a line that names a note
 * outside the key has it. */
static void check_examples(const struct Lesson *lesson, int is_minor)
{
    enum { SAMPLES = 100 };
    for (int i = 0; i < SAMPLES * example_count(lesson); i++) {
        int number = i % example_count(lesson);
        struct Subject subject = *example_subject(lesson, &number);
        struct Key key = key_on(0, is_minor);
        int can_leave = strchr(text_in_mode(subject.harmony, is_minor).at, '>') != NULL;
        if (subject.example_line) subject.line = subject.example_line;
        if (subject.example_harmony) subject.harmony = subject.example_harmony;
        int is_outside = subject.line && strstr(subject.line, "'") && !strstr(subject.line, "e'") &&
                         !strstr(subject.line, "w'");
        struct Phrase phrase;
        struct Plan plan = {.start = key, .home = key, .is_example = 1,
                            .harmony_way = i % harmony_ways(&subject, is_minor),
                            .line_way = subject.example_line ? number : i % line_ways(&subject)};
        int is_drawn = draw_phrase(&phrase, &subject, &plan), leaves = 0;
        CHECK(is_drawn, "%s has no example", lesson->title);
        if (!is_drawn) return;
        for (int j = 1; j < phrase.harmony.count; j++)
            leaves |= !is_same_key(phrase.harmony.cells[j].key, key);
        CHECK(leaves == can_leave, "the example of %s stays in its key", lesson->title);
        CHECK(!is_outside || has_note_outside(&phrase), "%s hides its new note", lesson->title);
    }
}

/* A fixed inflection must be singable over every progression it can
 * meet. A failed draw may still have pitches in its scratch space. */
static void check_inflections(void)
{
    for (int n = 1; n < SUBJECTS; n++) {
        struct Subject s = subjects[n];
        if (!has_inflected_lines(s.note_plan)) continue;
        const char *lines[] = {s.focus.line, s.focus.comparison};
        for (int i = 0; i < 2 && lines[i]; i++) {
            s.line = lines[i];
            for (int minor = 0; minor < 2; minor++) {
                if (!(s.modes & (minor ? MINOR_KEYS : MAJOR_KEYS))) continue;
                struct Key key = key_on(0, minor);
                struct Plan plan = {.home = key, .start = key};
                for (int h = 0; h < harmony_ways(&s, minor); h++)
                    for (int l = 0; l < line_ways(&s); l++) {
                        plan.harmony_way = h;
                        plan.line_way = l;
                        struct Phrase phrase;
                        int drawn = draw_phrase(&phrase, &s, &plan);
                        CHECK(drawn, "no legal melody for %s over %s, ways %d and %d",
                              s.line, s.harmony, l, h);
                    }
            }
        }
    }
}

int main(void)
{
    test_melodies();
    for (int i = 1; i <= LESSONS; i++) {
        const struct Lesson *lesson = &lessons[i];
        check_lesson(lesson);
        for (int is_minor = 0; lesson->new_subject && is_minor < 2; is_minor++)
            if (subject_in(lesson, lesson->new_subject - 1)->modes & (is_minor ? MINOR_KEYS : MAJOR_KEYS))
                check_examples(lesson, is_minor);
    }
    check_inflections();
    return report("phrases");
}
