/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "canvas.h"

#include <string.h>

#include "fm1.h"

enum {
    MARGIN = 12,
    BAND_HEIGHT = 16,
    BANDS = FM1_SCREEN_HEIGHT / BAND_HEIGHT,
#ifdef HEARKEY_SHORT_COURSE
    RULE_HEIGHT = CELL_HEIGHT,
#else
    RULE_HEIGHT = 1,
#endif
    GLYPH_COLUMNS = 5
};

static struct Label labels[MAX_LABELS];
static int label_count;
static uint32_t shown[BANDS]; /* What every band of the LCD holds, as a hash. */

/* Five columns of seven dots with the lowest bit at the top. */
static const uint8_t font[128][GLYPH_COLUMNS] = {
    [1] = {0x0e, 0x1f, 0x3e, 0x1f, 0x0e},   /* Heart */
    [2] = {0x0e, 0x11, 0x22, 0x11, 0x0e},   /* Empty heart */
#ifdef HEARKEY_SHORT_COURSE
    [3] = {0x38, 0x38, 0x38, 0x38, 0x38},   /* Earned segment */
    [4] = {0x38, 0x28, 0x28, 0x28, 0x38},   /* Current position */
    [5] = {0x10, 0x10, 0x10, 0x10, 0x10},   /* Remaining segment */
    [6] = {0x00, 0x3c, 0x24, 0x24, 0x3c},   /* Open position */
    [7] = {0x00, 0x3c, 0x3c, 0x3c, 0x3c},   /* Answered */
    [15] = {0x18, 0x7e, 0, 0x18, 0x7e},     /* Pair of listening pulses */
    [12] = {0x3c, 0, 0x7e, 0, 0x3c},        /* Hear this chord */
#else
    [3] = {0x1c, 0x1c, 0x1c},   /* Dot */
    [4] = {0x1c, 0x14, 0x1c},   /* Ring */
    [5] = {0x00, 0x08, 0x00},   /* Small dot */
    [6] = {0x40, 0x40, 0x40, 0x40, 0x40},   /* Blank */
    [7] = {0x20, 0x70, 0x70, 0x3f, 0x02},   /* Note */
#endif
    [8] = {0x7f, 0x3e, 0x1c, 0x08, 0x00},   /* Cursor */
    [11] = {0x7f, 0x71, 0x71, 0x71, 0x7f},  /* Lit key */
#ifndef HEARKEY_SHORT_COURSE
    [12] = {0x00, 0x08, 0x08},              /* Rest */
#endif
    [14] = {0x44, 0x44, 0x5f, 0x44, 0x44},  /* Plus or minus */
    ['&'] = {0x36, 0x49, 0x55, 0x22, 0x50},
    ['#'] = {0x14, 0x7f, 0x14, 0x7f, 0x14}, ['+'] = {0x08, 0x08, 0x3e, 0x08, 0x08},
    [','] = {0x00, 0x40, 0x20, 0x00, 0x00},
    ['-'] = {0x00, 0x08, 0x08, 0x08, 0x08}, ['/'] = {0x60, 0x18, 0x06, 0x01, 0x00},
    ['='] = {0x14, 0x14, 0x14, 0x14, 0x14},
    [':'] = {0x00, 0x00, 0x24, 0x00, 0x00}, ['~'] = {0x00, 0x7f, 0x28, 0x10, 0x00},
    ['0'] = {0x3e, 0x51, 0x49, 0x45, 0x3e}, ['1'] = {0x00, 0x42, 0x7f, 0x40, 0x00},
    ['2'] = {0x42, 0x61, 0x51, 0x49, 0x46}, ['3'] = {0x21, 0x41, 0x45, 0x4b, 0x31},
    ['4'] = {0x18, 0x14, 0x12, 0x7f, 0x10}, ['5'] = {0x27, 0x45, 0x45, 0x45, 0x39},
    ['6'] = {0x3c, 0x4a, 0x49, 0x49, 0x30}, ['7'] = {0x01, 0x71, 0x09, 0x05, 0x03},
    ['8'] = {0x36, 0x49, 0x49, 0x49, 0x36}, ['9'] = {0x06, 0x49, 0x49, 0x29, 0x1e},
    ['A'] = {0x7e, 0x11, 0x11, 0x11, 0x7e}, ['B'] = {0x7f, 0x49, 0x49, 0x49, 0x36},
    ['C'] = {0x3e, 0x41, 0x41, 0x41, 0x22}, ['D'] = {0x7f, 0x41, 0x41, 0x22, 0x1c},
    ['E'] = {0x7f, 0x49, 0x49, 0x49, 0x41}, ['F'] = {0x7f, 0x09, 0x09, 0x09, 0x01},
    ['G'] = {0x3e, 0x41, 0x49, 0x49, 0x7a}, ['H'] = {0x7f, 0x08, 0x08, 0x08, 0x7f},
    ['I'] = {0x00, 0x41, 0x7f, 0x41, 0x00}, ['J'] = {0x20, 0x40, 0x41, 0x3f, 0x01},
    ['K'] = {0x7f, 0x08, 0x14, 0x22, 0x41}, ['L'] = {0x7f, 0x40, 0x40, 0x40, 0x40},
    ['M'] = {0x7f, 0x02, 0x0c, 0x02, 0x7f}, ['N'] = {0x7f, 0x04, 0x08, 0x10, 0x7f},
    ['O'] = {0x3e, 0x41, 0x41, 0x41, 0x3e}, ['P'] = {0x7f, 0x09, 0x09, 0x09, 0x06},
    ['Q'] = {0x3e, 0x41, 0x51, 0x21, 0x5e}, ['R'] = {0x7f, 0x09, 0x19, 0x29, 0x46},
    ['S'] = {0x46, 0x49, 0x49, 0x49, 0x31}, ['T'] = {0x01, 0x01, 0x7f, 0x01, 0x01},
    ['U'] = {0x3f, 0x40, 0x40, 0x40, 0x3f}, ['V'] = {0x1f, 0x20, 0x40, 0x20, 0x1f},
    ['W'] = {0x3f, 0x40, 0x38, 0x40, 0x3f}, ['X'] = {0x63, 0x14, 0x08, 0x14, 0x63},
    ['Y'] = {0x07, 0x08, 0x70, 0x08, 0x07}, ['Z'] = {0x61, 0x51, 0x49, 0x45, 0x43},
    ['a'] = {0x20, 0x54, 0x54, 0x54, 0x78}, ['b'] = {0x7f, 0x48, 0x44, 0x44, 0x38},
    ['c'] = {0x38, 0x44, 0x44, 0x44, 0x20}, ['d'] = {0x38, 0x44, 0x44, 0x48, 0x7f},
    ['e'] = {0x38, 0x54, 0x54, 0x54, 0x18}, ['f'] = {0x08, 0x7e, 0x09, 0x01, 0x02},
    ['g'] = {0x0c, 0x52, 0x52, 0x52, 0x3e}, ['h'] = {0x7f, 0x08, 0x04, 0x04, 0x78},
    ['i'] = {0x00, 0x44, 0x7d, 0x40, 0x00}, ['j'] = {0x20, 0x40, 0x44, 0x3d, 0x00},
    ['k'] = {0x7f, 0x10, 0x28, 0x44, 0x00}, ['l'] = {0x00, 0x41, 0x7f, 0x40, 0x00},
    ['m'] = {0x7c, 0x04, 0x18, 0x04, 0x78}, ['n'] = {0x7c, 0x08, 0x04, 0x04, 0x78},
    ['o'] = {0x38, 0x44, 0x44, 0x44, 0x38},
#ifdef HEARKEY_SHORT_COURSE
    ['p'] = {0x7c, 0x14, 0x14, 0x14, 0x08},
#else
    ['p'] = {0x7e, 0x12, 0x12, 0x12, 0x0c},
#endif
    ['q'] = {0x0c, 0x12, 0x12, 0x14, 0x7e}, ['r'] = {0x7c, 0x08, 0x04, 0x04, 0x08},
    ['s'] = {0x48, 0x54, 0x54, 0x54, 0x20}, ['t'] = {0x04, 0x3f, 0x44, 0x40, 0x20},
    ['u'] = {0x3c, 0x40, 0x40, 0x20, 0x7c}, ['v'] = {0x1c, 0x20, 0x40, 0x20, 0x1c},
    ['w'] = {0x3c, 0x40, 0x30, 0x40, 0x3c}, ['x'] = {0x44, 0x28, 0x10, 0x28, 0x44},
    ['y'] = {0x0c, 0x50, 0x50, 0x50, 0x3c}, ['z'] = {0x44, 0x64, 0x54, 0x4c, 0x44},
};

