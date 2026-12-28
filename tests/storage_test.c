/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Switches the board off at bad moments, fills its memory and looks at what it remembers.
 */
#include <string.h>

#include "check.h"
#include "fm1.h"
#include "hearkey/storage.h"
#include "hearkey/composer.h"
#include "instrument.h"
#include "learner.h"
#include "rules.h"

enum { FIRST_SECTOR = 13, SECTOR_AFTER = 15, HOLD = 1000, MOMENT = 300, PROJECT = 0x5a };

/* One input snapshot has just one result, even with two fingers on the keys. */
static void test_chord_snapshot(int lesson)
{
    begin_lesson(lesson);
    struct Question q = await_turn();
    int first = key_to_show(&q, 0, 0) - LOWEST_KEY;
    int second = key_to_show(&q, 1, 0) - LOWEST_KEY;
    int writes = board.flash_writes;
    set_keys((1U << first) | (1U << second));
    CHECK(board.flash_writes == writes + 1, "lesson %d writes %d times for one chord",
          lesson, board.flash_writes - writes);
    int earned = q.note_count == 2;
    CHECK(dots() == earned && hearts() == 3, "lesson %d did not accept the chord", lesson);
    board_start(0);
    struct Attempt saved = remembered().attempt;
    CHECK(saved.passed == earned && !saved.misses &&
          notes_found(&saved.answer) == (earned ? 0 : 2), "lost chord in %d", lesson);
}

/* Each record still holds the full course and checkpoint. Count bytes and erases separately. */
static void test_flash_use(void)
{
    struct Progress record = {.bookmark = 1};
    board_start(1);
    for (int n = 1; n <= 64; n++) {
        record.attempt = attempt_start(1, n);
        CHECK(!storage_save(&record, sizeof record), "write %d failed", n);
        if (n == 32) CHECK(!board.flash_erases, "an empty sector was erased");
    }
    CHECK(board.flash_writes == 64 && board.flash_bytes <= 64 * 256 && board.flash_erases == 2,
          "%d writes, %d bytes, %d erases", board.flash_writes, board.flash_bytes, board.flash_erases);
    board_start(0);
    CHECK(remembered().attempt.seed == 64, "lost progress on rollover");
}

/* The 512-byte records in earlier builds used zero padding. The last write may
 * have stopped in that padding. Starting the next record must leave both intact. */
static void test_wide_slots(void)
{
    enum { WIDE = 512 };
    struct Progress old = {.attempt = attempt_start(7, 1234), .bookmark = 7};
    uint8_t slots[WIDE * 2];
    board_start(1);
    CHECK(!storage_save(&old, sizeof old), "cannot prepare a wide record");
    uint8_t *sector = flash_sector(FIRST_SECTOR);
    memset(sector + 256, 0, WIDE - 256);
    memcpy(sector + WIDE, sector, WIDE);
    memset(sector + 2 * WIDE - 99, 0xff, 99);
    memcpy(slots, sector, sizeof slots);
    board_start(0);
    CHECK(remembered().attempt.seed == 1234, "lost the old layout");
    old.attempt.seed++;
    progress_save(&old);
    CHECK(!memcmp(slots, sector, sizeof slots), "wrote over an old record");
    CHECK(board.flash_writes == 1 && !board.flash_erases, "did not append to the old records");
    board_start(0);
    CHECK(remembered().attempt.seed == 1235, "lost the appended record");
}

static void boot_with_read_error(int slot, int failures)
{
    board.unreadable_byte = FIRST_SECTOR * FM1_FLASH_SECTOR_BYTES + slot * STORAGE_SLOT_BYTES;
    board.read_failures = failures;
    groove_screen_init();
    board_run(10);
}

