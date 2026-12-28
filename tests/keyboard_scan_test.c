/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * The keyboard of the FM-1 is scanned about once in a millisecond, and the panel looks less
 * often. No stroke may get lost in between.
 */
#include <string.h>

#include "check.h"

/* The test needs only a part of the driver. */
#pragma GCC diagnostic ignored "-Wunused-function"
#define FM1_AUDIO_DATA
#define FM1_AUDIO_CODE
#define FM1_SCAN_BARRIER() ((void)0)
#include "board/fm1_input.h"

#include "hearkey/cues.h"
#include "hearkey/panel.h"
#include "learner.h"
#include "rules.h"

static void scan(unsigned key, int is_closed, int times)
{
    unsigned pin = fm1_key_pin[key], bit = 1U << (pin & 15);
    if (is_closed) fm1_in.rows[pin >> 4] |= bit;
    else fm1_in.rows[pin >> 4] &= ~bit;
    while (times--) {
        fm1_in.tick += FM1_NCOL;
        fm1_scan_decode();
    }
}

/* Distinguish keys still held from every stroke since the preceding read. */
static int sees(uint32_t held, uint32_t attacks)
{
    const volatile struct PanelEvents *list = fm1_take_events();
    if (fm1_in.notes != held || list->count != __builtin_popcount(attacks)) return 0;
    for (int i = 0; i < list->count; i++) attacks &= ~(1U << (list->events[i].control - BUTTONS));
    return !attacks;
}

static void test_chatter(unsigned key, uint32_t mask)
{
    scan(key, 1, 1);
    CHECK(sees(0, 0), "a single scan counts as a stroke");
    scan(key, 1, 40);
    CHECK(sees(mask, mask), "a steady contact is no stroke");
    scan(key, 0, 3);
    scan(key, 1, 40);
    CHECK(sees(mask, 0) && sees(mask, 0), "a short gap counts as a release");
    scan(key, 0, 8);
    CHECK(sees(0, 0), "a longer gap is no release");
}

static void test_unseen_tap(unsigned key, uint32_t mask)
{
    scan(key, 1, 6);
    scan(key, 0, 10);
    CHECK(sees(0, mask), "a tap between two looks is lost");
    CHECK(sees(0, 0), "the tap goes on");
}

static void test_unseen_release(unsigned key, uint32_t mask)
{
    scan(key, 1, 6);
    CHECK(sees(mask, mask), "the first stroke is lost");
    scan(key, 0, 5);
    scan(key, 1, 6);
    CHECK(sees(mask, mask), "the second stroke is lost");
    scan(key, 0, 8);
    CHECK(sees(0, 0), "the key stays down");
}

/* Read both contacts together, then keep one finger down while the other repeats. */
static void test_two_fingers(unsigned held, unsigned other)
{
    uint32_t one = 1U << (held - BUTTONS), two = 1U << (other - BUTTONS);
    scan(held, 1, 0);
    scan(other, 1, 2);
    CHECK(sees(one | two, one | two), "missing contact in pair %u %u", held, other);
    scan(other, 0, 4);
    scan(other, 1, 2);
    CHECK(sees(one | two, two), "lost repeat of %u under %u", other, held);
    scan(other, 0, 4);
    CHECK(sees(one, 0), "releasing %u interfered with %u", other, held);
    scan(other, 1, 2);
    scan(other, 0, 4);
    CHECK(sees(one, two), "lost tap of %u under %u", other, held);
    CHECK(sees(one, 0), "tap of %u disturbed %u", other, held);
    scan(held, 0, 4);
    CHECK(sees(0, 0), "pair %u %u stayed down", held, other);
}

static void read_panel(void)
{
    set_scanned_keys(fm1_in.notes, fm1_in.buttons, fm1_take_events());
}

static void tap(int key)
{
    scan(BUTTONS + key, 1, 2);
    scan(BUTTONS + key, 0, 4);
}

/* Two complete taps before one read. Check what actually reaches the sound track. */
static void test_pairs(void)
{
    board_start(1);
    for (int a = 0; a < KEYS; a++)
        for (int b = 0; b < KEYS; b++) {
            forget_sounds();
            tap(a);
            tap(b);
            read_panel();
            board_run(30);
            CHECK(board.tone_count == 2 && board.tones[0].pitch == LOWEST_KEY + a &&
                      board.tones[1].pitch == LOWEST_KEY + b,
                  "changed order or count of %d then %d", a, b);
            board_run(30);
            CHECK(board.tones[1].start - board.tones[0].start >= 24 &&
                  board.tones[0].end - board.tones[0].start >= 24 &&
                  board.tones[1].end - board.tones[1].start >= 24,
                  "inaudible tap: %d then %d", a, b);
            CHECK(!sounding_notes(), "a key stayed on after %d then %d", a, b);
        }
}

