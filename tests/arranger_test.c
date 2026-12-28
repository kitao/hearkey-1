/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Arranges new music for every subject and looks at what sounds and what is asked for.
 */
#include <string.h>

#include "check.h"
#include "hearkey/arranger.h"
#include "hearkey/dice.h"

enum { SEEDS = 24, NOTES_PAGE = 0, SOUNDS_PAGE = 1, HIGHEST = 96 };

static int subject; /* For the messages. */

static struct Phrase draw(uint32_t seed, int is_minor)
{
    static struct Phrase phrase;
    const struct Subject *source = &subjects[subject];
    struct Key key = key_on(0, is_minor);
    dice_start(seed, NOTES_PAGE);
    struct Plan plan = {.harmony_way = roll(harmony_ways(source, is_minor)),
                        .line_way = roll(line_ways(source)),
                        .start = key, .home = key};
    CHECK(draw_phrase(&phrase, source, &plan), "subject %d: no music with seed %d", subject,
          (int)seed);
    return phrase;
}

static struct Question sound(const struct Phrase *phrase, uint32_t seed, int shift, int is_busy,
                             int asks_second)
{
    static struct Question question;
    struct Arrangement arrangement = {.phrase = phrase, .shift = shift,
                                      .bass_floor = seed / OCTAVE % OCTAVE,
                                      .traits = subjects[subject].traits, .is_busy = is_busy,
                                      .asks_second = asks_second, .beats = 80};
    dice_start(seed, SOUNDS_PAGE);
    arrangement.band = draw_band();
    arrange(&question, &arrangement);
    return question;
}

/* Home questions close with an unrelated pitch. Hear the final key's
 * dominant and the next chord again, even when the bass is inverted. */
static void check_cadence(const struct Phrase *phrase, const struct Question *question)
{
    if (question->task != PLAY_HOME) return;
    const struct Harmony *h = &phrase->harmony;
    const struct Note *home = &question->notes[0];
    int bar = 2 * TICKS_PER_BEAT, dominant = -1;
    for (int i = h->last_change; i + 1 < h->count; i++) {
        const struct Chord *chord = &h->cells[i].chord;
        if (pitch_class(chord->root - h->last_key.tonic) == PERFECT_FIFTH &&
            chord->third == pitch_class(h->last_key.tonic - 1) &&
            count_tones(tones_of(&h->cells[i + 1].chord)) >= 3)
            dominant = i;
    }
    CHECK(dominant >= 0 && home->context == dominant * bar && home->until == (dominant + 2) * bar,
          "subject %d: heard ticks %d to %d instead of the cadence at %d", subject,
          home->context, home->until, dominant * bar);
    CHECK(home->at == h->count * bar && home->until < home->at,
          "subject %d: the correction includes the unrelated last note", subject);
}

/* Every attack of the requested voice is accounted for. The learner hears the
 * unasked bars over a dash, and a chord can double the bass at the octave. */
