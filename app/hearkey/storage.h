/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Keeps the newest copy of one record in two sectors of the flash memory. An interrupted
 * write leaves the copy before it in place. Only where the instrument needs one of the
 * sectors for a project, the other one has to be erased before it can go on.
 */
#ifndef HEARKEY_STORAGE_H
#define HEARKEY_STORAGE_H

#include <stddef.h>

enum { STORAGE_SLOT_BYTES = 256, STORAGE_RECORD_BYTES = STORAGE_SLOT_BYTES - 16 };

/* An incomplete scan leaves the newest readable copy, if any, in record.
 * Only a complete scan can establish the next generation for saving. */
enum { STORAGE_OK, STORAGE_EMPTY, STORAGE_INCOMPLETE };
int storage_load(void *record, size_t size);
/* Zero means success. */
int storage_save(const void *record, size_t size);

#endif
