/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* Eight RGB565 inks. Workbench also reads the four named signal colors. */
enum Color {
    PAPER = 0x0863,
    QUIET = 0x5b0f,
    FAINT = 0x8cf6,
    PITCH = 0xefbf,
    NUMBER = 0x86dd,
    ACCENT = 0x67b8,
    CAUTION = 0xfda9,
    LOVE = 0xfbd2,

    LINE = QUIET,
    LOCKED_FACE = QUIET,
    MUTED = FAINT,
    CONTROL = FAINT,
    BUTTON_FACE = FAINT,
    INK = PITCH
};