static void test_previous_record(void)
{
    /* The last 32-bit word in the former 168-byte record was the bookmark. */
    uint32_t previous[42] = {0};
    previous[0] = 6;   /* Lessons 1 and 2 complete. */
    previous[15] = 2;  /* Lesson 1 perfect. */
    previous[30] = 1234;
    previous[31] = 9 | (4 << 16) | (1 << 24);
    previous[32] = 2;
    previous[41] = 3;
    board_start(1);
    CHECK(!storage_save(previous, sizeof previous), "cannot prepare an earlier record");
    /* Earlier builds padded the record to 512 bytes. An unreadable slot
     * anywhere may conceal a newer record in the current format. */
    memset(flash_sector(FIRST_SECTOR) + STORAGE_SLOT_BYTES, 0, 512 - STORAGE_SLOT_BYTES);
    uint8_t before[2 * FM1_FLASH_SECTOR_BYTES];
    memcpy(before, flash_sector(FIRST_SECTOR), sizeof before);
    for (unsigned slot = 0; slot < sizeof before / STORAGE_SLOT_BYTES; slot++) {
        boot_with_read_error(slot, 1);
        CHECK(chosen_lesson() == 9 && find_label("Resume") && !find_label("Unsaved"),
              "a busy slot %u prevented migration", slot);
        /* If a second format scan were allowed, it could now succeed. */
        boot_with_read_error(slot, 2);
        CHECK(chosen_lesson() == 1 && find_label("Unsaved"), "unsafe migration at %u", slot);
        press_button(PLAY);
        CHECK(find_label("Unsaved") && !memcmp(before, flash_sector(FIRST_SECTOR), sizeof before),
              "lost the old record on a read error at %u", slot);
        board_start(0);
        CHECK(chosen_lesson() == 9 && !find_label("Unsaved"), "no recovery after %u", slot);
    }
    board_start(0);
    CHECK(chosen_lesson() == 9 && find_label("Resume"), "lost the active lesson");
    press_button(PLAY);
    await_turn();
    CHECK(hearts() == 2 && dots() == 4, "migration changed credit");
    press_button(HOME);
    board_start(0);
    struct Progress current = remembered();
    CHECK(current.bookmark == 3 && current.attempt.missed[0] == 2 &&
          is_perfect_lesson(&current, 1) && is_finished_lesson(&current, 2),
          "lost a mark, a pending return or the bookmark");

    /* The old lesson asked for one note. Only a deliberate restart
     * should change the task to a short line. */
    for (int lesson = 70; lesson <= 79; lesson += 9) {
        previous[31] = lesson | (4 << 16) | (1 << 24);
        board_start(1);
        CHECK(!storage_save(previous, sizeof previous), "cannot prepare lesson %d", lesson);
        board_start(0);
        press_button(PLAY);
        struct Question single = await_turn();
        CHECK(single.note_count == 1 && dots() == 4 && hearts() == 2,
              "lesson %d changed on import", lesson);
        play_answer(&single);
        board_start(0);
        press_button(PLAY);
        CHECK(await_turn().note_count == 1 && dots() == 5, "lesson %d lost its plan", lesson);
        press_button(HOME);
        hold_button(PLAY);
        board_run(HOLD + 50);
        release_button(PLAY);
        CHECK(await_turn().note_count == 4 && !dots() && hearts() == 3,
              "lesson %d did not start with the new plan", lesson);

        struct Progress previous_line = {.bookmark = lesson, .attempt = attempt_start(lesson, 100)};
        previous_line.attempt.note_plan = SHORT_CHROMATIC_LINES;
        struct Question heard;
        compose(&heard, &previous_line.attempt);
        attempt_hear(&previous_line.attempt, heard.key);
        board_start(1);
        CHECK(!storage_save(&previous_line, sizeof previous_line), "cannot save three notes");
        board_start(0);
        press_button(PLAY);
        struct Question line = await_turn();
        CHECK(line.note_count == 3, "lesson %d lost the earlier melody", lesson);
        play_key(line.notes[0].pitch);
        board_start(0);
        press_button(PLAY);
        struct Question same = await_turn();
        CHECK(!memcmp(&line, &same, sizeof line), "lesson %d changed the interrupted melody", lesson);
        for (int j = 1; j < line.note_count; j++) play_key(line.notes[j].pitch);
        CHECK(dots() == 1 && hearts() == 3, "lesson %d expects an extra key", lesson);
    }
}

