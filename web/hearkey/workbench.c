/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * The Workbench asks for the values on the LCD that can be edited. HearKey-1 has none. It
 * names its texts instead, and workbench.js reads them to people who cannot see them.
 */
#include <string.h>

#include "hearkey/canvas.h"
#include "instrument.h"

/* The layout belongs to sdk/Simulator.js. An uneditable label has no track owner.
 * Use that part of its identity to report changes of color as well as text. */
struct Target {
    int32_t x, y, width, height, action, index, owner, unused;
    char text[32];
};

const void *groove_screen_web_targets(void)
{
    static struct Target targets[MAX_LABELS];
    const struct Label *labels = canvas_labels();
    for (int i = 0; i < canvas_label_count(); i++) {
        targets[i] = (struct Target){.x = labels[i].x, .y = labels[i].y,
                                     .width = label_width(&labels[i]),
                                     .height = label_height(&labels[i]), .index = i, .owner = labels[i].color};
        strcpy(targets[i].text, labels[i].text);
    }
    return targets;
}

unsigned groove_screen_web_target_count(void)
{
    return canvas_label_count();
}

unsigned groove_screen_web_context(void)
{
    return 0;
}

unsigned groove_screen_web_mask(void)
{
    return 0;
}

int groove_screen_web_adjust(unsigned context, unsigned action, unsigned index, unsigned owner,
                             int delta)
{
    (void)context;
    (void)action;
    (void)index;
    (void)owner;
    (void)delta;
    return -1;
}

void groove_screen_web_fine(unsigned fine)
{
    (void)fine;
}

const char *groove_screen_web_knobs(void)
{
    static const char no_names[128];
    return no_names;
}

unsigned groove_screen_web_first(void)
{
    return 0;
}

int groove_screen_web_step(unsigned step, unsigned toggle)
{
    (void)step;
    (void)toggle;
    return -1;
}

int groove_screen_open(unsigned page)
{
    (void)page;
    return 0;
}

int groove_screen_preset(unsigned slot)
{
    (void)slot;
    return -1;
}

unsigned groove_screen_preset_position(void)
{
    return 0;
}

void groove_screen_snapshot(uint8_t state[8])
{
    memset(state, 0, 8);
}

void groove_screen_tap(uint32_t now)
{
    (void)now;
}