static void check_notes(const struct Question *question)
{
    int found = 0, others = 0;
    for (int voice = 0; voice < VOICES; voice++)
        for (int other = 0; other < voice; other++)
            CHECK(question->band.instruments[voice].program != question->band.instruments[other].program,
                  "subject %d: two voices share a sound", subject);
    if (question->task == PLAY_HOME) return;
    for (int j = 0; j < question->note_count; j++) {
        const struct Note *n = &question->notes[j];
        CHECK(n->context <= n->at && n->at + n->length <= n->until,
              "subject %d: correction cuts note %d", subject, j);
        int beats = subject == SUSPENSIONS && j >= 2 ? 6 : 4;
        CHECK(n->until - n->context <= beats * TICKS_PER_BEAT,
              "subject %d: long correction at %d", subject, j);
        if (subject == SUSPENSIONS && j >= 2)
            CHECK(n->context == 0 && n->until == 6 * TICKS_PER_BEAT,
                  "subject %d: the suspension loses its resolution at %d", subject, j);
    }
    for (int i = 0; i < question->sound_count; i++) {
        const struct Sound *sound = &question->sounds[i];
        int is_asked = 0;
        if (sound->voice != question->voice) continue;
        for (int j = 0; j < question->note_count; j++) {
            const struct Note *note = &question->notes[j];
            if (sound->at != note->at) continue;
            if (sound->pitch == note->pitch) {
                CHECK(!(found & (1 << j)), "subject %d: a repeated attack", subject);
                found |= 1 << j;
                is_asked = 1;
            }
            if (question->task == PLAY_CHORDS && note->match == ANYWHERE &&
                pitch_class(sound->pitch) == pitch_class(note->pitch)) is_asked = 1;
        }
        for (int j = 0; question->task != PLAY_BASS && j < question->rest_count; j++) {
            struct Rest rest = question->rests[j];
            if (sound->at >= rest.at && sound->at < rest.at + rest.length) is_asked = 1;
        }
        others += !is_asked;
    }
    CHECK(found == (1 << question->note_count) - 1, "subject %d: a note does not sound", subject);
    CHECK(!others, "subject %d: %d extra attacks in the part to play", subject, others);
}

static int count_sounds(const struct Question *question, enum Voice voice)
{
    int count = 0;
    for (int i = 0; i < question->sound_count; i++) count += question->sounds[i].voice == voice;
    return count;
}

/* A listening chord still needs its low note. A single bass melody has no
 * separate backing bass in the first place. */
static void check_listening_bass(const struct Phrase *phrase, const struct Question *question,
                                 int shift)
{
    if (question->task != PLAY_BASS || (phrase->line.count && !phrase->format.melody)) return;
    for (int i = 0, rest = 0; i < phrase->harmony.count; i++) {
        const struct Cell *cell = &phrase->harmony.cells[i];
        if (cell->is_asked) continue;
        CHECK(rest < question->rest_count, "subject %d: missing dash", subject);
        if (rest >= question->rest_count) return;
        int at = question->rests[rest++].at, low = HIGHEST + 1;
        for (int j = 0; j < question->sound_count; j++) {
            const struct Sound *sound = &question->sounds[j];
            if (sound->at == at && sound->voice == CHORDS && sound->pitch < low)
                low = sound->pitch;
        }
        CHECK(low <= HIGHEST && pitch_class(low) == pitch_class(cell->chord.bass + shift),
              "subject %d: wrong listening bass at %d", subject, at);
    }
}

/* Chords to play have their bass in their own voice. */
static int is_bass(const struct Question *question, const struct Sound *sound)
{
    if (sound->voice != CHORDS || count_sounds(question, BASS)) return sound->voice == BASS;
    for (int i = 0; i < question->sound_count; i++) {
        const struct Sound *other = &question->sounds[i];
        int is_together = other->at <= sound->at && sound->at < other->at + other->length;
        if (other->voice == CHORDS && is_together && other->pitch < sound->pitch) return 0;
    }
    return 1;
}

/* An octave lower a melody would lie below the bass or its second note. */
static int is_lifted(const struct Question *question)
{
    for (int i = 0; question->task == PLAY_MELODY && i < question->note_count; i++)
        for (int j = 0; j < question->sound_count; j++) {
            const struct Sound *bass = &question->sounds[j];
            const struct Note *note = &question->notes[i];
            int begin = bass->at - bass->length, end = bass->at + bass->length;
            int is_near = begin <= note->at && note->at < end && is_bass(question, bass);
            if (is_near && note->pitch - OCTAVE < bass->pitch) return 1;
        }
    return 0;
}

/* The panel reaches from F3 to G5, and OCT adds an octave on either side. Only a line that is
 * wider than an octave and a third, or one over a high bass, may go on above the panel. */