/* These are the actual pitches of the earlier redraw and weighted plans.
 * A lesson interrupted after the first hearing must keep all twelve. */
static void test_earlier_triad(enum NotePlan plan, const int melody[ALL_DOTS])
{
    for (int lesson = 1; lesson <= 2; lesson++) {
        struct Progress old = {.bookmark = lesson, .attempt = attempt_start(lesson, 100)};
        CHECK(old.attempt.note_plan == (FRESH_RETURNS | TWO_CALLS), "old opening in new lesson %d", lesson);
        old.attempt.note_plan = plan;
        struct Question first;
        compose(&first, &old.attempt);
        attempt_hear(&old.attempt, first.key);
        board_start(1);
        CHECK(!storage_save(&old, sizeof old), "cannot save old opening");
        board_start(0);
        press_button(PLAY);
        for (int i = 0; i < ALL_DOTS; i++) {
            struct Question q = await_turn();
            int pitch = melody[i] - (lesson == 2 ? OCTAVE : 0);
            CHECK(q.note_count == 1 && q.notes[0].pitch == pitch,
                  "earlier lesson %d changed at %d", lesson, i + 1);
            play_key(pitch);
        }
        CHECK(hearts() == 3 && dots() == ALL_DOTS, "lost the old opening in %d", lesson);
    }
}

static void test_earlier_pairs(void)
{
    const int plans[] = {EVEN_NOTES, MIXED_NEIGHBORS, SHARED_SCALE_TONE};
    const int numbers[] = {87, 94, 92, 100, 127, 140};
    for (int n = 0; n < (int)(sizeof numbers / sizeof *numbers); n++) {
        int lesson = numbers[n];
        int earlier = lessons[lesson].subjects[0] == CHROMATIC_NEIGHBORS ? 3 : 1;
        for (int i = 0; i < earlier; i++) {
            struct Progress old = {.bookmark = lesson, .attempt = attempt_start(lesson, 100)};
            old.attempt.note_plan = plans[i];
            struct Question pair;
            compose(&pair, &old.attempt);
            CHECK(pair.note_count == (plans[i] == SHARED_SCALE_TONE ? 3 : 2),
                  "old plan %d changed in lesson %d", plans[i], lesson);
            attempt_hear(&old.attempt, pair.key);
            board_start(1);
            CHECK(!storage_save(&old, sizeof old), "cannot save old pair");
            board_start(0);
            press_button(PLAY);
            struct Question resumed = await_turn();
            CHECK(!memcmp(&pair, &resumed, sizeof pair), "changed the pair in %d", lesson);
            for (int key = 0; key < resumed.note_count; key++) {
                if (key) {
                    board_start(0);
                    press_button(PLAY);
                    struct Question again = await_turn();
                    CHECK(!memcmp(&again, &resumed, sizeof again), "changed an old line in %d", lesson);
                }
                play_key(resumed.notes[key].pitch);
            }
            CHECK(dots() == 1 && hearts() == 3, "did not accept the pair in %d", lesson);
            press_button(HOME);
            hold_button(PLAY);
            board_run(HOLD + 50);
            release_button(PLAY);
            struct Question fresh = await_turn();
            CHECK(!dots() && fresh.note_count == format_in(&lessons[lesson], 0).melody &&
                  remembered().attempt.note_plan == attempt_start(lesson, 100).note_plan,
                  "previous plan survived a restart in %d", lesson);
        }
    }
}

static void test_resume(void)
{
    begin_lesson(2);
    answer_next();
    miss_next();
    struct Question question = await_turn();
    board_start(0);
    CHECK(find_label("Resume"), "the lesson under way is not offered");
    press_button(PLAY);
    CHECK(dots() == 1 && hearts() == 2, "%d dots and %d hearts are left", dots(), hearts());
    struct Question resumed = question_due();
    CHECK(!memcmp(&question, &resumed, sizeof question), "another question is due");
}

