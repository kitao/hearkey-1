/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Practices every lesson on the board, with and without mistakes, and watches the hearts,
 * the dots, the lamps, the sound and the words.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "groups.h"
#include "hearkey/composer.h"
#include "hearkey/cues.h"
#include "learner.h"
#include "rules.h"

enum { LOOK = 10, MOST_LOOKS = 9000, NEVER = -1, MOST_ROUNDS = 100, PIANO_PROGRAM = 0 };

static int lesson;

static int is_song(void)
{
    return lessons[lesson].kind == SONG;
}

/* Where the music begins among the tones that have sounded. The chords of the lead-in have a
 * track of their own, and its tonic comes before. */
static const struct Tone *find_music(const struct Question *question)
{
    int count = 0;
    for (int i = board.tone_count - 1; i >= 0; i--) {
        count += board.tones[i].track < VOICES;
        if (count == question->sound_count) return &board.tones[i];
    }
    CHECK(0, "lesson %d: %d notes instead of %d", lesson, count, question->sound_count);
    return NULL;
}

static int is_near(int time, int expected)
{
    enum { TOLERANCE = 10 };
    return time >= expected - TOLERANCE && time <= expected + TOLERANCE;
}

/* The music has sounded as it is written, each voice with its own sound. The learner's keys
 * have the piano. */
static void check_music(const struct Question *question)
{
    enum { MINUTE = 60000, SHORTEST = 80, GAP = 30 };
    int tick = MINUTE / question->beats / TICKS_PER_BEAT;
    const struct Tone *first = find_music(question), *end = &board.tones[board.tone_count];
    CHECK(board.programs[KEYBOARD_TRACK] == PIANO_PROGRAM,
          "lesson %d: the keyboard has another sound", lesson);
    if (!first) return;
    uint32_t beginning = first->start;
    for (int i = 0; i < question->sound_count; i++) {
        const struct Sound *sound = &question->sounds[i];
        const struct Instrument *instrument = &question->band.instruments[sound->voice];
        int pitch = sound->pitch + OCTAVE * instrument->octave, is_heard = 0;
        int length = sound->length * tick - GAP;
        int delayed = question->solo_attack && !sound->at && sound->voice != question->voice;
        int start = sound->at * tick + (delayed ? SHORTEST : 0);
        int stop = sound->at * tick + (length > SHORTEST ? length : SHORTEST);
        for (const struct Tone *tone = first; tone < end; tone++)
            is_heard += tone->track == sound->voice && tone->pitch == pitch &&
                        is_near(tone->start - beginning, start) &&
                        is_near(tone->end - beginning, stop) &&
                        is_near(tone->end - tone->start, stop - start);
        CHECK(board.levels[sound->voice] == instrument->level,
              "lesson %d: voice %d has another level", lesson, sound->voice);
        CHECK(board.programs[sound->voice] == instrument->program,
              "lesson %d: voice %d has another sound", lesson, sound->voice);
        CHECK(is_heard == 1, "lesson %d: %d is heard %d times", lesson, pitch, is_heard);
    }
}

/* One ring marks the present question among the dots. */
static void check_dots(int expected)
{
    CHECK(dots() == expected, "lesson %d: %d dots instead of %d", lesson, dots(), expected);
    CHECK(rings() == (dots() < ALL_DOTS), "lesson %d: %d rings", lesson, rings());
    CHECK(dots() + rings() + empty_dots() == ALL_DOTS, "lesson %d: %d dots in all", lesson,
          dots() + rings() + empty_dots());
}

/* A part of a question has its own word, because no dot turns green. */
static int is_confirmed(void)
{
    return find_label("Correct") || find_label("First 6 complete") || find_label("Part ");
}

/* Every right key sounds, leaves a note on the screen and costs nothing. Only the last key of
 * the last part fills a dot and rings the chime. */