void canvas_init(void)
{
    fm1_screen_init();
    memset(shown, 0, sizeof shown);
}

void canvas_clear(void)
{
    label_count = 0;
}

static struct Label *add_label(int x, int y, enum Color color)
{
    static struct Label surplus;
    struct Label *label = label_count < MAX_LABELS ? &labels[label_count++] : &surplus;
    *label = (struct Label){.x = x, .y = y, .color = color, .scale = 1};
    return label;
}

int canvas_width(const char *text)
{
#ifndef HEARKEY_SHORT_COURSE
    if (!strcmp(text, DOT) || !strcmp(text, RING) || !strcmp(text, SMALL_DOT)) return 8;
    if (!strcmp(text, REST)) return CELL_WIDTH / 2;
#endif
    return CELL_WIDTH * (int)strlen(text);
}

int label_width(const struct Label *label)
{
#ifdef HEARKEY_SHORT_COURSE
    if (!label->text[0]) return FM1_SCREEN_WIDTH - MARGIN - label->x;
    if (label->legend == GESTURE_HOLD || label->legend == GESTURE_TAP) return GESTURE_WIDTH;
    if (label->legend == UNSAVED) return WARNING_WIDTH;
    if (label->legend) return LEGEND_WIDTH;
#endif
    return canvas_width(label->text) * label->scale;
}

