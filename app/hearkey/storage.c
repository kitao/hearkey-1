/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "storage.h"

#include <string.h>

#include "fm1.h"
#include "instrument.h"

/* The instrument keeps one project in each of the sectors 0 to 15. HearKey-1 borrows two
 * that are among the last to be used. A sector that holds a project is never written. */
enum {
    FIRST_SECTOR = 13,
    SECTORS = 2,
    SLOTS = FM1_FLASH_SECTOR_BYTES / STORAGE_SLOT_BYTES
};

/* "EAR3", the mark of earlier versions. With another one their sectors would look like
 * those of a project. */
#define MAGIC 0x33524145U
#define ERASED 0xffffffffU

struct Slot {
    uint32_t magic, size, generation, checksum;
    uint8_t payload[STORAGE_RECORD_BYTES];
};
_Static_assert(sizeof(struct Slot) == STORAGE_SLOT_BYTES, "a slot has no padding");

/* The newest copy, and the sector that the next one goes to. */
static uint32_t generation;
static int newest_sector, next_sector;
static int free_slot[SECTORS]; /* Equals SLOTS when the sector is full. */
static int is_ours[SECTORS];

static uint32_t slot_address(int sector, int slot)
{
    return (uint32_t)(FIRST_SECTOR + sector) * FM1_FLASH_SECTOR_BYTES + slot * STORAGE_SLOT_BYTES;
}

static uint32_t checksum(const struct Slot *slot)
{
    uint32_t sum = groove_crc32(~0U, &slot->generation, sizeof slot->generation);
    return ~groove_crc32(sum, slot->payload, slot->size);
}

static int is_erased(const struct Slot *slot, unsigned start)
{
    const uint8_t *bytes = (const uint8_t *)slot;
    for (unsigned i = start; i < sizeof *slot; i++)
        if (bytes[i] != 0xff) return 0;
    return 1;
}

/* The second half of a former 512-byte slot was filled with zeroes. Power
 * could fail anywhere in that padding, leaving the rest erased. */
static int is_old_padding(const struct Slot *slot)
{
    const uint8_t *bytes = (const uint8_t *)slot;
    unsigned written = 0;
    while (written < sizeof *slot && !bytes[written]) written++;
    return written && is_erased(slot, written);
}

static int scan_sector(int sector, void *record, size_t size, int *found)
{
    static struct Slot slot;
    int after_record = 0, recognized = 1, complete = 1;
    is_ours[sector] = free_slot[sector] = 0;
    for (int i = 0; i < SLOTS; i++) {
        uint32_t address = slot_address(sector, i);
        if (fm1_flash_read(address, &slot, sizeof slot) &&
            fm1_flash_read(address, &slot, sizeof slot)) {
            complete = after_record = 0;
            continue;
        }
        int padding = i % 2 && after_record && is_old_padding(&slot);
        after_record = slot.magic == MAGIC;
        /* A write that failed may have left a gap in front of newer copies. */
        if (slot.magic == ERASED && is_erased(&slot, sizeof slot.magic)) continue;
        free_slot[sector] = i + 1;
        if (padding) continue;
        if (slot.magic != MAGIC) {
            /* A cut-short mark leaves only some bits cleared and no payload. */
            if ((slot.magic & MAGIC) == MAGIC && is_erased(&slot, sizeof slot.magic)) continue;
            /* Protect the sector but keep looking for a newer intact copy. */
            recognized = 0;
            continue;
        }
        int is_intact = slot.size == size && slot.checksum == checksum(&slot);
        if (!is_intact || (*found && (int32_t)(slot.generation - generation) <= 0)) continue;
        memcpy(record, slot.payload, size);
        generation = slot.generation;
        newest_sector = sector;
        *found = 1;
    }
    is_ours[sector] = recognized;
    return complete;
}

int storage_load(void *record, size_t size)
{
    int found = 0;
    if (size > STORAGE_RECORD_BYTES) return STORAGE_INCOMPLETE;
    generation = 0;
    newest_sector = 0;
    int complete = 1;
    for (int sector = 0; sector < SECTORS; sector++)
        if (!scan_sector(sector, record, size, &found)) complete = 0;
    if (!complete) {
        /* Even a write to the other sector could be older than the missing copy. */
        memset(is_ours, 0, sizeof is_ours);
        return STORAGE_INCOMPLETE;
    }
    if (!is_ours[newest_sector]) newest_sector = !newest_sector;
    next_sector = newest_sector;
    return found ? STORAGE_OK : STORAGE_EMPTY;
}

/* When a sector is full, erase the one without the newest copy, so that copy survives however
 * many writes fail. If the other one holds a project, the copy is lost until the next write is
 * complete. */
static int make_room(void)
{
    if (free_slot[next_sector] < SLOTS) return 0;
    next_sector = is_ours[!newest_sector] ? !newest_sector : newest_sector;
    if (free_slot[next_sector] < SLOTS) return 0;
    if (fm1_flash_erase(slot_address(next_sector, 0))) return -1;
    free_slot[next_sector] = 0;
    return 0;
}

int storage_save(const void *record, size_t size)
{
    static struct Slot slot;
    if (size > STORAGE_RECORD_BYTES || !is_ours[next_sector] || make_room()) return -1;
    slot = (struct Slot){.magic = MAGIC, .size = size, .generation = ++generation};
    memcpy(slot.payload, record, size);
    slot.checksum = checksum(&slot);
    uint32_t address = slot_address(next_sector, free_slot[next_sector]++);
    if (fm1_flash_write(address, &slot, sizeof slot)) return -1;
    newest_sector = next_sector;
    return 0;
}