/* While the control task consumes a full list, the next scan already has its own. */
static void test_swap(void)
{
    for (int i = 0; i < MAX_EVENTS; i++) tap(i % KEYS);
    const volatile struct PanelEvents *first = fm1_take_events();
    tap(5);
    CHECK(first->count == MAX_EVENTS, "a full list was truncated");
    for (int i = 0; i < first->count; i++)
        CHECK(first->events[i].control == BUTTONS + i % KEYS, "a new scan changed stroke %d", i);
    CHECK(sees(0, 1U << 5) && sees(0, 0), "lost the first tap in the next list");
}

static void test_two_note_lesson(int lesson)
{
    begin_lesson(lesson);
    int descending = 0;
    for (int n = 0; n < ALL_DOTS; n++) {
        struct Question q = await_turn();
        int first = key_to_show(&q, 0, 0) - LOWEST_KEY;
        int second = key_to_show(&q, 1, 0) - LOWEST_KEY;
        descending += second < first;
        int writes = board.flash_writes;
        tap(first);
        tap(second);
        read_panel();
        CHECK(dots() == n + 1 && hearts() == FULL_HEARTS,
              "lesson %d: pair %d then %d did not count", lesson, first, second);
        CHECK(board.flash_writes == writes + 1, "the pair was not saved as one answer");
    }
    CHECK(descending, "lesson %d did not cover any descending pairs", lesson);
    board_start(0);
    struct Progress restored = remembered();
    CHECK(is_perfect_lesson(&restored, lesson), "lost the mark for lesson %d", lesson);
}

/* The fingers can be off the keys by the time the control task reads them.
 * Drive the real scoring and storage code from the scanner's events. */
static void test_short_chord(int lesson, int separate, int upper_first)
{
    begin_lesson(lesson);
    struct Question q = await_turn();
    int first = BUTTONS + key_to_show(&q, upper_first, 0) - LOWEST_KEY;
    int second = BUTTONS + key_to_show(&q, !upper_first, 0) - LOWEST_KEY;
    int writes = board.flash_writes;
    scan(first, 1, 2);
    if (separate) {
        scan(first, 0, 4);
        read_panel();
        struct Attempt partial = remembered().attempt;
        CHECK(partial.misses == upper_first && notes_found(&partial.answer) == !upper_first,
              "the first contact in %d was not saved", lesson);
    }
    scan(second, 1, 2);
    scan(first, 0, 0);
    scan(second, 0, 4);
    read_panel();
    read_panel();
    CHECK(board.flash_writes - writes == 1 + separate, "extra or missing write in %d", lesson);
    CHECK(hearts() == FULL_HEARTS && sees(0, 0), "lost heart or held key in %d", lesson);
    board_start(0);
    struct Attempt restored = remembered().attempt;
    int whole = q.note_count == 2;
    CHECK(!restored.misses && restored.passed == whole &&
          notes_found(&restored.answer) == (whole ? 0 : 2),
          "missed short chord in %d, separate %d, upper first %d", lesson, separate, upper_first);
}

static void turn_select(void)
{
    /* One complete clockwise detent through the same decoder as the keys. */
    const unsigned phase[] = {1, 3, 2, 0, 0};
    for (unsigned i = 0; i < sizeof phase / sizeof *phase; i++) {
        for (unsigned bit = 0; bit < 2; bit++) {
            unsigned pin = fm1_encoder_pin[SELECT][bit], mask = 1U << (pin & 15);
            if (phase[i] & (2U >> bit)) fm1_in.rows[pin >> 4] |= mask;
            else fm1_in.rows[pin >> 4] &= ~mask;
        }
        fm1_in.tick += FM1_NCOL;
        fm1_scan_decode();
    }
}