int label_height(const struct Label *label)
{
    if (!label->text[0]) return RULE_HEIGHT;
    return CELL_HEIGHT * label->scale;
}

int canvas_text(int x, int y, enum Color color, const char *text)
{
    return canvas_scaled(x, y, color, text, 1);
}

int canvas_scaled(int x, int y, enum Color color, const char *text, int scale)
{
    int length = strlen(text), room = ((int)FM1_SCREEN_WIDTH - x) / (CELL_WIDTH * scale);
    if (room > MAX_COLUMNS) room = MAX_COLUMNS;
    if (length > room) length = room;
    if (length <= 0) return x;
    struct Label *label = add_label(x, y, color);
    label->scale = scale;
    memcpy(label->text, text, length);
    return x + label_width(label);
}

int canvas_control(int x, int y, enum Color color, enum Legend legend)
{
    static const char *const names[] = {
        [KEY_SEL] = "SEL", [KEY_PLAY] = "PLAY", [KEY_SELECT] = "SELECT",
        [KEY_HOME] = "HOME", [KEY_KNOB_1] = "KNOB 1",
        [GESTURE_HOLD] = "Hold:", [GESTURE_TAP] = "Tap:", [UNSAVED] = "Unsaved"
    };
#ifdef HEARKEY_SHORT_COURSE
    struct Label *label = add_label(x, y, color);
    label->legend = legend;
    strcpy(label->text, names[legend]);
    return x + label_width(label);
#else
    return canvas_text(x, y, color, names[legend]);
#endif
}

void canvas_rule(int y)
{
    add_label(MARGIN, y, LINE);
}

#ifdef HEARKEY_SHORT_COURSE
/* The short course has a character display. A location only contains
 * a code and two color attributes. The label list is its spoken transcript. */
enum { GLYPH_WIDTH = CELL_WIDTH / DOT_SIZE, LEGEND_CELLS = WARNING_WIDTH / CELL_WIDTH };
_Static_assert(COLUMNS * CELL_WIDTH == FM1_SCREEN_WIDTH && ROWS * CELL_HEIGHT == FM1_SCREEN_HEIGHT &&
               CELL_HEIGHT == BAND_HEIGHT, "character geometry must cover the panel");
struct Cell {
    uint16_t code, ink, paper;
};
static struct Cell screen[ROWS][COLUMNS];

static int is_button(int legend)
{
    return legend == KEY_SEL || legend == KEY_PLAY || legend == KEY_HOME;
}

/* The same five-row lettering on switches and dials. N uses the column
 * saved by the numeral 1. Each four-letter name spans fifteen dots. */