static void test_starting_over(void)
{
    begin_lesson(2);
    answer_next();
    await_turn();
    uint32_t seed = remembered().attempt.seed;
    press_button(HOME);
    hold_button(PLAY);
    board_run(HOLD / 2);
    CHECK(find_label("Hold"), "a short press starts the lesson over");
    board_run(HOLD / 2);
    release_button(PLAY);
    CHECK(!dots() && hearts() == 3 && find_label("Example "), "the lesson goes on");
    press_button(PLAY);
    CHECK(remembered().attempt.seed != seed, "the same questions come again");
}

/* Neither the switch nor HOME brings a heart back. */
static void test_losses_are_final(void)
{
    begin_lesson(2);
    miss_next();
    board_start(0);
    press_button(PLAY);
    CHECK(hearts() == 2, "switching off leaves %d hearts", hearts());
    miss_next();
    miss_next();
    CHECK(find_label("Hear the answer"), "the answer is silent");
    press_button(HOME);
    CHECK(!find_label("Resume") && find_label("Start"), "a lost lesson can be resumed");
    CHECK(remembered().attempt.lesson == 2, "another lesson is next");
    struct Progress progress = remembered();
    CHECK(!is_finished_lesson(&progress, 2), "a lost lesson counts as finished");
}

/* A hearing counts from its first moment, whichever way the learner leaves it. */
static void test_hearings_are_final(void)
{
    enum { REVIEW_LESSON = 128, HEARINGS = 2 };
    open_lesson(REVIEW_LESSON);
    for (int i = 0; i < 2 * HEARINGS; i++) {
        board_run(UNREAD);
        press_button(PLAY);
        board_run(MOMENT);
        board_start(0);
        press_button(PLAY);
    }
    CHECK(is_turn() && find_label("Your turn"), "switching off brings more hearings");
    CHECK(remembered().attempt.hearings == HEARINGS, "%d hearings",
          remembered().attempt.hearings);
}

/* Someone who goes to the list between two questions loses nothing. */
static void test_leaving_during_chime(void)
{
    begin_lesson(1);
    answer_next();
    board_start(0);
    press_button(PLAY);
    CHECK(dots() == 1 && find_label("Listen first"), "%d dots after a right answer", dots());
    CHECK(!remembered().attempt.hearings, "a question counts as heard before it sounds");
}

static void test_finished_lesson(void)
{
    begin_lesson(1);
    miss_next();
    complete_lesson();
    board_start(0);
    struct Progress progress = remembered();
    CHECK(is_finished_lesson(&progress, 1) && !is_perfect_lesson(&progress, 1),
          "a lesson with a mistake is not finished or perfect");
    CHECK(!dots() && !hearts() && find_label("Last 1"), "a score beside a title or no Last");
    CHECK(chosen_lesson() == 2 && find_label("Start"), "the next lesson is not chosen");
    turn_knob(SELECT, -1);
    press_button(PLAY);
    complete_lesson();
    board_start(0);
    progress = remembered();
    CHECK(is_perfect_lesson(&progress, 1) && !is_finished_lesson(&progress, 2),
          "the wrong lessons are perfect");
    CHECK(!dots() && !hearts() && find_label("Last 1"), "a score beside a title or no Last");
    turn_knob(SELECT, -1);
    press_button(PLAY);
    miss_next();
    complete_lesson();
    progress = remembered();
    CHECK(is_perfect_lesson(&progress, 1), "a later mistake erased perfect credit");
}