static void answer(const struct Question *question, int is_last_part)
{
    int hearts_before = hearts(), dots_before = dots();
    if (question->task == PLAY_CHORDS && question->notes[question->note_count - 1].match != TOGETHER)
        CHECK(find_label("Play each chord") && find_label("Then its 2nd bass"),
              "lesson %d: unclear order of moving bass", lesson);
    board.cue = NO_CUE;
    for (int i = 0; i < question->note_count; i++) {
        int pitch = question->notes[i].pitch;
        CHECK(dots() == dots_before, "lesson %d: a dot in the middle of an answer", lesson);
        CHECK(!board.cue, "lesson %d: cue %d in the middle of an answer", lesson, board.cue);
        strike(pitch);
        CHECK(board.sounding[KEYBOARD_TRACK][pitch], "lesson %d: a silent key", lesson);
        CHECK(hearts() == hearts_before, "lesson %d: a right key cost a heart", lesson);
        let_go(pitch);
    }
    int halfway = dots_before + 1 == CHECKPOINT && has_checkpoint(lesson);
    CHECK(find_label("Your answer") && !find_label("Same instrument"),
          "lesson %d: a new task during confirmation", lesson);
    CHECK(find_label(is_last_part ? (halfway ? "First 6 complete" : "Correct") : "Part "),
          "lesson %d: a right answer is not confirmed", lesson);
    CHECK(board.cue == (is_last_part ? CORRECT_CUE : NO_CUE), "lesson %d: cue %d after a part",
          lesson, board.cue);
    CHECK(!is_last_part || is_same_key(board.cue_key, question->last_key),
          "lesson %d: the chime has another key", lesson);
    check_dots(dots_before + is_last_part);
}

static unsigned lit_classes(void)
{
    unsigned classes = 0;
    for (int key = 0; key < KEYS; key++)
        if (board.lit_keys >> key & 1) classes |= 1U << pitch_class(LOWEST_KEY + key);
    return classes;
}

/* The missed single note sounds alone in its register. In a phrase the piano plays the notes
 * in their order, overlapping only where written, and a home note once more at the end. */
static void check_answer(const struct Question *question, int excerpt)
{
    if (is_single_note(question)) {
        CHECK(!excerpt, "lesson %d: one note called an excerpt", lesson);
        struct Instrument voice = question->band.instruments[question->voice];
        int pitch = question->notes[0].pitch + OCTAVE * voice.octave;
        CHECK(board.tone_count == 1 && board.tones[0].track == question->voice &&
                  board.tones[0].pitch == pitch,
              "lesson %d: wrong or competing voice in the single-note correction", lesson);
        return;
    }
    int count = 0;
    uint32_t end = 0;
    for (int i = 0; i < board.tone_count; i++) {
        const struct Tone *tone = &board.tones[i];
        if (tone->track != GUIDE_TRACK) continue;
        const struct Note *expected = &question->notes[question->task == PLAY_HOME ? 0 : count];
        CHECK(tone->pitch == expected->pitch, "lesson %d: %d is note %d of the answer", lesson,
              tone->pitch, count);
        int is_held = count < question->note_count && count &&
                      expected->at < expected[-1].at + expected[-1].length;
        CHECK(is_held || tone->start >= end,
              "lesson %d: note %d of the answer begins too early", lesson, count);
        if (tone->end > end) end = tone->end;
        count++;
    }
    int is_home = question->task == PLAY_HOME;
    int expected = is_home;
    for (int i = 0; i < question->note_count; i++)
        expected += is_home || question->notes[i].at < question->notes[0].until;
    CHECK(excerpt == (count < question->note_count),
          "lesson %d: heading disagrees with %d attacks for %d notes", lesson, count,
          question->note_count);
    CHECK(count == expected, "lesson %d: %d notes in the answer", lesson,
          count);
}

/* The correction shows the complete answer and plays the passage around the missed note.
 * Keys that are struck meanwhile cost nothing. */
