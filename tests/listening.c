/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Record a short session on the test board without rendering any samples. The browser
 * later plays these same gestures for the sound review. Times are milliseconds from PLAY.
 */
#include <stdio.h>
#include <string.h>
#include "check.h"
#include "learner.h"
#include "rules.h"

static FILE *script;
static uint32_t start;

static void event(const char *label, int value)
{
    fprintf(script, ",[%u,\"%s\",%d]", board.now - start, label, value);
}

static void strike_and_release(int key)
{
    hold_key(key);
    event("down", key);
    board_run(140);
    release_key(key);
    event("up", key);
}

/* A held pitch cannot stand in for a fresh attack on the next blank.
 * The answer prompt can already be visible during the reference. */
static int began_now(int track, int pitch)
{
    for (int i = board.tone_count - 1; i >= 0 && board.tones[i].start == board.now; i--)
        if (board.tones[i].track == track && board.tones[i].pitch == pitch) return 1;
    return 0;
}

/* Follow every panel read while the question sounds. A matching onset alone
 * would miss a note symbol that stays bright after the instrument lets go. */
static void follow_music(const struct Question *q)
{
    enum { STEP = 10, LIMIT = 90000 };
    int lamp = nearest_on_keyboard(reference_pitch(q), 0) - LOWEST_KEY;
    int shift = OCTAVE * q->band.instruments[q->voice].octave;
    unsigned seen = 0;
    static uint16_t lcd[SCREEN_SIZE * SCREEN_SIZE];
    if (SHORT_COURSE) memcpy(lcd, board.pixels, sizeof lcd);
    for (int elapsed = 0; elapsed < LIMIT; elapsed += STEP) {
        unsigned lit = lit_blanks();
        if (SHORT_COURSE) {
            CHECK(!find_label(LIT_KEY) && !memcmp(lcd, board.pixels, sizeof lcd),
                  "changing panel during music at %d ms", elapsed);
        } else CHECK(find_label(LIT_KEY) && board.lit_keys == (1U << lamp),
                     "expected reference key %d at %d ms", lamp, elapsed);
        const struct Label *part = find_label("Part ");
        int paired = SHORT_COURSE && q->parts > 1;
        CHECK(paired ? part && !strcmp(part->text, q->is_second_part ? "Part 2/2" : "Part 1/2") : !part,
              "wrong part at %d ms", elapsed);
        CHECK((SHORT_COURSE ? find_label(BLANK) : find_label("Answer anytime")) && !find_label("Wrong ") && !find_label("Not the lowest")
              && !find_label("Correct") && !find_label("Your answer")
              && !find_label("First 6 complete"), "stale or missing prompt at %d ms", elapsed);
        CHECK(!find_label("Hear the answer") && !find_label("Hear an excerpt") &&
              !find_label("Hear the way home") && !find_label("Any octave works") &&
              !find_label("Adds 1 question"),
              "the previous correction is still visible at %d ms", elapsed);
        for (int i = 0; i < q->note_count; i++) {
            if (!(lit >> i & 1)) continue;
            int pitch = q->notes[i].pitch + shift;
            if (!(seen >> i & 1))
                CHECK(began_now(q->voice, pitch), "missing attack %d at %d ms", i, elapsed);
            CHECK(board.sounding[q->voice][pitch], "silent note %d marked at %d ms", i, elapsed);
        }
        seen |= lit;
        if (is_turn()) {
            CHECK(!lit && !lit_rests() && !sounding_notes(), "music lingers after the question");
            CHECK(seen == (SHORT_COURSE || q->task == PLAY_HOME ? 0 : (1U << q->note_count) - 1),
                  "unexpected note positions %x", seen);
            return;
        }
        board_run(STEP);
    }
    CHECK(0, "question never ends");
}