/* The Workbench saves an accepted note even while SEL is still held. */
static void test_writing_under_reference(void)
{
    enum { TWO_NOTES = 7 };
    begin_lesson(TWO_NOTES);
    struct Question question = await_turn();
    int writes = board.flash_writes;
    hold_button(SEL);
    play_key(question.notes[0].pitch);
    board_run(MOMENT);
    CHECK(board.flash_writes == writes + 1 && sounding_notes(), "unsaved note or lost tonic");
    release_button(SEL);
    board_run(MOMENT);
    CHECK(board.flash_writes == writes + 1, "releasing SEL duplicated a write");
}

static void test_number_of_writes(void)
{
    begin_lesson(2);
    await_turn();
    for (int i = 0; i < 5; i++) {
        int writes = board.flash_writes;
        answer_next();
        await_turn();
        CHECK(board.flash_writes == writes + 2, "%d writes for one question",
              board.flash_writes - writes);
    }
    CHECK(board.flash_erases <= 1, "%d erasures for a few questions", board.flash_erases);
    press_button(HOME);
    int writes = board.flash_writes;
    turn_knob(SELECT, 3);
    press_button(HOME);
    CHECK(board.flash_writes == writes, "looking around writes to the memory");
}

static void fill_record(uint8_t *record, int size, int value)
{
    for (int i = 0; i < size; i++) record[i] = value + i;
}

/* After so many saves the power fails at any byte of the next one. The board then holds either
 * the whole new record or the whole old one, and the new one if there was time enough. */
static void test_power_failure(void)
{
    enum { MOST_SAVES = 34, MOST_BYTES = 600, SIZE = sizeof(struct Progress) };
    for (int saves = 1; saves <= MOST_SAVES; saves++)
        for (int bytes = 0, was_new = 0; bytes < MOST_BYTES; bytes++) {
            uint8_t old[SIZE], new[SIZE], found[SIZE] = {0};
            board_start(1);
            for (int i = 1; i <= saves; i++) {
                fill_record(old, SIZE, i);
                storage_save(old, SIZE);
            }
            fill_record(new, SIZE, saves + 1);
            board.bytes_until_power_fails = bytes;
            storage_save(new, SIZE);
            board_start(0);
            CHECK(!storage_load(found, SIZE), "%d bytes after %d saves spoil it all", bytes,
                  saves);
            int is_new = !memcmp(found, new, SIZE);
            CHECK(is_new || !memcmp(found, old, SIZE), "%d bytes after %d saves spoil the record",
                  bytes, saves);
            CHECK(is_new || !was_new, "%d bytes are too few after %d saves", bytes, saves);
            CHECK(is_new || bytes < MOST_BYTES - 1, "nothing is saved after %d saves", saves);
            was_new = is_new;
        }
}

/* Writes may fail while the power stays on, one or many in a row. What was saved last counts,
 * during the failures and after them. */
static void test_failed_writes(int failures)
{
    enum { SAVES = 20, BEGUN = 10 };
    int record = -1, last = -1;
    board_start(1);
    storage_load(&record, sizeof record);
    for (int i = 0; i < 2 * SAVES + failures; i++) {
        int must_fail = i >= SAVES && i < SAVES + failures;
        board.bytes_until_power_fails = must_fail ? BEGUN : -1;
        int has_failed = storage_save(&i, sizeof i) != 0;
        CHECK(has_failed == must_fail, "write %d gives %d", i, has_failed);
        if (!has_failed) last = i;
        board.bytes_until_power_fails = -1;
    }
    CHECK(!storage_load(&record, sizeof record) && record == last,
          "record %d instead of %d after %d failures", record, last, failures);
}

/* The same, but the board is switched off while the writes still fail. */
static void test_end_of_failures(int saves, int failures)
{
    enum { BEGUN = 10 };
    int record = -1;
    board_start(1);
    storage_load(&record, sizeof record);
    for (int i = 0; i < saves; i++) storage_save(&i, sizeof i);
    for (int i = 0; i < failures; i++) {
        board.bytes_until_power_fails = BEGUN;
        CHECK(storage_save(&i, sizeof i), "a write without power succeeds");
    }
    board.bytes_until_power_fails = -1;
    CHECK(!storage_load(&record, sizeof record) && record == saves - 1,
          "record %d of %d is left after %d failures", record, saves, failures);
}