static void watch_answer(const struct Question *question, uint32_t mistake)
{
    int hearts_before = hearts(), dots_before = dots(), named = 0;
    CHECK(!!find_label("Adds 1 question") == !!hearts_before, "wrong retry notice in %d", lesson);
    play_wrong_key(question);
    forget_sounds();
    int excerpt = !!find_label("Hear an excerpt");
    const char *heading = excerpt ? "Hear an excerpt" : "Hear the answer";
    for (int looks = 0; looks < MOST_LOOKS && find_label(heading); looks++) {
        int classes[MAX_NOTES], count = read_names(question, classes);
        unsigned named_classes = 0;
        for (int i = 0; i < count && i < question->note_count; i++) {
            named_classes |= 1U << classes[i];
            CHECK(classes[i] == pitch_class(question->notes[i].pitch),
                  "lesson %d: note %d has the name of another", lesson, i);
        }
        CHECK(!lit_classes() || board.now - mistake >= AFTER_WRONG_KEY,
              "lesson %d: the answer covers the buzzer", lesson);
        CHECK(!count || count == question->note_count, "lesson %d: partial correction", lesson);
        if (count == 1 && (question->task == PLAY_MELODY || question->task == PLAY_BASS))
            CHECK(find_label("Any octave works"), "lesson %d: no octave hint", lesson);
        for (int i = 0; i < count; i++) {
            int pitch = question->notes[i].pitch;
            int track = GUIDE_TRACK;
            if (is_single_note(question)) {
                track = question->voice;
                pitch += OCTAVE * question->band.instruments[track].octave;
            }
            CHECK(!board.sounding[track][pitch] || (lit_classes() >> classes[i] & 1),
                  "lesson %d: sounding note %d is dark", lesson, i);
        }
        CHECK(!(lit_classes() & ~named_classes), "lesson %d: a lamp without a name", lesson);
        CHECK(marked_name() == (count ? 0 : -1), "lesson %d: the mistake is not marked", lesson);
        CHECK(hearts() == hearts_before, "lesson %d: the answer cost a heart", lesson);
        CHECK(dots() == dots_before, "lesson %d: a missed question filled a dot", lesson);
        named = count;
        check_screen();
        board_run(LOOK);
    }
    CHECK(board.now - mistake <= 10100, "lesson %d: correction took %u ms", lesson,
          board.now - mistake);
    CHECK(named == question->note_count, "lesson %d: %d names", lesson, named);
    check_answer(question, excerpt);
}

static int has_warning(void)
{
    int count = 0;
    for (int i = 0; i < canvas_label_count(); i++) count += canvas_labels()[i].color == CAUTION;
    return count == 1;
}

/* The heart goes with the wrong key and with nothing else. */
static void miss(const struct Question *question)
{
    int hearts_before = hearts();
    uint32_t mistake = board.now;
    play_wrong_key(question);
    CHECK(has_warning(), "lesson %d: a wrong key goes unnoticed", lesson);
    CHECK(board.cue == WRONG_CUE, "lesson %d: cue %d after a wrong key", lesson, board.cue);
    CHECK(hearts() == hearts_before - 1, "lesson %d: %d hearts after %d", lesson, hearts(),
          hearts_before);
    CHECK(find_label("Hear the answer") || find_label("Hear an excerpt"),
          "lesson %d: the answer does not follow", lesson);
    watch_answer(question, mistake);
}

/* A blank turns into a note in the moment when the example plays what belongs there. */
static void check_new_blanks(unsigned blanks)
{
    struct Question question = question_due();
    const struct Instrument *instrument = &question.band.instruments[question.voice];
    for (int i = 0; i < question.note_count; i++) {
        int pitch = question.notes[i].pitch + OCTAVE * instrument->octave;
        CHECK(!(blanks >> i & 1) || board.sounding[question.voice][pitch],
              "lesson %d: blank %d is lit in silence", lesson, i);
    }
}