static const uint8_t knob[] = {0x1c,0x3e,0x7f,0x77,0x7b,0x3c,0x1c,0,0};
enum { BAR = 128, LEGENDS, LARGE = 256, BANK = 128 };
static const uint8_t legends[][WARNING_WIDTH / DOT_SIZE] = {
    [KEY_SEL]    = { [6] = 0x17,0x15,0x1d,0, 0x1f,0x15,0x11,0, 0x1f,0x10,0x10 },
    [KEY_PLAY]   = { [4] = 0x1f,0x05,0x02,0, 0x1f,0x10,0x10,0, 0x1e,0x05,0x1e,0, 0x03,0x1c,0x03 },
    [KEY_HOME]   = { [4] = 0x1f,0x04,0x1f,0, 0x0e,0x11,0x0e,0, 0x1f,0x02,0x1f,0, 0x1f,0x15,0x11 },
    [KEY_SELECT] = { 0x17,0x15,0x1d,0, 0x1f,0x15,0x11,0, 0x1f,0x10,0x10,0, 0x1f,0x15,0x11 }, /* SELE */
    [KEY_KNOB_1] = { 0x1f,0x04,0x1b,0, 0x1f,0x02,0x04,0x1f,0, 0x0e,0x11,0x0e,0, 0x02,0x1f }, /* KNO1 */
    [GESTURE_HOLD] = { [1] = 0x1f,0x04,0x1f,0, 0x0e,0x11,0x0e,0, 0x1f,0x10,0x10,0, 0x1f,0x11,0x0e },
    [GESTURE_TAP]  = { [3] = 0x01,0x1f,0x01,0, 0x1e,0x05,0x1e,0, 0x1f,0x05,0x02 },
    [UNSAVED] = { [1] = 0x0f,0x10,0x0f,0, 0x1f,0x02,0x04,0x1f,0, 0x17,0x15,0x1d,0,
                  0x1e,0x05,0x1e,0, 0x07,0x18,0x07,0, 0x1f,0x15,0x11,0, 0x1f,0x11,0x0e }
};

/* Font data is column-major. Bit zero is the top dot. The four banks at
 * LARGE hold the quarters of the same double-size characters. */
static unsigned column_bits(int code, int col)
{
    if (code == BAR) return 0x08;
    if (code >= LEGENDS && code < LARGE) {
        int index = code - LEGENDS;
        int legend = index / LEGEND_CELLS;
        int x = index % LEGEND_CELLS * GLYPH_WIDTH + col;
        if (legend == KEY_SELECT || legend == KEY_KNOB_1) {
            if (x < (int)sizeof knob) return knob[x];
            return legends[legend][x - sizeof knob] << 1;
        }
        if (!is_button(legend)) return legends[legend][x] << 1;
        int face = x == 0 || x == LEGEND_WIDTH / DOT_SIZE - 1 ? 0x3e : 0x7f;
        return face ^ (legends[legend][x] << 1);
    }
    if (code < LARGE) return col < GLYPH_COLUMNS ? font[code][col] : 0;
    int quarter = (code - LARGE) / BANK;
    int x = ((quarter % 2) * GLYPH_WIDTH + col) / 2;
    if (x >= GLYPH_COLUMNS) return 0;
    int bits = font[code % BANK][x] >> (4 * (quarter / 2));
    return (bits & 1) * 3 + (bits & 2) * 6 + (bits & 4) * 12 + (bits & 8) * 24;
}

static void compose_screen(void)
{
    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < COLUMNS; x++)
            screen[y][x] = (struct Cell){' ', INK, PAPER};
    for (int i = 0; i < label_count; i++) {
        const struct Label *a = &labels[i];
        int ink = a->color;
        if (is_button(a->legend)) ink = ink == QUIET ? LOCKED_FACE : BUTTON_FACE;
        int col = a->x / CELL_WIDTH, row = a->y / CELL_HEIGHT;
        int w = label_width(a) / CELL_WIDTH, h = label_height(a) / CELL_HEIGHT;
        if (col + w > COLUMNS || row + h > ROWS) continue;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int code;
                if (!a->text[0]) code = BAR;
                else if (a->legend) code = LEGENDS + a->legend * LEGEND_CELLS + x;
                else if (a->scale == 2)
                    code = LARGE + (y * 2 + x % 2) * BANK + a->text[x / 2];
                else code = a->text[x];
                screen[row + y][col + x] = (struct Cell){code, ink, PAPER};
            }
    }
}