/* Both actions finish before the first read. Only the earlier one can count. */
static void test_pause(int key_first, int dial)
{
    begin_lesson(1);
    await_turn();
    forget_sounds();
    if (key_first) tap(62 - LOWEST_KEY); /* Re is outside Do Mi Sol. */
    if (dial) turn_select();
    else {
        scan(HOME, 1, 2);
        scan(HOME, 0, 8);
    }
    if (!key_first) tap(62 - LOWEST_KEY);
    read_panel();
    CHECK(chosen_lesson() == 1 + dial, "pause by %d lost the lesson", dial);
    CHECK(remembered().attempt.misses == key_first, "pause by %d changed the cost", dial);
    CHECK(!!find_label("Wrong note") == key_first && (board.cue == WRONG_CUE) == key_first,
          "feedback disagrees with order on %d", dial);
    CHECK(sounding_notes() == key_first, "only a charged stroke should finish on pause");
    board_run(30);
    CHECK(!sounding_notes() && board.tone_count == key_first, "missing or stuck tap");
    if (key_first)
        CHECK(board.tones[0].pitch == 62 && board.tones[0].end - board.tones[0].start >= 24,
              "the key that cost a heart was cut off");
    check_screen();
    board_start(0);
    CHECK(remembered().attempt.misses == key_first, "power cycle changed the cost");
}

/* A fast second note may still be waiting for the first one to sound.
 * Only the note that cost the heart should finish its attack in the list. */
static void test_queued_miss(void)
{
    begin_lesson(7);
    struct Question q = await_turn();
    int first = key_to_show(&q, 0, 0) - LOWEST_KEY;
    int wrong = (key_to_show(&q, 1, 0) - LOWEST_KEY + 1) % OCTAVE;
    forget_sounds();
    tap(first);
    tap(wrong);
    scan(HOME, 1, 2);
    scan(HOME, 0, 8);
    read_panel();
    CHECK(find_label("Wrong note") && hearts() == 2 &&
          board.sounding[KEYBOARD_TRACK][LOWEST_KEY + wrong], "queued mistake lost");
    board_run(50);
    CHECK(!sounding_notes() && board.tone_count == 2, "queued pause replayed a key");
}

/* Resume by releasing PLAY, then enter the first of two notes in the same
 * read. Opening the question must not stop this newly accepted note. */
static void test_resume_tap(void)
{
    begin_lesson(7);
    struct Question q = await_turn();
    int first = key_to_show(&q, 0, 0) - LOWEST_KEY;
    press_button(HOME);
    forget_sounds();
    scan(PLAY, 1, 2);
    scan(PLAY, 0, 8);
    tap(first);
    read_panel();
    struct Progress stored = remembered();
    CHECK(notes_found(&stored.attempt.answer) == 1, "missing first key after resume");
    CHECK(board.sounding[KEYBOARD_TRACK][LOWEST_KEY + first], "silent first key after resume");
    board_run(40);
    CHECK(!board.sounding[KEYBOARD_TRACK][LOWEST_KEY + first], "stuck key after resume");
}

static void test_delayed_read(int scans, int missed)
{
    begin_lesson(71);
    struct Question q = await_turn();
    int high = BUTTONS + key_to_show(&q, 1, 0) - LOWEST_KEY;
    int low = BUTTONS + key_to_show(&q, 0, 0) - LOWEST_KEY;
    fm1_in.tick = UINT32_MAX - 80;
    scan(high, 1, 2);
    scan(high, 0, scans - 2);
    scan(low, 1, 2);
    scan(low, 0, 4);
    board.now += scans * FM1_NCOL / TICKS_PER_MS;
    read_panel();
    CHECK(hearts() == FULL_HEARTS - missed && remembered().attempt.misses == missed,
          "wrong cost after %d scans", scans);
    CHECK(!!find_label("Not the lowest") == missed, "wrong feedback after %d scans", scans);
}

/* Put a read between the two contacts. Their scan times stay fixed while
 * the two reads move independently through a millisecond boundary. */
static void read_at(uint32_t start, int ticks)
{
    board.now = start + ticks / TICKS_PER_MS - 10; /* read_panel advances the board by 10 ms. */
    read_panel();
}

static void test_split_contacts(int play, int scans, int phase, int first, int last)
{
    memset(&fm1_in, 0, sizeof fm1_in);
    board.now = 0;
    begin_lesson(play ? 1 : 97);
    if (play) miss_next();
    struct Question q = await_turn();
    if (play) press_button(HOME);

    int down = play ? PLAY : BUTTONS + key_to_show(&q, 1, 0) - LOWEST_KEY;
    int next = play ? PLAY : BUTTONS + key_to_show(&q, 0, 0) - LOWEST_KEY;
    int debounce = play ? 8 : 2;
    uint32_t start = UINT32_MAX - 60;
    fm1_in.tick = UINT32_MAX - 50;
    scan(down, 1, 2 + first);
    read_at(start, phase + first * FM1_NCOL);
    scan(down, play, scans - first - debounce);
    scan(next, !play, debounce + last);
    read_at(start, phase + (scans + last) * FM1_NCOL);

    if (!play) board_start(0);
    struct Attempt a = remembered().attempt;
    int gap = scans * FM1_NCOL;
    int missed = play ? gap < 900 * TICKS_PER_MS : gap > CHORD_TIME * TICKS_PER_MS;
    CHECK(a.misses == missed && (play || notes_found(&a.answer) == (missed ? 0 : 2)),
          "%s at %d ticks, phase %d, reads %d and %d scans late",
          play ? "PLAY" : "chord", gap, phase, first, last);
}

