/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Move the trainer clock without waiting or rendering samples. Include demonstrations,
 * introductions, corrections and endings. Count time at the keyboard separately.
 */
#include <stdio.h>
#include <string.h>

#include "board.h"
#include "check.h"
#include "hearkey/player.h"
#include "hearkey/trainer.h"

enum { STEP = 10, PER_KEY = 800, MINUTE = 60000, HOUR = 60 * MINUTE };

static void advance(struct Trainer *trainer)
{
    board.now += STEP;
    trainer_update(trainer, board.now);
}

static void wait_for_answer(struct Trainer *trainer)
{
    uint32_t start = board.now;
    while (trainer->mode != ANSWERING && trainer->mode != RESULT && board.now - start < MINUTE)
        advance(trainer);
    CHECK(board.now - start < MINUTE, "lesson %d stops", trainer->progress.attempt.lesson);
}

static void check_home(const struct Question *q, int lesson)
{
    const struct Note *home = &q->notes[0];
    int tick = MINUTE / q->beats / TICKS_PER_BEAT;
    int expected = 2;
    CHECK(board.tone_count > 2, "lesson %d: no music between the tonic notes", lesson);
    if (board.tone_count <= 2) return;
    uint32_t start = board.tones[1].start;
    for (int i = 0; i < q->sound_count; i++) {
        const struct Sound *sound = &q->sounds[i];
        if (sound->at < home->context || sound->at >= home->until) continue;
        expected++;
        int pitch = sound->pitch + OCTAVE * q->band.instruments[sound->voice].octave;
        uint32_t when = start + (sound->at - home->context) * tick;
        int found = 0;
        for (int j = 1; j < board.tone_count - 1; j++) {
            const struct Tone *tone = &board.tones[j];
            if (tone->track == sound->voice && tone->pitch == pitch && tone->start - when < STEP)
                found++;
        }
        CHECK(found == 1, "lesson %d: lost or doubled cadence note %d", lesson, i);
    }
    const struct Tone *last = &board.tones[board.tone_count - 1];
    CHECK(board.tone_count == expected && board.tones[0].track == GUIDE_TRACK &&
              last->track == GUIDE_TRACK && last->start - start == 4U * TICKS_PER_BEAT * tick,
          "lesson %d: home does not frame four beats", lesson);
}

static void check_excerpts(const struct Question *q, int lesson)
{
    /* At the end of the question the player is idle. Use its own clock to
     * audition each possible correction on the silent board, then restore
     * the course clock before playing the correct answer. */
    uint32_t now = board.now;
    int single = q->note_count == 1 && (q->task == PLAY_MELODY || q->task == PLAY_BASS);
    int track = single ? q->voice : GUIDE_TRACK;
    int shift = single ? OCTAVE * q->band.instruments[q->voice].octave : 0;
    /* Ignore unasked opening chords. A short answer must be heard in full. */
    int first = 0;
    for (int i = 0; i < q->rest_count && q->rests[i].at == first; i++)
        first += q->rests[i].length;
    const struct Note *last = &q->notes[q->note_count - 1];
    int fits = last->at + last->length <= first + CORRECTION_TICKS;
    for (int missed = 0; missed < q->note_count; missed++) {
        int pitch = q->notes[missed].pitch + shift;
        forget_sounds();
        perform_correction(q, missed, 0, 0, board.now);
        int heard = 0;
        while (!player_is_done() && board.now - now < MINUTE) {
            player_advance(board.now);
            player_play();
            int sounding = board.sounding[track][pitch];
            if (note_sounds(missed)) {
                heard += !!sounding;
                /* Home stays lit through the cadence between its two attacks. */
                CHECK(sounding || q->task == PLAY_HOME,
                      "lesson %d: missing sound for note %d", lesson, missed);
            }
            board.now += STEP;
        }
        CHECK(heard && !sounding_notes(), "lesson %d: missing or stuck note %d", lesson, missed);
        int played = 0, attacks = 0;
        for (int i = 0; i < board.tone_count; i++) {
            const struct Tone *tone = &board.tones[i];
            played += tone->track == track && tone->pitch == pitch;
            attacks += tone->track == track;
            CHECK(tone->end > tone->start,
                  "lesson %d: empty stroke in correction %d", lesson, missed);
        }
        if (q->task == PLAY_HOME) {
            CHECK(played == 2, "lesson %d: home sounds %d times", lesson, played);
            check_home(q, lesson);
        }
        if (single)
            CHECK(played == 1 && board.tone_count == 1,
                  "lesson %d: the missed note does not sound alone", lesson);
        if (q->note_count > 1 && fits)
            CHECK(attacks == q->note_count, "lesson %d: only %d of %d notes sounded", lesson,
                  attacks, q->note_count);
        const struct Note *target = &q->notes[missed];
        if (q->task != PLAY_HOME)
            CHECK(target->at + target->length <= target->until,
                  "lesson %d: correction cuts through the missed note %d", lesson, missed);
        board.now = now;
    }
}

/* Play every note in order as soon as the full phrase has sounded. */
/* Check the counts published in the course against the actual responses.
 * Ignore thousands separators in the two numeric columns. */