static void check_registers(const struct Question *question)
{
    enum { WIDE = OCTAVE + MAJOR_THIRD };
    int lowest = LOWEST_KEY + OCTAVE * question->octave, bottom = HIGHEST, top = 0;
    for (int i = 0; i < question->note_count; i++) {
        if (question->notes[i].pitch < bottom) bottom = question->notes[i].pitch;
        if (question->notes[i].pitch > top) top = question->notes[i].pitch;
    }
    for (int i = 0; i < question->note_count; i++) {
        const struct Note *note = &question->notes[i];
        CHECK(note->pitch >= lowest || question->task == PLAY_CHORDS,
              "subject %d asks for %d", subject, note->pitch);
        CHECK(note->pitch <= HIGHEST_KEY + OCTAVE, "subject %d: no key plays %d", subject,
              note->pitch);
        CHECK(question->task == PLAY_CHORDS || top - bottom >= WIDE || is_lifted(question) ||
                  (note->pitch >= lowest && note->pitch < lowest + KEYS),
              "subject %d: the keyboard does not lie where %d is", subject, note->pitch);
    }
    for (int i = 0; i < question->sound_count; i++) {
        const struct Sound *low = &question->sounds[i];
        CHECK(low->pitch >= LOWEST_BASS && low->pitch <= HIGHEST, "subject %d plays %d", subject,
              low->pitch);
        for (int j = 0; is_bass(question, low) && j < question->sound_count; j++) {
            const struct Sound *other = &question->sounds[j];
            int is_together = other->at < low->at + low->length &&
                              low->at < other->at + other->length;
            CHECK(!is_together || other->pitch >= low->pitch,
                  "subject %d: %d of voice %d lies below the bass %d", subject, other->pitch,
                  other->voice, low->pitch);
        }
    }
}

/* The register must leave room for the alternatives to the second note. */
static void check_room(const struct Phrase *phrase, const struct Question *question)
{
    int shift = OCTAVE * question->octave;
    if (phrase->line.count != 2 || question->note_count != 2 || is_lifted(question)) return;
    int first = question->notes[0].pitch, second = question->notes[1].pitch;
    int reach = phrase->line.reach;
    CHECK(distance(first, second) <= reach, "subject %d: wrong reach %d", subject, reach);
    if (first - reach >= LOWEST_KEY + shift && first + reach <= HIGHEST_KEY + shift) return;
    int far = second > first ? first + OCTAVE : first - OCTAVE;
    CHECK(far >= LOWEST_KEY + shift && far <= HIGHEST_KEY + shift,
          "subject %d: %d tells how far %d is", subject, first, second);
}

/* The same key is not struck twice at once, and nothing sounds for no time. */
static void check_sounds(const struct Question *question)
{
    for (int i = 0; i < question->sound_count; i++) {
        const struct Sound *sound = &question->sounds[i];
        CHECK(sound->length, "subject %d: a sound without length", subject);
        for (int j = 0; j < i; j++) {
            const struct Sound *other = &question->sounds[j];
            CHECK(sound->voice != other->voice || sound->at != other->at ||
                      sound->pitch != other->pitch,
                  "subject %d: voice %d has %d twice", subject, sound->voice, sound->pitch);
        }
    }
}

static void check_balance(const struct Question *quiet, const struct Question *busy)
{
    CHECK(quiet->task == busy->task && quiet->voice == busy->voice,
          "subject %d: introduction asks for another part", subject);
    for (int i = 0; i < VOICES; i++) {
        int front = i == quiet->voice || quiet->task == PLAY_HOME;
        int level = busy->band.instruments[i].level;
        if (!front) level = quiet->task == PLAY_BASS ? level / 2 : level * 7 / 10;
        CHECK(quiet->band.instruments[i].level == level,
              "subject %d: wrong introductory level in voice %d", subject, i);
    }
}

/* At first the part is alone with a quiet backing. Later a second line competes, unless a
 * second part or another melody does. */
