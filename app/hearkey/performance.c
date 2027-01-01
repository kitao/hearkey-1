/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "performance.h"

#include "lesson.h"
#include "player.h"
#include "sound.h"

/* Milliseconds. */
enum {
    SLOW_BEAT = 750,     /* Leaves time to take the key in. */
    BEAT = 480,
    REFERENCE_LENGTH = 700,
    REFERENCE_SLOT = 900,
    RELEASE = 30,        /* Separates repeated notes. */
    SHORTEST_NOTE = 80,
    SPREAD = 260         /* From one note of a chord to the next in the answer. */
};

/* When the reference, the question and its music begin. */
static enum LeadIn lead_in;
static int reference_start, question_start, music_start;
static int last_reference; /* Its pitch. */

/* When the notes to play sound, and the chords that are only heard. */
static struct Stroke {
    int start, end;
} strokes[MAX_NOTES], rests[MAX_RESTS];
static int stroke_count, is_answer;

static int tick_length(const struct Question *question)
{
    return 60000 / question->beats / TICKS_PER_BEAT;
}

static int release_time(int start, int length)
{
    int sounding = length - RELEASE;
    return start + (sounding > SHORTEST_NOTE ? sounding : SHORTEST_NOTE);
}

/* A triad in the octave around the tonic over its root in the bass. */
static void play_chord(int tonic, int root, enum Interval third, int start, int end)
{
    enum { TONES = 4 };
    int lowest = tonic - PERFECT_FOURTH, bass = within_octave(root, lowest) - OCTAVE;
    int tones[TONES] = {bass, bass + OCTAVE, within_octave(root + third, lowest),
                        within_octave(root + PERFECT_FIFTH, lowest)};
    for (int i = 0; i < TONES; i++) player_add(GUIDE_TRACK, tones[i], start, end);
}

/* I–V–I. The dominant has its major third in both modes. */
static int introduce_key(struct Key key, int beat, int at)
{
    int staccato = beat * 4 / 5, tonic = key.tonic, dominant = tonic + PERFECT_FIFTH;
    play_chord(tonic, tonic, key_third(key), at, at + staccato);
    play_chord(tonic, dominant, MAJOR_THIRD, at + beat, at + beat + staccato);
    int last = SHORT_COURSE ? beat / 2 : staccato;
    play_chord(tonic, tonic, key_third(key), at + 2 * beat, at + 3 * beat + last);
    return at + 4 * beat;
}

static int play_reference(const struct Question *question, int at)
{
    player_add(question->voice, reference_pitch(question), at, at + REFERENCE_LENGTH);
    return at + REFERENCE_SLOT;
}

/* Returns when the music can begin. A reference that is known already is there at once. */
static int lead_in_to(const struct Question *question, int at)
{
    int is_same = lead_in == REFERENCE && reference_pitch(question) == last_reference;
    last_reference = reference_pitch(question);
    reference_start = 0;
    if (lead_in == NO_LEAD_IN) return at;
    if (lead_in == KEY_AND_REFERENCE || lead_in == NEW_CHORDS)
        at = introduce_key(question->key, BEAT, at);
    if (lead_in == SLOW_KEY_AND_REFERENCE || lead_in == SLOW_CHORDS)
        at = introduce_key(question->key, SLOW_BEAT, at);
    if (!is_same) reference_start = at;
    return SHORT_COURSE ? at : play_reference(question, at);
}

static void play_sound(const struct Question *question, const struct Sound *sound)
{
    int tick = tick_length(question), start = music_start + sound->at * tick;
    int end = release_time(start, sound->length * tick);
    if (question->solo_attack && sound->voice != question->voice && !sound->at)
        start += SHORTEST_NOTE;
    player_add(sound->voice, sound->pitch, start, end);
}

static void begin(const struct Question *question, enum LeadIn before_music, int before,
                  uint32_t now)
{
    player_start(now);
    sound_set_band(&question->band);
    if (SHORT_COURSE) {
        struct Instrument guide = PIANO;
        /* Three chords with four notes each, or the single home note
         * in a correction. The measured chord excess is 8 dB. */
        if (before_music == SLOW_CHORDS || before_music == NEW_CHORDS)
            guide.level = guide.level * 2 / 5;
        sound_set_instrument(GUIDE_TRACK, guide);
    }
    stroke_count = question->note_count;
    lead_in = before_music;
    question_start = music_start = lead_in_to(question, before);
}

enum LeadIn present_lead_in(void)
{
    return has_question_begun() ? NO_LEAD_IN : lead_in;
}

int has_reference_begun(void)
{
    return player_time() >= reference_start;
}

int has_question_begun(void)
{
    return player_time() >= question_start;
}

/* The part to play, also where the backing strikes a chord twice. */
static int is_part_to_play(const struct Question *question, const struct Sound *sound)
{
    if (sound->voice != question->voice) return 0;
    for (int i = 0; i < question->note_count; i++) {
        const struct Note *note = &question->notes[i];
        int is_during = sound->at >= note->at && sound->at < note->at + note->length;
        if (is_during && note->pitch == sound->pitch) return 1;
    }
    return 0;
}