static struct Question part(int wrong)
{
    struct Question question = await_music();
    event("music", question.band.instruments[question.voice].program);
    follow_music(&question);
    event("end", 0);
    check_screen();
    board_run(380);
    if (wrong) {
        struct Answer answer = {0};
        int key = 0;
        for (; key < KEYS; key++) {
            answer = (struct Answer){0};
            if (judge(&answer, &question, LOWEST_KEY + key, 0) == WRONG_NOTE) break;
        }
        CHECK(key < KEYS, "no wrong note");
        strike_and_release(key);
        CHECK(find_label("Wrong note"), "miss not registered");
        event("wrong", 0);
    } else {
        for (int i = 0; i < question.note_count; i++) {
            if (i) board_run(120);
            strike_and_release(key_to_show(&question, i, 0) - LOWEST_KEY);
        }
        CHECK(SHORT_COURSE ? find_label(NOTE) && find_label(NOTE)->color == ACCENT && !find_label(BLANK)
                           : find_label("Correct") || find_label("First 6 complete") || find_label("Part "),
              "answer not registered");
        int more = SHORT_COURSE ? question.parts > 1 && !question.is_second_part : !!find_label("Part ");
        event(more ? "part" : "right", 0);
    }
    forget_sounds();
    return question;
}

enum Route { OPENING, PASS, FAIL, MISS_TENTH };

static void session(int number, enum Route route)
{
    board.now = 0;
    open_lesson(number);
    start = board.now - 10; /* open_lesson has just released PLAY. */
    fprintf(script, "[[%d,\"lesson\",%u]", number, start);
    int questions = route == OPENING ? 3 : route == FAIL ? FULL_HEARTS : ALL_DOTS;
    if (route == MISS_TENTH) questions++;
    struct Key home = {0};
    for (int i = 0; i < questions; i++) {
        int wrong = route == FAIL || (route == OPENING && i == 1) || (route == MISS_TENTH && i == 9);
        struct Question q;
        do {
            q = part(wrong);
            if (!i && !q.is_second_part) home = q.key;
        } while (SHORT_COURSE ? !wrong && q.parts > 1 && !q.is_second_part : !!find_label("Part "));
        if (i + 1 == questions && lessons[number].kind == SONG && questions >= ALL_DOTS)
            CHECK(is_same_key(q.last_key, home), "lesson %d did not end at home", number);
    }
    if (route == MISS_TENTH) {
        struct Attempt attempt = remembered().attempt;
        struct Deck deck = deck_of(&attempt);
        CHECK(deck.count == 13 && deck.slots[9] == 9 && deck.slots[10] == 10 &&
              deck.slots[11] == 9 && deck.slots[12] == 11,
              "the return in lesson %d displaced the final phrase", number);
    }
    if (route == OPENING) {
        await_music();
        board_run(300);
    } else {
        await(route == FAIL ? "Lesson failed" : "Lesson complete");
        event(route == FAIL ? "failed" : "complete", 0);
        board_run(1500);
    }
    event("stop", 0);
    fputs("]\n", script);
}

/* The Workbench reader may still be measuring the preceding run. It should
 * always see a complete set of gestures, never the beginning of a file. */
static const char temporary[] = RECORDS "/gestures.tmp";

static int finish(const char *path)
{
    int failed = ferror(script);
    return fclose(script) || failed || rename(temporary, path);
}

/* Keep one actual first question for every opening instrument and degree.
 * The Workbench will compare each with the same three keyboard notes. */
static int opening_sounds(void)
{
    script = fopen(temporary, "w");
    if (!script) return 1;
    for (int lesson = 1; lesson <= 2; lesson++) {
        int found[128][OCTAVE] = {{0}}, count = 0;
        for (int i = 0; i < 1024; i++) {
            board.now = i * 10;
            open_lesson(lesson);
            start = board.now - 10;
            struct Question q = question_due();
            int program = q.band.instruments[q.voice].program;
            int degree = pitch_class(q.notes[0].pitch);
            if (found[program][degree]) continue;
            found[program][degree] = 1;
            count++;
            fprintf(script, "%d %u %d %d %d\n", lesson, start, program, q.notes[0].pitch,
                    key_to_show(&q, 0, 0) - LOWEST_KEY);
        }
        CHECK(count == (lesson == 1 ? 39 : 12), "%d: %d opening sounds", lesson, count);
    }
    return finish(RECORDS "/opening-sounds.txt");
}