/* Every note to play has shown its blank, and every chord to hear its dash. The home note is not
 * in the music. */
static void check_blanks(const struct Question *question, unsigned blanks, unsigned rests)
{
    int one = question->note_count == 1 &&
              (question->task == PLAY_MELODY || question->task == PLAY_BASS);
    CHECK(!!find_label("Same instrument") == one, "lesson %d: wrong instrument hint", lesson);
    unsigned all = (1U << question->note_count) - 1;
    CHECK(blanks == (question->task == PLAY_HOME ? 0 : all), "lesson %d: the blanks %x are lit",
          lesson, blanks);
    CHECK(rests == (1U << question->rest_count) - 1, "lesson %d: the dashes %x are lit", lesson,
          rests);
    if (question->task == PLAY_BASS) {
        int attacks = 0;
        for (int i = 0; i < question->sound_count; i++)
            attacks += question->sounds[i].voice == BASS;
        CHECK(attacks == question->note_count, "lesson %d: %d bass attacks for %d keys", lesson,
              attacks, question->note_count);
    }
}

/* Look on until it is the learner's turn or the lesson is over. Returns whether another key was
 * announced. */
static int look_on(void)
{
    int is_announced = 0;
    unsigned blanks = 0, rests = 0, before = 0;
    for (int looks = 0; looks < MOST_LOOKS; looks++) {
        is_announced |= find_label("New key: ") != NULL;
        if (has_passed()) return is_announced;
        if (is_turn()) {
            struct Question question = question_due();
            check_blanks(&question, blanks, rests);
            return is_announced;
        }
        unsigned lit = find_label("Answer anytime") ? lit_blanks() : 0;
        if (lit & ~before) check_new_blanks(lit & ~before);
        blanks |= before = lit;
        rests |= lit_rests();
        board_run(LOOK);
    }
    CHECK(0, "lesson %d does not go on", lesson);
    return is_announced;
}

/* The key is announced when it is not the one that the music has come to. The phrases of a song
 * follow each other without a word, unless one was missed, and so do the parts of a question. */
static int is_announcement_due(const struct Question *question, struct Key last_key, int was_right)
{
    if (!last_key.tonic || question->hides_home || (is_song() && was_right)) return 0;
    if (question->is_second_part) return 0;
    return !is_same_key(question->key, last_key);
}

static void check_result(int wrong_keys)
{
    CHECK(has_passed(), "lesson %d is not complete", lesson);
    struct Progress saved = remembered();
    CHECK(is_finished_lesson(&saved, lesson) && is_perfect_lesson(&saved, lesson) == !wrong_keys,
          "lesson %d: wrong saved credit after %d misses", lesson, wrong_keys);
    CHECK(!!find_label("Perfect") == !wrong_keys, "lesson %d: perfect with %d wrong keys",
          lesson, wrong_keys);
    CHECK(board.cue == COMPLETE_CUE, "lesson %d ends with cue %d", lesson, board.cue);
    CHECK(!sounding_notes(), "lesson %d sounds after its end", lesson);
    CHECK(!dots() && hearts() == FULL_HEARTS - wrong_keys, "redundant or wrong result");
    check_screen();
}

static int is_last_part(void)
{
    struct Attempt attempt = remembered().attempt;
    return attempt.round + 1 == rounds_due(&attempt);
}

