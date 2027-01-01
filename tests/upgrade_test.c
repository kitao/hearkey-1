/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * An update must leave the last 0.8 record readable by the old firmware. */
#include <string.h>

#include "board.h"
#include "check.h"
#include "fm1.h"
#include "hearkey/progress.h"
#include "hearkey/storage.h"

enum { OLD_SIZE = 228, FIRST = 13, OTHER = 14 };

static unsigned char saved[OLD_SIZE];

static void prepare(int count)
{
    board_start(1);
    for (int i = 1; i <= count; i++) {
        memset(saved, i, sizeof saved);
        CHECK(!storage_save(saved, sizeof saved), "old write %d", i);
    }
    board_start(0);
    CHECK(find_label("HEARKEY-1") && !find_label("Last "), "0.8 record credited as a new lesson");
}

static void rollback(void)
{
    unsigned char readback[OLD_SIZE];
    CHECK(storage_load(readback, sizeof readback) == STORAGE_OK &&
          !memcmp(saved, readback, sizeof saved), "lost the latest 0.8 attempt");
}

static struct Progress fresh(unsigned seed)
{
    return (struct Progress){.attempt = attempt_start(2, seed), .bookmark = 2};
}

int main(void)
{
    for (int old = 1; old <= 48; old++) {
        prepare(old);
        for (unsigned n = 1; n <= 66; n++) {
            struct Progress a = fresh(n), b;
            CHECK(!storage_save(&a, sizeof a), "cannot save %u after %d old records", n, old);
            rollback();
            CHECK(storage_load(&b, sizeof b) == STORAGE_OK && !memcmp(&a, &b, sizeof a),
                  "lost new attempt %u after %d old records", n, old);
        }
    }
    for (int cut = 0; cut <= 2 * STORAGE_SLOT_BYTES; cut++) {
        prepare(31);
        struct Progress a = fresh(1), b = fresh(2), readback;
        CHECK(!storage_save(&a, sizeof a), "initial write");
        board.bytes_until_power_fails = cut;
        storage_save(&b, sizeof b);
        board_start(0);
        CHECK(storage_load(&readback, sizeof readback) == STORAGE_OK &&
              (!memcmp(&readback, &a, sizeof a) || !memcmp(&readback, &b, sizeof b)),
              "power loss at byte %d", cut);
        CHECK(!storage_save(&b, sizeof b), "cannot retry at byte %d", cut);
        rollback();
    }
    prepare(16);
    memset(flash_sector(OTHER), 0x56, FM1_FLASH_SECTOR_BYTES);
    board_start(0);
    struct Progress a = fresh(3);
    CHECK(storage_save(&a, sizeof a) && !board.flash_erases && !board.flash_writes,
          "old course or project overwritten");
    rollback();
    prepare(32);
    board.unreadable_byte = FIRST * FM1_FLASH_SECTOR_BYTES;
    board.read_failures = -1;
    CHECK(storage_load(&a, sizeof a) == STORAGE_INCOMPLETE && storage_save(&a, sizeof a),
          "partial read permitted a write");
    board.read_failures = 0;
    rollback();
    return report("upgrade and rollback");
}