static uint32_t hash_band(int band)
{
    uint32_t hash = 2166136261U;
    const uint8_t *bytes = (const uint8_t *)screen[band];
    for (unsigned i = 0; i < sizeof screen[band]; i++) hash = (hash ^ bytes[i]) * 16777619U;
    return hash;
}

static int send_band(int band)
{
    static uint16_t pixels[FM1_SCREEN_WIDTH * CELL_HEIGHT];
    for (int x = 0; x < COLUMNS; x++) {
        struct Cell cell = screen[band][x];
        for (int col = 0; col < GLYPH_WIDTH; col++) {
            unsigned bits = column_bits(cell.code, col);
            for (int bit = 0; bit < 8; bit++) {
                uint16_t *p = pixels + bit * DOT_SIZE * FM1_SCREEN_WIDTH + x * CELL_WIDTH + col * DOT_SIZE;
                uint16_t color = bits & (1 << bit) ? cell.ink : cell.paper;
                p[0] = p[1] = p[FM1_SCREEN_WIDTH] = p[FM1_SCREEN_WIDTH + 1] = color;
            }
        }
    }
    return fm1_screen_blit(0, band * CELL_HEIGHT, FM1_SCREEN_WIDTH, CELL_HEIGHT,
                           pixels, FM1_SCREEN_WIDTH * CELL_HEIGHT);
}
#else
static int is_in_band(const struct Label *label, int band)
{
    int top = band * BAND_HEIGHT;
    return label->y < top + BAND_HEIGHT && label->y + label_height(label) > top;
}

static uint32_t hash_band(int band)
{
    uint32_t hash = 2166136261U;
    for (int i = 0; i < label_count; i++) {
        if (!is_in_band(&labels[i], band)) continue;
        const uint8_t *bytes = (const uint8_t *)&labels[i];
        for (unsigned j = 0; j < sizeof labels[i]; j++) hash = (hash ^ bytes[j]) * 16777619U;
    }
    return hash;
}

static void paint_rule(uint16_t *row)
{
    for (int x = MARGIN; x < (int)FM1_SCREEN_WIDTH - MARGIN; x++) row[x] = LINE;
}

static void paint_text(uint16_t *row, const struct Label *label, int line)
{
    uint16_t *cell = row + label->x;
    int dot = 2 * label->scale;
    for (const char *c = label->text; *c; c++, cell += (GLYPH_COLUMNS + 1) * dot)
        for (int x = 0; x < GLYPH_COLUMNS; x++)
            if (font[*c & 127][x] >> (line / dot) & 1)
                for (int i = 0; i < dot; i++) cell[x * dot + i] = label->color;
}

static void paint_label(uint16_t *pixels, const struct Label *label, int top)
{
    int height = label_height(label);
    for (int line = 0; line < height; line++) {
        int y = label->y + line - top;
        if (y < 0 || y >= BAND_HEIGHT) continue;
        uint16_t *row = pixels + y * FM1_SCREEN_WIDTH;
        if (label->text[0]) paint_text(row, label, line);
        else paint_rule(row);
    }
}

static int send_band(int band)
{
    static uint16_t pixels[FM1_SCREEN_WIDTH * BAND_HEIGHT];
    enum { PIXELS = sizeof pixels / sizeof *pixels };
    int top = band * BAND_HEIGHT;
    for (int i = 0; i < PIXELS; i++) pixels[i] = PAPER;
    for (int i = 0; i < label_count; i++)
        if (is_in_band(&labels[i], band)) paint_label(pixels, &labels[i], top);
    return fm1_screen_blit(0, top, FM1_SCREEN_WIDTH, BAND_HEIGHT, pixels, PIXELS);
}

#endif

/* A band that the LCD refuses is sent again the next time. */
int canvas_show(void)
{
#ifdef HEARKEY_SHORT_COURSE
    compose_screen();
#endif
    int complete = 1;
    for (int band = 0; band < BANDS; band++) {
        uint32_t hash = hash_band(band);
        if (hash == shown[band]) continue;
        if (send_band(band)) complete = 0;
        else shown[band] = hash;
    }
    return complete;
}

const struct Label *canvas_labels(void)
{
    return labels;
}

int canvas_label_count(void)
{
    return label_count;
}
