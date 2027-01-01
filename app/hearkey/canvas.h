/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Puts labels on the LCD. Every frame is drawn from scratch, and only the bands of the
 * LCD that have changed are sent.
 */
#ifndef HEARKEY_CANVAS_H
#define HEARKEY_CANVAS_H

#include <stdint.h>

#ifdef HEARKEY_SHORT_COURSE
enum { COLUMNS = 20, ROWS = 15, DOT_SIZE = 2, CELL_HEIGHT = 8 * DOT_SIZE };
#else
enum { CELL_HEIGHT = 14 };
#endif
enum { CELL_WIDTH = 12, MAX_COLUMNS = 19, MAX_LABELS = 64 };

/* RGB565. */
#ifdef HEARKEY_SHORT_COURSE
#include "study_colors.h"
#else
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

#endif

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
#define REST "\14" /* A chord for listening only. */
#define REST_PAIR "\17" /* Two adjacent listening chords in a full row. */
#define PLUS_MINUS "\16"

/* The panel's legends are single pictures with a spoken name. */
enum Legend { NO_LEGEND, KEY_SEL, KEY_PLAY, KEY_SELECT, KEY_HOME, KEY_KNOB_1, GESTURE_HOLD, GESTURE_TAP, UNSAVED };
enum { LEGEND_WIDTH = 4 * CELL_WIDTH, GESTURE_WIDTH = 3 * CELL_WIDTH, WARNING_WIDTH = 5 * CELL_WIDTH };

/* A label without text is a rule. */
struct Label {
    uint8_t x, y;
    uint16_t color;
    uint8_t scale, legend;
    char text[MAX_COLUMNS + 1];
};

void canvas_init(void);

/* Begin a new frame. */
void canvas_clear(void);
int label_width(const struct Label *label);
int label_height(const struct Label *label);

/* Text that reaches the right edge is cut off there. Returns where it ends. */
int canvas_scaled(int x, int y, enum Color color, const char *text, int scale);
int canvas_text(int x, int y, enum Color color, const char *text);
int canvas_width(const char *text);
int canvas_control(int x, int y, enum Color color, enum Legend legend);

/* A thin line across the screen. */
void canvas_rule(int y);

/* True once the LCD has accepted every band of this frame. */
int canvas_show(void);

/* What the screen says, for people who cannot see it. */
const struct Label *canvas_labels(void);
int canvas_label_count(void);

#endif