static void test_failures(void)
{
    enum { MOST = 30 };
    for (int failures = 0; failures < MOST; failures++) {
        test_failed_writes(failures);
        for (int saves = 1; saves < MOST; saves++) test_end_of_failures(saves, failures);
    }
}

static void fill_sector(int sector, int value)
{
    memset(flash_sector(sector), value, FM1_FLASH_SECTOR_BYTES);
}

static int sector_holds(int sector, int value)
{
    const uint8_t *bytes = flash_sector(sector);
    for (unsigned i = 0; i < FM1_FLASH_SECTOR_BYTES; i++)
        if (bytes[i] != value) return 0;
    return 1;
}

/* A project of the instrument lies beside the progress or in one of its two sectors. */
static void test_foreign_sectors(void)
{
    enum { SAVES = 40 };
    for (int taken = FIRST_SECTOR - 1; taken <= SECTOR_AFTER; taken++) {
        board_start(1);
        fill_sector(taken, PROJECT);
        board_start(0);
        for (int i = 0; i < SAVES; i++) {
            press_button(PLAY);
            turn_knob(SELECT, 1);
        }
        CHECK(sector_holds(taken, PROJECT), "sector %d is overwritten", taken);
        CHECK(remembered().attempt.lesson == SAVES, "lesson %d is remembered",
              remembered().attempt.lesson);
    }
}

/* With a single free sector the record has to be erased before the next one is written. If
 * the power fails there, HearKey-1 begins anew and the project stays. */
static void test_power_failure_in_single_sector(void)
{
    enum { SLOTS = FM1_FLASH_SECTOR_BYTES / 256 };
    int record = 0;
    board_start(1);
    fill_sector(FIRST_SECTOR, PROJECT);
    storage_load(&record, sizeof record);
    for (int i = 1; i <= SLOTS; i++)
        CHECK(!storage_save(&i, sizeof i), "write %d fails", i);
    CHECK(!storage_load(&record, sizeof record) && record == SLOTS, "%d is remembered", record);
    board.bytes_until_power_fails = 1;
    CHECK(storage_save(&record, sizeof record), "the write goes on without power");
    board_start(0);
    CHECK(storage_load(&record, sizeof record), "there is a record in an erased sector");
    CHECK(!storage_save(&record, sizeof record), "the erased sector is lost");
    CHECK(sector_holds(FIRST_SECTOR, PROJECT), "the project is overwritten");
}

/* Unidentified data can start after a blank area, including at the next slot. */
static void test_unknown_data(void)
{
    for (int offset = 16; offset <= 512; offset *= 2) {
        uint8_t foreign[FM1_FLASH_SECTOR_BYTES];
        board_start(1);
        memset(foreign, 0xff, sizeof foreign);
        memset(foreign + offset, PROJECT, sizeof foreign - offset);
        memcpy(flash_sector(FIRST_SECTOR), foreign, sizeof foreign);
        board_start(0);
        for (int i = 0; i < 40; i++) storage_save(&i, sizeof i);
        CHECK(!memcmp(foreign, flash_sector(FIRST_SECTOR), sizeof foreign),
              "overwrote unknown bytes behind a blank prefix of %d", offset);
        int value;
        CHECK(!storage_load(&value, sizeof value) && value == 39, "lost the other sector");
    }
}

/* An unreadable mark between valid copies must not send us back to an older one. */
static void test_damaged_mark(void)
{
    int latest = -1;
    board_start(1);
    for (int i = 1; i <= 3; i++) CHECK(!storage_save(&i, sizeof i), "missing record %d", i);
    uint8_t *sector = flash_sector(FIRST_SECTOR);
    sector[STORAGE_SLOT_BYTES] = 0;
    uint8_t damaged[FM1_FLASH_SECTOR_BYTES];
    memcpy(damaged, sector, sizeof damaged);
    CHECK(!storage_load(&latest, sizeof latest) && latest == 3, "lost copy after a damaged mark");
    for (int i = 4; i <= 40; i++) CHECK(!storage_save(&i, sizeof i), "failed write %d", i);
    CHECK(!memcmp(damaged, sector, sizeof damaged), "reused the damaged sector");
    CHECK(!storage_load(&latest, sizeof latest) && latest == 40, "lost newer copy");
}

