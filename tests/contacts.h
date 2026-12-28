/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Drive the real contact decoder on the silent board. Each changed contact
 * remains stable for one 10 ms control pass. The separate keyboard scan test
 * varies the edges within a pass and feeds the quadrature pins directly.
 */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#define FM1_SCAN_BARRIER() ((void)0)
#include "board/fm1_input.h"
#pragma GCC diagnostic pop

static void reset_contacts(void)
{
    memset(&fm1_in, 0, sizeof fm1_in);
    memset(fm1_in.phase, 255, sizeof fm1_in.phase);
}

static const volatile struct PanelEvents *scan_contacts(struct fm1_controls *state)
{
    /* The board delivers complete detents. A long jump may have several. */
    for (int i = 0; i < FM1_NENC; i++) {
        int count = state->encoders[i];
        while (count) {
            int step = count < 0 ? -1 : 1;
            fm1_record_event(FM1_NKEY + i, step);
            count -= step;
        }
    }
    /* Idle passes leave the debounced contacts exactly as they were. */
    unsigned ticks = PASS * TICKS_PER_MS;
    if (state->buttons != fm1_in.buttons || state->keys != fm1_in.notes) {
        memset(fm1_in.rows, 0, sizeof fm1_in.rows);
        for (int i = 0; i < FM1_NKEY; i++) {
            int down = i < BUTTONS ? state->buttons >> i : state->keys >> (i - BUTTONS);
            unsigned pin = fm1_key_pin[i];
            if (down & 1) fm1_in.rows[pin >> 4] |= 1U << (pin & 15);
        }
        while (ticks >= FM1_NCOL) {
            ticks -= FM1_NCOL;
            fm1_in.tick += FM1_NCOL;
            fm1_scan_decode();
        }
    }
    fm1_in.tick += ticks;
    state->keys = fm1_in.notes;
    state->buttons = fm1_in.buttons;
    return fm1_take_events();
}