static void check_counts(FILE *course, const char *task, int parts, int keys)
{
    char expected[80], line[256];
    snprintf(expected, sizeof expected, "| %s | %d | %d |", task, parts, keys);
    while (fgets(line, sizeof line, course)) {
        if (line[0] != '|') continue;
        char *out = line;
        for (char *p = line; *p && *p != '\n' && *p != '\r'; p++)
            if (*p != ',') *out++ = *p;
        *out = 0;
        if (!strcmp(line, expected)) return;
    }
    CHECK(0, "missing from curriculum/course.md: %s", expected);
    rewind(course);
}

static void course(void)
{
    int keys = 0, long_lessons = 0, maximum = 0, longest = 0, parts = 0;
    /* A single dot can require two hearings and several chord members.
     * Count the real response parts and their key presses independently. */
    static const char *const name[] = {
        [PLAY_MELODY] = "Melody", [PLAY_BASS] = "Bass line",
        [PLAY_CHORDS] = "Chords", [PLAY_HOME] = "Tonic"
    };
    int answers[PLAY_HOME + 1] = {0}, strokes[PLAY_HOME + 1] = {0};
    board_start(1);
    struct Trainer trainer;
    trainer_init(&trainer);
    board.now = 0;
    for (int lesson = 1; lesson <= LESSONS; lesson++) {
        int start = board.now, first_key = keys;
        start_lesson(&trainer, lesson, board.now);
        while (trainer.mode != RESULT) {
            wait_for_answer(&trainer);
            if (trainer.mode != ANSWERING) break;
            check_excerpts(&trainer.question, lesson);
            forget_sounds();
            parts++;
            answers[trainer.question.task]++;
            strokes[trainer.question.task] += trainer.question.note_count;
            for (int i = 0; i < trainer.question.note_count; i++) {
                take_key(&trainer, trainer.question.notes[i].pitch, panel_ticks(board.now), board.now);
                keys++;
            }
            CHECK(trainer.mode == CONFIRMING, "lesson %d rejects its answer", lesson);
            if (trainer.mode != CONFIRMING) break;
        }
        CHECK(is_finished(&trainer.progress.attempt), "lesson %d did not finish", lesson);
        int length = board.now - start + PER_KEY * (keys - first_key);
        if (length >= 6 * MINUTE) long_lessons++;
        if (length > maximum) maximum = length, longest = lesson;
    }
    FILE *table = fopen("curriculum/course.md", "r");
    CHECK(table, "cannot read curriculum/course.md");
    for (int task = 0; task <= PLAY_HOME; task++) {
        printf("%s: %d parts, %d keys\n", name[task], answers[task], strokes[task]);
        if (table) check_counts(table, name[task], answers[task], strokes[task]);
    }
    if (table) {
        check_counts(table, "Total", parts, keys);
        fclose(table);
    }
    printf("%d parts, %d keys, %.2f h listening, %.2f h including input, "
           "%d lessons >= 6 min, longest %d (%.2f min)\n",
           parts, keys, (double)board.now / HOUR, (double)(board.now + keys * PER_KEY) / HOUR,
           long_lessons, longest, (double)maximum / MINUTE);
}

static void correction(int lesson, int found)
{
    board_start(1);
    struct Trainer trainer;
    trainer_init(&trainer);
    board.now = 0;
    start_lesson(&trainer, lesson, board.now);
    wait_for_answer(&trainer);
    const struct Question *q = &trainer.question;
    if (found < 0) found = q->note_count - 1;
    for (int i = 0; i < found; i++) take_key(&trainer, q->notes[i].pitch, panel_ticks(board.now), board.now);
    int pitch = q->notes[found].pitch;
    forget_sounds();
    uint32_t start = board.now;
    int wrong = LOWEST_KEY;
    struct Answer copy = trainer.progress.attempt.answer;
    while (judge(&copy, q, wrong, 0) != WRONG_NOTE) {
        copy = trainer.progress.attempt.answer;
        wrong++;
    }
    take_key(&trainer, wrong, panel_ticks(board.now), board.now);
    CHECK(trainer.mode == EXPLAINING, "lesson %d accepts a wrong key", lesson);
    while (trainer.mode == EXPLAINING && board.now - start < MINUTE) {
        advance(&trainer);
        if (trainer.mode != EXPLAINING) break;
        for (int i = 0; i < q->note_count; i++) {
            if (!note_sounds(i)) continue;
            CHECK(board.sounding[GUIDE_TRACK][q->notes[i].pitch],
                  "lesson %d: a key lights in silence", lesson);
        }
    }
    CHECK(board.has_sounded[GUIDE_TRACK][pitch], "lesson %d skips the missed note", lesson);
    for (int i = 0; i < board.tone_count; i++)
        CHECK(board.tones[i].end > board.tones[i].start,
              "lesson %d: a note ends before its attack", lesson);
    while (!is_question_open(&trainer) && board.now - start < MINUTE) advance(&trainer);
    CHECK(board.now - start <= 11000, "lesson %d takes %u ms", lesson, board.now - start);
    if (lesson == 409) printf("409, mistake at %d: %u ms to next question\n", found + 1,
                              board.now - start);
}

int main(void)
{
    for (int found = 2; found <= 3; found++) {
        correction(130, found);
        correction(142, found);
    }
    for (int i = 0; i < 10; i++) correction(409, i);
    correction(444, 0);
    correction(459, 0);
    correction(465, -1);
    course();
    return report("pace");
}