/* The next record must not start from an old generation if a slot could not
 * be read. The newest record may be the only one, or across a rollover. */
static void test_read_failure(int saves, int failures)
{
    enum { NEXT = 60, SLOTS = 2 * FM1_FLASH_SECTOR_BYTES / STORAGE_SLOT_BYTES };
    struct Progress original = {.bookmark = 1};
    board_start(1);
    for (int n = 1; n <= saves; n++) {
        original.attempt = attempt_start(n + 1, n);
        progress_save(&original);
    }
    uint8_t before[2 * FM1_FLASH_SECTOR_BYTES];
    memcpy(before, flash_sector(FIRST_SECTOR), sizeof before);
    boot_with_read_error((saves - 1) % SLOTS, failures);
    /* A single failure leaves all n records. Otherwise record n-1 is
     * newest, or the default first lesson when no other record exists. */
    int expected = saves + (failures > 0);
    CHECK(chosen_lesson() == expected && !!find_label("Unsaved") == (failures < 0),
          "after %d saves and %d read errors, opened %d with warning %d",
          saves, failures, chosen_lesson(), !!find_label("Unsaved"));
    turn_knob(SELECT, NEXT - chosen_lesson());
    press_button(PLAY);
    if (failures < 0)
        CHECK(find_label("Unsaved") && !memcmp(before, flash_sector(FIRST_SECTOR), sizeof before),
              "a partial read allowed a save after %d records", saves);
    board_start(0);
    CHECK(chosen_lesson() == (failures < 0 ? saves + 1 : NEXT) && !find_label("Unsaved"),
          "lost progress on reboot after %d saves and %d read errors", saves, failures);
}

static void test_full_memory(void)
{
    board_start(1);
    fill_sector(FIRST_SECTOR, PROJECT);
    fill_sector(FIRST_SECTOR + 1, PROJECT);
    board_start(0);
    press_button(PLAY);
    await("Answer anytime");
    CHECK(find_label("Unsaved"), "two projects leave no room, but there is no warning");
    check_screen();
    press_button(HOME);
    CHECK(find_label("Unsaved") && find_label("Resume") && find_label("Last 1") &&
          find_label("Lost on power-off") && find_label("Keep playing"),
          "the list hides the unsaved lesson");
    turn_knob(SELECT, 1);
    CHECK(find_label("Unsaved") && find_label("Lose place in 1") && find_label("Lost on power-off"),
          "lost a warning on selection");
    check_screen();
    press_button(HOME);
    press_button(PLAY);
    await("Answer anytime");
    play_key(62); /* Re is outside Do Mi Sol. */
    turn_knob(SELECT, 1);
    CHECK(find_label("Unsaved") && find_label("Lost on power-off") && find_label("Wrong note") &&
          hearts() == 2 && find_label("Last 1") && find_label("Lose place in 1"),
          "the warning hid the mistake or lesson");
    check_screen();
    CHECK(sector_holds(FIRST_SECTOR, PROJECT) && sector_holds(FIRST_SECTOR + 1, PROJECT),
          "projects are overwritten");
    board_start(0);
    CHECK(!find_label("Unsaved") && !find_label("Resume"), "an unsaved session survived a restart");
}