static void test_contact_clock(void)
{
    /* 109 and 110 scans straddle 120 ms. 818 and 819 straddle 900 ms. */
    for (int phase = 0; phase < TICKS_PER_MS; phase++)
        for (int first = 0; first < TICKS_PER_MS; first++)
            for (int last = 0; last < TICKS_PER_MS; last++) {
                test_split_contacts(0, 109, phase, first, last);
                test_split_contacts(0, 110, phase, first, last);
                test_split_contacts(1, 818, phase, first, last);
                test_split_contacts(1, 819, phase, first, last);
            }
}

static void test_octave(void)
{
    board_start(1);
    tap(2);
    scan(OCTAVE_UP, 1, 2);
    scan(OCTAVE_UP, 0, 8);
    tap(2);
    read_panel();
    board_run(60);
    CHECK(board.tone_count == 2 && board.tones[0].pitch == LOWEST_KEY + 2 &&
          board.tones[1].pitch == LOWEST_KEY + 2 + OCTAVE, "OCT moved the earlier tap");
}

/* A release confirmed before 900 ms cannot turn into a restart while
 * the control task is busy. Repeat across the millisecond counter wrap. */
static void test_play_hold(int longer)
{
    begin_lesson(1);
    miss_next();
    await_turn();
    press_button(HOME);
    board.now = UINT32_MAX - 500;
    scan(PLAY, 1, 2);
    read_panel();
    int scans = 806 + 32 * longer;
    scan(PLAY, 1, scans - 8);
    scan(PLAY, 0, 8 + 22);
    board.now += ((scans + 22) * FM1_NCOL + 5) / TICKS_PER_MS - 10;
    read_panel();
    CHECK(remembered().attempt.misses == !longer, "late read changed the PLAY hold");
}

/* Find the opening using the normal controls. Repeat with the same seed
 * and a contact already released when the first note becomes due. */
static void test_before_question(int lesson)
{
    board.now = 0;
    begin_lesson(lesson);
    await_music();
    uint32_t start = board.now;
    board.now = 0;
    begin_lesson(lesson);
    CHECK(start >= board.now + 20, "no introduction in %d", lesson);
    if (start < board.now + 20) return;
    board_run(start - board.now - 20);
    if (lesson == 1) {
        tap(9);
        scan(BUTTONS + 9, 0, 12);
    } else {
        scan(HOME, 1, 2);
        scan(HOME, 0, 16);
    }
    board.now += 10;
    read_panel();
    CHECK(board.now == start && !remembered().attempt.misses,
          "a key before the first note cost a heart");
    if (lesson == 1) {
        CHECK(find_label("Answer anytime"), "the first question did not start");
    } else {
        CHECK(!remembered().attempt.hearings && !sounding_notes() && chosen_lesson() == lesson,
              "HOME spent the only hearing");
        press_button(PLAY);
        await_music();
        CHECK(!find_label("Your turn") && sounding_notes(), "the only hearing disappeared");
    }
}

/* PLAY skips the confirmation in a continuous song. The rest of the same
 * scan list still predates the first sound of the next phrase. */
static void test_song_skip(void)
{
    enum { PAUSE, RIGHT_KEY, WRONG_KEY };
    for (int route = PAUSE; route <= WRONG_KEY; route++) {
        begin_lesson(430);
        answer_next();
        CHECK(find_label("Correct") && find_label("Skip"), "missing song confirmation");
        struct Question next = question_due();
        int first = key_to_show(&next, 0, 0) - LOWEST_KEY;
        forget_sounds();
        scan(PLAY, 1, 2);
        if (route == PAUSE) scan(HOME, 1, 2);
        else tap(route == RIGHT_KEY ? first : (first + 1) % OCTAVE);
        read_panel();
        struct Attempt saved = remembered().attempt;
        CHECK(saved.passed == 1 && !saved.misses && !notes_found(&saved.answer),
              "a key before the next phrase was graded on route %d", route);
        if (route == PAUSE)
            CHECK(chosen_lesson() == 430 && !saved.hearings && !board.tone_count,
                  "PLAY then HOME spent the unheard phrase");
        scan(PLAY, 0, 0);
        scan(HOME, 0, 8);
        read_panel();
        if (route == PAUSE) press_button(PLAY);
        await_music();
        CHECK(find_label("Q2/12") && sounding_notes() && remembered().attempt.hearings == 1,
              "lost the only hearing of the second phrase on route %d", route);
    }
}