static void check_second_line(const struct Phrase *phrase, uint32_t seed)
{
    struct Question quiet = sound(phrase, seed, 0, 0, 0), busy = sound(phrase, seed, 0, 1, 0);
    check_balance(&quiet, &busy);
    int is_above = subjects[subject].traits & LINE_ABOVE;
    int competes = has_two_parts(&phrase->format) || phrase->lead.count;
    CHECK(!count_sounds(&quiet, SECOND) == !is_above, "subject %d: a wrong second line", subject);
    CHECK(!count_sounds(&busy, SECOND) == (!is_above && competes),
          "subject %d: a wrong second line in the last questions", subject);
}

static int belongs_to(const struct Phrase *phrase, const struct Question *question, int note,
                      int first, int cell)
{
    if (note >= question->note_count) return 0;
    if (phrase->line.count && question->task == PLAY_BASS) return phrase->line.cells[note] == cell;
    int is_link = phrase->harmony.cells[cell].link != NONE && question->notes[note - 1].at ==
                  question->notes[first].at && question->notes[note].match != TOGETHER;
    return question->notes[note].match == TOGETHER || is_link;
}

/* The chord that sounds at this time. Each one has notes to play or a dash. */
static const struct Cell *chord_at(const struct Phrase *phrase, const struct Question *question,
                                   int at)
{
    const struct Cell *cells = phrase->harmony.cells;
    int cell = 0;
    for (int i = 0, note = 0, rest = 0; i < phrase->harmony.count; i++) {
        int first = note;
        int begin = cells[i].is_asked ? question->notes[note].at : question->rests[rest++].at;
        if (begin <= at) cell = i;
        if (cells[i].is_asked) note++;
        while (cells[i].is_asked && belongs_to(phrase, question, note, first, i)) note++;
    }
    return &cells[cell];
}

/* The upper line has only notes that all rivals of a chord to play have. Above a bass to play it
 * keeps to the chord. */
static void check_secrets(const struct Phrase *phrase, uint32_t seed)
{
    struct Question question = sound(phrase, seed, 0, 1, has_two_parts(&phrase->format));
    if (question.task != PLAY_BASS && question.task != PLAY_CHORDS) return;
    for (int i = 0; i < question.sound_count; i++) {
        const struct Sound *high = &question.sounds[i];
        if (high->voice != SECOND) continue;
        const struct Cell *cell = chord_at(phrase, &question, high->at);
        int is_secret = question.task == PLAY_CHORDS && cell->is_asked;
        CHECK(has_tone(is_secret ? cell->common : cell->chord.upper, high->pitch),
              "subject %d: the second line gives a note away or leaves its chord", subject);
    }
}

/* The chords of the subject that have come so far. */
static struct Cell met[2 * SEEDS * MAX_CELLS];
static int met_count, rival_count;

static int could_replace(const struct Cell *one, const struct Cell *other)
{
    return one->chord.bass == other->chord.bass && one->top == other->top &&
           one->common == other->common && one->possible == other->possible;
}

/* The lowest or the highest note that is struck in the chords at this time. */
static int outer_note(const struct Question *question, int at, int is_top)
{
    int outer = is_top ? 0 : HIGHEST;
    for (int i = 0; i < question->sound_count; i++) {
        const struct Sound *sound = &question->sounds[i];
        if (sound->voice != CHORDS || sound->at != at) continue;
        if (is_top == (sound->pitch > outer)) outer = sound->pitch;
    }
    return outer;
}

/* Everything but the chords themselves. */
static int has_same_company(const struct Question *a, const struct Question *b)
{
    int i = 0, j = 0;
    for (;; i++, j++) {
        while (i < a->sound_count && a->sounds[i].voice == CHORDS) i++;
        while (j < b->sound_count && b->sounds[j].voice == CHORDS) j++;
        if (i == a->sound_count || j == b->sound_count) break;
        if (memcmp(&a->sounds[i], &b->sounds[j], sizeof a->sounds[i])) return 0;
    }
    return i == a->sound_count && j == b->sound_count;
}

/* If a rival takes the place of a chord, the lowest and the highest notes and all other voices
 * stay, so nothing tells which one it is. */
