/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Puts labels on the LCD. Every frame is drawn from scratch, and only the bands of the
 * LCD that have changed are sent.
 */
#ifndef HEARKEY_CANVAS_H
#define HEARKEY_CANVAS_H

#include <stdint.h>

enum { CELL_WIDTH = 12, CELL_HEIGHT = 14, MAX_COLUMNS = 19, MAX_LABELS = 64 };

/* RGB565. */
enum Color {
    PAPER = 0x0862,
    LINE = 0x3188,
    QUIET = 0x6b4d,
    FAINT = 0x8410,
    MUTED = 0xb596,
    INK = 0xe71a,
    NUMBER = 0xff12,  /* Lesson numbers. */
    ACCENT = 0x8f16,  /* Right answers. */
    CAUTION = 0xf60e, /* Mistakes. */
    CONTROL = 0x76df, /* The names of buttons and knobs. */
    PITCH = 0xc5be,
    LOVE = 0xfb0d     /* Hearts. */
};

/* Pictures are characters of the font. A flat is drawn for "~". */
#define HEART "\1"
#define EMPTY_HEART "\2"
#define DOT "\3"
#define RING "\4"
#define SMALL_DOT "\5"
#define BLANK "\6"
#define NOTE "\7"
#define CURSOR "\10"
#define LIT_KEY "\13"
#define REST "\14" /* Half as wide as the others. */
#define PLUS_MINUS "\16"

/* A label without text is a rule. */
struct Label {
    uint8_t x, y;
    uint16_t color;
    char text[MAX_COLUMNS + 1];
};

void canvas_init(void);

/* Begin a new frame. */
void canvas_clear(void);

/* Text that reaches the right edge is cut off there. Returns where it ends. */
int canvas_text(int x, int y, enum Color color, const char *text);
int canvas_width(const char *text);

/* A thin line across the screen. */
void canvas_rule(int y);

/* True once the LCD has accepted every band of this frame. */
int canvas_show(void);

/* What the screen says, for people who cannot see it. */
const struct Label *canvas_labels(void);
int canvas_label_count(void);

#endif