/* A contact read on the pass which starts the sound still precedes it.
 * Once the lamp is on, the same key must immediately earn exactly one answer. */
static void test_first_stroke(int lesson)
{
    board.now = 0;
    begin_lesson(lesson);
    struct Question first = await_music();
    uint32_t start = board.now;
    int key = key_to_show(&first, 0, 0) - LOWEST_KEY;
    for (int offset = -10; offset <= 10; offset += 10) {
        board.now = 0;
        begin_lesson(lesson);
        board_run(start - board.now + offset - 10);
        tap(key);
        read_panel();
        CHECK(board.now == start + offset && !remembered().attempt.misses,
              "wrong time or cost in %d at %+d", lesson, offset);
        if (offset <= 0) {
            CHECK(!dots(), "a contact before the sound earned credit in %d", lesson);
            await_music();
            tap(key);
            read_panel();
        }
        CHECK(find_label("Correct") && dots() == 1 && hearts() == FULL_HEARTS,
              "unanswered first stroke in %d at %+d", lesson, offset);
        struct Question second = await_music();
        tap(key_to_show(&second, 0, 0) - LOWEST_KEY);
        read_panel();
        CHECK(find_label("Correct") && dots() == 2 && hearts() == FULL_HEARTS,
              "the next stroke went to the wrong question in %d at %+d", lesson, offset);
    }
}

static void test_three_taps(void)
{
    board_start(1);
    forget_sounds();
    tap(7);
    tap(14);
    read_panel();
    scan(OCTAVE_UP, 1, 2);
    tap(2); /* The same pitch as key 14 before OCT. */
    read_panel();
    scan(OCTAVE_UP, 0, 8);
    read_panel();
    board_run(100);
    CHECK(board.tone_count == 3 && !sounding_notes(), "missing or stuck note after OCT");
    for (int i = 0; i < 3; i++) {
        CHECK(board.tones[i].pitch == (i ? 67 : 60), "OCT changed queued pitch %d", i);
        CHECK(board.tones[i].end - board.tones[i].start >= 24, "silent tap %d", i);
    }
}

static void test_short_reference(void)
{
    begin_lesson(1);
    await_turn();
    forget_sounds();
    scan(SEL, 1, 22);
    scan(SEL, 0, 8);
    read_panel();
    for (int i = 0; i < 4; i++) read_panel();
    CHECK(board.tone_count == 1 && board.tones[0].track == REFERENCE_TRACK && !sounding_notes(),
          "a short SEL tap vanished or kept sounding");
}

int main(void)
{
    for (unsigned key = BUTTONS; key < FM1_NKEY; key++) {
        uint32_t mask = 1U << (key - BUTTONS);
        test_chatter(key, mask);
        test_unseen_tap(key, mask);
        test_unseen_release(key, mask);
        for (unsigned other = BUTTONS; other < FM1_NKEY; other++)
            if (key != other) test_two_fingers(key, other);
    }
    scan(PLAY, 1, 2);
    CHECK(fm1_in.buttons == 1U << PLAY, "the button is not seen");
    scan(PLAY, 0, 8);
    const volatile struct PanelEvents *buttons = fm1_take_events();
    CHECK(!fm1_in.buttons && buttons->count == 2 && buttons->events[0].control == PLAY &&
          buttons->events[0].change && !buttons->events[1].change && sees(0, 0),
          "button tap disappeared or counted as a key");
    test_swap();
    test_pairs();
    test_octave();
    for (int dial = 0; dial <= 1; dial++)
        for (int first = 0; first <= 1; first++) test_pause(first, dial);
    test_delayed_read(109, 0);
    test_delayed_read(110, 1);
    test_delayed_read(160, 1);
    test_delayed_read(5960, 1);
    test_contact_clock();
    test_play_hold(0);
    test_play_hold(1);
    test_before_question(1);
    test_before_question(430);
    test_song_skip();
    test_first_stroke(1);
    test_first_stroke(2);
    test_short_reference();
    test_three_taps();
    test_queued_miss();
    test_resume_tap();
    test_two_note_lesson(7);
    test_two_note_lesson(10);
    for (int separate = 0; separate <= 1; separate++)
        for (int upper = 0; upper <= 1; upper++) {
            test_short_chord(71, separate, upper);
            test_short_chord(97, separate, upper);
        }
    return report("keyboard scan");
}