static void check_rivals(const struct Phrase *phrase, uint32_t seed)
{
    if (phrase->format.width < 3) return; /* Of two notes the upper one is the answer. */
    int shift = seed % OCTAVE, part = has_two_parts(&phrase->format);
    struct Question question = sound(phrase, seed, shift, 0, part);
    for (int cell = 0; cell < phrase->harmony.count; cell++) {
        const struct Cell *chord = &phrase->harmony.cells[cell];
        if (!chord->is_asked) continue;
        for (int i = 0; i < met_count; i++) {
            if (!could_replace(chord, &met[i])) continue;
            struct Phrase other = *phrase;
            other.harmony.cells[cell].chord = met[i].chord;
            struct Question rival = sound(&other, seed, shift, 0, part);
            struct Question busy = sound(phrase, seed, shift, 1, part);
            struct Question busy_rival = sound(&other, seed, shift, 1, part);
            CHECK(has_same_company(&question, &rival) && has_same_company(&busy, &busy_rival),
                  "subject %d: another voice moves for another chord", subject);
            for (int j = 0; j < question.note_count; j++)
                for (int is_top = 0; is_top < 2; is_top++) {
                    int at = question.notes[j].at, outer = outer_note(&question, at, is_top);
                    CHECK(outer == outer_note(&rival, at, is_top),
                          "subject %d: %d moves for another chord", subject, outer);
                }
            rival_count += tones_of(&chord->chord) != tones_of(&met[i].chord);
        }
        met[met_count++] = *chord;
    }
}

/* A raised ninth would blur right below the third. */
static void check_third(const struct Chord *chord, const struct Note *notes, int count, int shift)
{
    if (pitch_class(chord->third - chord->root) != MAJOR_THIRD) return;
    for (int i = 0; i < count; i++)
        for (int j = 0; j < count; j++)
            CHECK(pitch_class(notes[i].pitch - shift) != chord->third ||
                      notes[i].pitch - notes[j].pitch != 1,
                  "subject %d: %d rubs against the third", subject, notes[j].pitch);
}

/* No bass of a progression rises into its chords. Two notes alone and a chord that begins with
 * its third lie right above their own bass. */
static void check_floor(const struct Cell *cell, const struct Note *notes, int count, int highest)
{
    int is_low = count == 2 || may_rub_against_third(cell);
    int bass = is_low ? notes[0].pitch : highest;
    for (int i = 1; i < count; i++)
        CHECK(notes[i].pitch > bass, "subject %d: %d lies below the bass %d", subject,
              notes[i].pitch, bass);
}

static int highest_bass(const struct Question *question)
{
    int highest = 0;
    for (int i = 0; i < question->note_count; i++) {
        const struct Note *note = &question->notes[i];
        if (note->match != TOGETHER && note->pitch > highest) highest = note->pitch;
    }
    return highest;
}

static void check_chords_to_play(const struct Phrase *phrase, uint32_t seed)
{
    int shift = seed % OCTAVE;
    if (!phrase->format.chords) return;
    struct Question question = sound(phrase, seed, shift, 0, has_two_parts(&phrase->format));
    for (int cell = 0, i = 0; i < question.note_count; cell++) {
        const struct Cell *chord = &phrase->harmony.cells[cell];
        if (!chord->is_asked) continue;
        int first = i++;
        while (i < question.note_count && question.notes[i].match == TOGETHER) i++;
        check_floor(chord, &question.notes[first], i - first, highest_bass(&question));
        check_third(&chord->chord, &question.notes[first], i - first, shift);
        i += chord->link != NONE;
    }
}