/* The notes that begin together with note i: how many come before it, and how many there
 * are. */
static void find_chord(const struct Question *question, int i, int *before, int *size)
{
    const struct Note *notes = question->notes;
    int first = i, end = i + 1;
    while (first > 0 && notes[first - 1].at == notes[i].at) first--;
    while (end < question->note_count && notes[end].at == notes[i].at) end++;
    *before = i - first;
    *size = end - first;
}

/* The notes of a chord come one after the other if they are spread, and all of them before the
 * next note. */
static struct Stroke time_note(const struct Question *question, int i, int spread, int until)
{
    const struct Note *note = &question->notes[i];
    int before, size, tick = tick_length(question), length = note->length * tick;
    if (note->at + note->length > until) length = (until - note->at) * tick;
    int start = music_start + note->at * tick;
    find_chord(question, i, &before, &size);
    if (spread > length / size) spread = length / size;
    return (struct Stroke){start + before * spread, release_time(start, length)};
}

void perform_example(const struct Question *question, enum LeadIn before_music, int before,
                     uint32_t now)
{
    int tick = tick_length(question);
    begin(question, before_music, before, now);
    for (int i = 0; i < question->sound_count; i++) play_sound(question, &question->sounds[i]);
    for (int i = 0; i < stroke_count; i++) strokes[i] = time_note(question, i, 0, UINT8_MAX);
    for (int i = 0; i < question->rest_count; i++) {
        int start = music_start + question->rests[i].at * tick;
        rests[i] = (struct Stroke){start, release_time(start, question->rests[i].length * tick)};
    }
    is_answer = 0;
}

/* The home note sounds before the music and after it, and is shown from beginning to end. */
static void frame_with_home(const struct Question *question, int end)
{
    const struct Note *home = &question->notes[0];
    int tick = tick_length(question);
    player_add(GUIDE_TRACK, home->pitch, question_start, question_start + REFERENCE_LENGTH);
    music_start += REFERENCE_SLOT;
    /* Land immediately after the excerpt, even if the example carried on. */
    int landing = music_start + (end < home->at ? end : home->at) * tick;
    strokes[0] = (struct Stroke){question_start, release_time(landing, home->length * tick)};
    player_add(GUIDE_TRACK, home->pitch, landing, strokes[0].end);
}

/* Limit a correction to the chords around the mistake. Keep the original note indices so
 * that the lamp and the name still refer to the same note in the uncut phrase. */
static void play_answer(const struct Question *question, int first, int end, int after,
                        int is_correction)
{
    int single = is_single_note(question);
    int isolate = is_correction && question->task != PLAY_HOME && (single || SHORT_COURSE);
    int track = single || isolate ? question->voice : GUIDE_TRACK;
    if (isolate) {
        /* With the accompaniment removed, start on the first requested attack. */
        for (int i = 0; i < stroke_count; i++)
            if (question->notes[i].at >= first) {
                first = question->notes[i].at;
                break;
            }
    }
    music_start -= first * tick_length(question);
    if (question->task == PLAY_HOME) {
        frame_with_home(question, end);
    } else {
        for (int i = 0; i < stroke_count; i++) {
            const struct Note *note = &question->notes[i];
            strokes[i] = (struct Stroke){0};
            if (note->at < first || note->at >= end) continue;
            struct Stroke stroke = time_note(question, i, SPREAD, end);
            player_add(track, note->pitch, stroke.start, stroke.end);
            strokes[i] = stroke;
        }
    }
    /* Let a learner who followed the wrong instrument hear the target on its own. */
    int backing = isolate ? 0 : question->sound_count;
    for (int i = 0; i < backing; i++) {
        struct Sound sound = question->sounds[i];
        if (sound.at < first || sound.at >= end || is_part_to_play(question, &sound)) continue;
        if (sound.at + sound.length > end) sound.length = end - sound.at;
        play_sound(question, &sound);
    }
    is_answer = 1;
    player_rest(after);
}

void perform_answer(const struct Question *question, enum LeadIn before_music, int before,
                    int after, uint32_t now)
{
    begin(question, before_music, before, now);
    play_answer(question, 0, UINT8_MAX, after, 0);
}

void perform_correction(const struct Question *question, int missed, int before, int after,
                        uint32_t now)
{
    begin(question, NO_LEAD_IN, before, now);
    const struct Note *note = &question->notes[missed];
    play_answer(question, note->context, note->until, after, 1);
}

void perform_rest(int length, uint32_t now)
{
    player_start(now);
    player_rest(length);
    lead_in = NO_LEAD_IN;
    stroke_count = is_answer = reference_start = 0;
}

int is_answer_performed(void)
{
    return is_answer && !player_is_done();
}

int notes_begun(void)
{
    int begun = 0;
    while (begun < stroke_count && strokes[begun].start <= player_time()) begun++;
    return begun;
}

static int is_now(struct Stroke stroke)
{
    return stroke.start <= player_time() && player_time() < stroke.end && !player_is_done();
}

int note_sounds(int i)
{
    return i < stroke_count && is_now(strokes[i]);
}

int rest_sounds(int i)
{
    return stroke_count && is_now(rests[i]);
}
