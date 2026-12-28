/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * The FM-1 scans the contacts several times between reads of the controls.
 */
#ifndef HEARKEY_STRIKES_H
#define HEARKEY_STRIKES_H

#include <stdint.h>

enum { MAX_EVENTS = 128 };

struct PanelEvent {
    uint32_t tick;     /* Timer ticks since startup, modulo 2^32. */
    uint8_t control;   /* Buttons, then keys, then encoders in panel order. */
    int8_t change;     /* Button down or up, key down, or signed dial steps. */
};

struct PanelEvents {
    uint32_t tick;     /* Time of the read. */
    uint8_t count;
    struct PanelEvent events[MAX_EVENTS];
};

/* The completed list belongs to the control task until its next read.
 * The Workbench supplies the current controls directly, without a scanner. */
#ifdef FM1_OPEN_WEB
enum { TICKS_PER_MS = 1 };
static inline const volatile struct PanelEvents *panel_events(void) { return 0; }
#else
enum { TICKS_PER_MS = 10 };
const volatile struct PanelEvents *panel_events(void);
#endif

/* Only controls without a scanner need a timestamp from the board clock. */
static inline uint32_t panel_ticks(uint32_t milliseconds)
{
    return milliseconds * TICKS_PER_MS;
}

#endif