/* Close notes blur in the lowest octave, so the bass is alone there. */
static void check_low_chords(const struct Phrase *phrase, uint32_t seed)
{
    struct Question question =
        sound(phrase, seed, seed % OCTAVE, 0, has_two_parts(&phrase->format));
    for (int i = 0; i < question.sound_count; i++)
        for (int j = 0; j < question.sound_count; j++) {
            const struct Sound *a = &question.sounds[i], *b = &question.sounds[j];
            int is_low = a->at == b->at && a->pitch < b->pitch && b->pitch < LOWEST_KEY;
            CHECK(!is_low || b->voice != CHORDS, "subject %d has a chord with %d above %d",
                  subject, b->pitch, a->pitch);
        }
}

/* The notes of the bass in the order of time, below chords to play as well. */
static int list_basses(const struct Question *question, int *basses)
{
    enum { END = 8 * TICKS_PER_BEAT * MAX_CELLS };
    int count = 0;
    for (int at = 0; at < END; at++) {
        int lowest = HIGHEST;
        for (int i = 0; i < question->sound_count; i++) {
            const struct Sound *sound = &question->sounds[i];
            if (is_bass(question, sound) && sound->at == at) lowest = sound->pitch;
        }
        if (lowest < HIGHEST) basses[count++] = lowest;
    }
    return count;
}

/* A bass that goes on by steps does not break off into another octave, also below the chords to
 * play. In every key it goes up and down alike. */
static void check_passing_bass(const struct Phrase *phrase, uint32_t seed)
{
    if (subject != WALKING_BASS_LINES) return;
    struct Question question = sound(phrase, seed, seed % OCTAVE, 0, 0);
    int basses[2 * MAX_CELLS], count = list_basses(&question, basses), passing = 0;
    for (int i = 2; i < count; i++) {
        int in = basses[i - 1] - basses[i - 2], out = basses[i] - basses[i - 1];
        passing += in * out > 0 && in >= -2 && in <= 2 && out >= -2 && out <= 2;
    }
    CHECK(passing, "the bass of a walking line passes nowhere from chord to chord");
}

static void check_steps_of_bass(const struct Phrase *phrase, uint32_t seed)
{
    enum { FEW = 4 };
    const struct Format *format = &phrase->format;
    int basses[2 * MAX_CELLS], others[2 * MAX_CELLS], shift = seed % OCTAVE;
    int is_melody = format->bass && !format->melody && phrase->line.count;
    if (is_melody || (!format->bass && format->chords * format->width < 3)) return;
    struct Question question = sound(phrase, seed, shift, 0, 0);
    struct Question other = sound(phrase, seed, (shift + 5) % OCTAVE, 0, 0);
    int count = list_basses(&question, basses);
    CHECK(count == list_basses(&other, others), "subject %d: a bass is missing", subject);
    for (int i = 1; i < count; i++) {
        int move = basses[i] - basses[i - 1], size = move < 0 ? -move : move;
        CHECK(count > FEW || (size != OCTAVE - 1 && size != OCTAVE - 2),
              "subject %d: the bass leaps by %d instead of a step", subject, move);
        CHECK(move == others[i] - others[i - 1], "subject %d: the key turns the bass around",
              subject);
    }
}

/* Rhythm and instruments know nothing about the key, and in every key a line goes up and down
 * alike. */
static void check_rhythm(const struct Phrase *phrase, uint32_t seed)
{
    struct Question one = sound(phrase, seed, 0, 0, 0), other = sound(phrase, seed, 5, 0, 0);
    CHECK(one.note_count == other.note_count, "subject %d: the key changes the answer", subject);
    CHECK(!memcmp(&one.band, &other.band, sizeof one.band), "subject %d: the key changes the band",
          subject);
    if (one.task == PLAY_CHORDS) return;
    for (int i = 0; i < one.note_count && i < other.note_count; i++)
        CHECK(one.notes[i].at == other.notes[i].at && one.notes[i].length == other.notes[i].length,
              "subject %d: the key changes the rhythm", subject);
    for (int i = 1; i < one.note_count && i < other.note_count; i++)
        CHECK(one.notes[i].pitch - one.notes[i - 1].pitch ==
                  other.notes[i].pitch - other.notes[i - 1].pitch,
              "subject %d: the key turns a line around", subject);
}