/* A single instrument, clock and bookmark through all the lessons. A 1280 ms
 * boundary is both a 10 ms panel tick and 441 browser blocks of 128 samples.
 * The clock at PLAY contributes to the next draw, so keep both clocks aligned. */
#ifdef HEARKEY_SHORT_COURSE
static int through(int route)
{
    enum { ALIGN = 1280 };
    char file[sizeof(RECORDS "/through-0.jsonl")];
    snprintf(file, sizeof file, RECORDS "/through-%c.jsonl", '0' + route);
    script = fopen(file, "w");
    if (!script) return 1;
    board_start(1);
    board_run(route * ALIGN);
    start = 0;
    for (int n = 1; n <= LESSONS; n++) {
        board_run(ALIGN - (board.now + 10) % ALIGN);
        press_button(PLAY);
        fprintf(script, "[[%u,\"start\",%d]", board.now - 10, n);
        if (remembered().attempt.lesson != n) break;
        int slip = (n + route) % 3 == 0 ? (n + 3 * route) % ALL_DOTS : -1;
        for (int i = 0; i < ALL_DOTS + (slip >= 0); i++) {
            struct Question q = part(i == slip);
            if (i != slip && q.parts > 1) part(0);
        }
        await(n == LESSONS ? "Course complete" : "Lesson complete");
        if (!has_passed()) break;
        event("result", n);
        board_run(1500);
        event("stop", n);
        fputs("]\n", script);
        forget_sounds();
    }
    int incomplete = ferror(script) || !find_label("Course complete");
    if (fclose(script) || incomplete) return 1;
    return report("continuous listening gestures");
}
#endif

int main(int argc, char **argv)
{
#ifdef HEARKEY_SHORT_COURSE
    if (argc == 3 && !strcmp(argv[1], "--through") && strlen(argv[2]) == 1 &&
        argv[2][0] >= '0' && argv[2][0] <= '2') return through(argv[2][0] - '0');
#endif
    if (argc != 1) return 2;
    (void)argv;
    script = fopen(temporary, "w");
    if (!script) return 1;
    for (int lesson = 1; lesson <= 6; lesson++) session(lesson, PASS);
    if (finish(RECORDS "/first.jsonl")) return 1;
    if (SHORT_COURSE) {
        if (opening_sounds()) return 1;
        script = fopen(temporary, "w");
        if (!script) return 1;
        for (int lesson = 1; lesson <= LESSONS; lesson++) session(lesson, OPENING);
        if (finish(RECORDS "/openings.jsonl")) return 1;
        return report("short course gestures");
    }
    /* Follow one part of a song, a two-note chord and the two hearings of a phrase. */
    script = fopen(temporary, "w");
    if (!script) return 1;
    session(34, PASS);
    session(71, PASS);
    session(175, PASS);
    if (finish("build/tests/attacks.jsonl")) return 1;
    script = fopen(temporary, "w");
    if (!script) return 1;
    for (int lesson = 1; lesson <= LESSONS; lesson++) session(lesson, OPENING);
    if (finish("build/tests/listening.jsonl")) return 1;
    script = fopen(temporary, "w");
    if (!script) return 1;
    const int excerpts[] = {1, 46, 465};
    for (unsigned i = 0; i < sizeof excerpts / sizeof *excerpts; i++) {
        session(excerpts[i], PASS);
        session(excerpts[i], FAIL);
    }
    if (finish("build/tests/endings.jsonl")) return 1;
    script = fopen(temporary, "w");
    if (!script) return 1;
    session(452, MISS_TENTH);
    session(460, PASS);
    session(465, PASS);
    if (finish("build/tests/finals.jsonl")) return 1;
    return report("listening");
}