/* The rounds with the given numbers are missed. */
static void practice(int first_miss, int second_miss)
{
    int wrong_keys = 0, round = 0, was_right = 0;
    struct Key last_key = {0};
    begin_lesson(lesson);
    forget_sounds();
    for (; round < MOST_ROUNDS; round++) {
        int is_announced = look_on();
        if (!is_turn()) break;
        struct Question question = question_due();
        int goes_wrong = round == first_miss || round == second_miss;
        CHECK(is_announced == is_announcement_due(&question, last_key, was_right),
              "lesson %d: a wrong word about the key", lesson);
        CHECK(hearts() == FULL_HEARTS - wrong_keys, "lesson %d: %d hearts", lesson, hearts());
        char count[32];
        snprintf(count, sizeof count, "Q%d/%d", dots() + wrong_keys + 1, ALL_DOTS + wrong_keys);
        CHECK(find_label(count), "lesson %d: expected %s", lesson, count);
        CHECK(!sounding_notes(), "lesson %d: %d notes go on", lesson, sounding_notes());
        check_screen();
        check_music(&question);
        forget_sounds();
        if (goes_wrong) miss(&question);
        else answer(&question, is_last_part());
        last_key = question.last_key;
        was_right = !goes_wrong;
        wrong_keys += goes_wrong;
    }
    CHECK(wrong_keys == (first_miss >= 0) + (second_miss >= 0), "lesson %d: %d misses", lesson,
          wrong_keys);
    check_result(wrong_keys);
    save_for_return(lesson, wrong_keys ? "mixed" : "perfect");
}

/* Someone who knows every answer at once does not wait for the end of an example. */
static void hurry(void)
{
    begin_lesson(lesson);
    for (int round = 0; round < MOST_ROUNDS && !has_passed(); round++) {
        struct Question question = await_music();
        play_answer(&question);
        CHECK(is_confirmed(), "lesson %d: an early answer is not accepted", lesson);
        await_end_of(find_label("Part ") ? "Part " : find_label("Correct") ? "Correct" : "First 6 complete");
    }
    CHECK(find_label("Perfect"), "lesson %d: early answers are not perfect", lesson);
}

/* The third miss ends the lesson, and another try brings new questions. */
static void fail(void)
{
    begin_lesson(lesson);
    uint32_t seed = remembered().attempt.seed;
    for (int misses = 0; misses < FULL_HEARTS; misses++) {
        struct Question question = await_turn();
        miss(&question);
    }
    CHECK(find_label("Lesson failed"), "lesson %d goes on without a heart", lesson);
    CHECK(board.cue == FAILED_CUE, "lesson %d fails with cue %d", lesson, board.cue);
    CHECK(!sounding_notes(), "lesson %d sounds after its end", lesson);
    check_screen();
    save_for_return(lesson, "failed");
    board_run(UNREAD);
    press_button(PLAY);
    await_turn();
    CHECK(hearts() == FULL_HEARTS, "lesson %d begins again with %d hearts", lesson, hearts());
    check_dots(0);
    CHECK(remembered().attempt.seed != seed, "lesson %d asks the same questions", lesson);
    answer_next();
    miss_next();
    complete_lesson();
    check_result(1);
    save_for_return(lesson, "retried");
}

/* The list and a power failure lead back to the same question, and the hearts stay lost. */
static void leave(void)
{
    begin_lesson(lesson);
    struct Question question = await_turn();
    miss(&question);
    question = await_turn();
    press_button(HOME);
    save_for_return(lesson, "paused");
    board_start(0);
    press_button(PLAY);
    struct Question resumed = await_turn();
    CHECK(!memcmp(&question, &resumed, sizeof question), "lesson %d asks something else", lesson);
    CHECK(hearts() == FULL_HEARTS - 1, "lesson %d gives a heart back", lesson);
    play_answer(&resumed);
    CHECK(is_confirmed(), "lesson %d: the answer after a pause is wrong", lesson);
}

static void go_through_lesson(void)
{
    practice(NEVER, NEVER);
    practice(0, 2 + lesson % 5);
    hurry();
    fail();
    leave();
}

/* Keep each learner's clock running between lessons. It affects the seed. */
static void practise(int learner, int learners)
{
    for (lesson = 1 + learner; lesson <= LESSONS; lesson += learners) go_through_lesson();
}

int main(void)
{
    return run_groups("practice", 8, practise);
}