static int level(const struct Question *question, int voice)
{
    return question->band.instruments[voice].level;
}

/* Both parts of a phrase are asked with the same music. The one that is asked for stands out by
 * at least four decibels. */
static void check_two_parts(const struct Phrase *phrase, uint32_t seed)
{
    if (!has_two_parts(&phrase->format)) return;
    struct Question first = sound(phrase, seed, 0, 1, 0), second = sound(phrase, seed, 0, 1, 1);
    CHECK(first.task != second.task, "subject %d asks for the same part twice", subject);
    CHECK(first.sound_count == second.sound_count &&
              !memcmp(first.sounds, second.sounds, first.sound_count * sizeof *first.sounds),
          "subject %d: the second part has other music", subject);
    int voices[] = {first.voice, second.voice};
    for (int i = 0; i < 2; i++) {
        int ahead = level(i ? &second : &first, voices[i]);
        int behind = level(i ? &first : &second, voices[i]);
        CHECK(ahead * 10 >= behind * 16, "subject %d: voice %d has level %d, then %d", subject,
              voices[i], ahead, behind);
    }
}

/* Instruments and registers change from question to question. */
static void check_variety(void)
{
    if (read_format(subjects[subject].format).asks_home) return;
    int programs = 0;
    unsigned seen_programs[4] = {0}, seen_octaves = 0;
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        struct Phrase phrase = draw(seed, subjects[subject].modes == MINOR_KEYS);
        /* A transposition can move the whole line to another octave.
         * Vary it independently of the seed that chose the first note. */
        for (int shift = 0; shift < OCTAVE; shift++) {
            struct Question question = sound(&phrase, seed, shift, 0, 0);
            int program = question.band.instruments[question.voice].program;
            seen_programs[program / 32] |= 1U << program % 32;
            seen_octaves |= 1U << question.notes[0].pitch / OCTAVE;
            check_room(&phrase, &question);
        }
    }
    for (int i = 0; i < 4; i++) programs += __builtin_popcount(seen_programs[i]);
    int octaves = __builtin_popcount(seen_octaves);
    CHECK(programs > 2, "subject %d has %d instruments", subject, programs);
    CHECK(octaves > 1, "subject %d stays in %d octave", subject, octaves);
}

static void check_subject(void)
{
    met_count = 0;
    for (int is_minor = 0; is_minor < 2; is_minor++)
        for (uint32_t seed = 1; seed <= SEEDS; seed++) {
            if (!(subjects[subject].modes & (is_minor ? MINOR_KEYS : MAJOR_KEYS))) continue;
            struct Phrase phrase = draw(seed, is_minor);
            for (int part = 0; part <= has_two_parts(&phrase.format); part++) {
                struct Question quiet = sound(&phrase, seed, seed % OCTAVE, 0, part);
                check_notes(&quiet);
                check_listening_bass(&phrase, &quiet, seed % OCTAVE);
                check_cadence(&phrase, &quiet);
                struct Question question = sound(&phrase, seed, seed % OCTAVE, 1, part);
                check_balance(&quiet, &question);
                check_notes(&question);
                check_listening_bass(&phrase, &question, seed % OCTAVE);
                check_cadence(&phrase, &question);
                check_registers(&question);
                check_room(&phrase, &question);
                check_sounds(&question);
            }
            check_second_line(&phrase, seed);
            check_secrets(&phrase, seed);
            check_rivals(&phrase, seed);
            check_chords_to_play(&phrase, seed);
            check_steps_of_bass(&phrase, seed);
            check_passing_bass(&phrase, seed);
            check_low_chords(&phrase, seed);
            check_rhythm(&phrase, seed);
            check_two_parts(&phrase, seed);
        }
    check_variety();
}

int main(void)
{
    for (subject = 1; subject < SUBJECTS; subject++) check_subject();
    CHECK(rival_count > 1000, "only %d chords meet a rival", rival_count);
    return report("arranger");
}