static void test_unsaved_checkpoint(void)
{
    begin_lesson(409);
    for (int n = 1; n <= CHECKPOINT; n++) {
        struct Question q = await_music();
        if (q.parts == 2) {
            play_answer(&q);
            q = await_music();
        }
        for (int i = 0; i < q.note_count - 1; i++) play_key(q.notes[i].pitch);
        if (n == CHECKPOINT) board.bytes_until_power_fails = 0;
        play_key(q.notes[q.note_count - 1].pitch);
        forget_sounds();
    }
    CHECK(dots() == CHECKPOINT && find_label("Unsaved") && find_label("First 6 complete"),
          "the sixth answer is in memory only");
    check_screen();
    board.bytes_until_power_fails = -1;
    press_button(HOME);
    CHECK(find_label("Unsaved") && find_label("Resume"), "HOME cleared the warning");
    check_screen();
    press_button(PLAY);
    await_music();
    CHECK(!find_label("Unsaved"), "a later successful write left the warning on");
    board_start(0);
    CHECK(remembered().checkpoint.passed == CHECKPOINT, "recovery lost the halfway point");
}

/* A real wrong key, including a wrong second call, must survive a
 * restart as a comparison. Never introduce an out-of-scale key. */
static void test_comparison_after_power_loss(void)
{
    for (int lesson = 3; lesson <= 6; lesson++)
        for (int kind = 0; kind < 3; kind++) {
            begin_lesson(lesson);
            for (int i = 0; i < QUIET_OPENING + (kind == 1); i++) {
                struct Question q = await_turn();
                play_answer(&q);
            }
            struct Question q = await_turn();
            struct Attempt before = remembered().attempt;
            int slot = slot_due(&before);
            int heard = step_in_key(q.notes[0].pitch, q.key);
            int wrong = kind == 2 ? 61 : heard == 0 ? 64 : 60;
            play_key(wrong);
            board_start(0);
            struct Attempt after = remembered().attempt;
            struct Comparison pair = after.comparisons[slot];
            CHECK(after.misses == 1 && missed_question(&after, 0) == QUIET_OPENING,
                  "lesson %d lost its miss", lesson);
            if (kind == 2) {
                CHECK(pair.heard == pair.played, "lesson %d added a chromatic note", lesson);
                continue;
            }
            CHECK(pair.heard == heard && pair.played == step_in_key(wrong, q.key),
                  "lesson %d lost its comparison", lesson);
            press_button(PLAY);
            for (int i = 0; i < QUESTIONS; i++) {
                struct Question next = await_turn();
                struct Attempt a = remembered().attempt;
                int returning = slot_due(&a) == slot;
                int step = step_in_key(next.notes[0].pitch, next.key);
                if (returning)
                    CHECK(step == pair.heard || step == pair.played, "wrong comparison in %d", lesson);
                play_answer(&next);
                if (returning && a.round) break;
                CHECK(i + 1 < QUESTIONS, "missing second call in %d", lesson);
            }
        }
}

int main(void)
{
    test_comparison_after_power_loss();
    test_chord_snapshot(71);
    test_chord_snapshot(97);
    test_flash_use();
    test_wide_slots();
    test_unknown_data();
    test_damaged_mark();
    for (int n = 1; n <= 34; n++) {
        test_read_failure(n, 1);
        test_read_failure(n, -1);
    }
    test_previous_record();
    test_earlier_triad(EVEN_NOTES, (int[]){72, 64, 67, 55, 60, 55, 64, 76, 64, 67, 60, 64});
    test_earlier_triad(WEIGHTED_TRIAD, (int[]){64, 64, 67, 60, 64, 64, 55, 72, 64, 72, 60, 55});
    test_earlier_triad(TRIAD_REGISTERS, (int[]){64, 64, 67, 72, 64, 76, 79, 60, 64, 60, 60, 79});
    test_earlier_pairs();
    test_resume();
    test_starting_over();
    test_losses_are_final();
    test_hearings_are_final();
    test_leaving_during_chime();
    test_finished_lesson();
    test_number_of_writes();
    test_writing_under_reference();
    test_power_failure();
    test_failures();
    test_foreign_sectors();
    test_power_failure_in_single_sector();
    test_full_memory();
    test_unsaved_checkpoint();
    return report("storage");
}
