/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * An FM-1 without hardware. The test presses its keys and moves its clock, so hours of
 * practice take seconds. The board keeps what the program shows, sounds and saves.
 */
#ifndef HEARKEY_BOARD_H
#define HEARKEY_BOARD_H

#include <stdint.h>

#include "hearkey/canvas.h"
#include "hearkey/panel.h"
#include "hearkey/sound.h"
#include "hearkey/strikes.h"

enum { PITCHES = 128, SCREEN_SIZE = 240, MIDDLE_C = 60 };

/* A note that has begun. */
struct Tone {
    uint8_t track, pitch;
    uint32_t start, end; /* The end is zero while it sounds. */
};

enum { MAX_TONES = 1024 };

struct Board {
    uint32_t now;
    uint32_t lit_keys, lit_buttons;
    unsigned volume;
    int cue;                              /* The last chime or buzzer, or zero. */
    struct Key cue_key;
    int cue_steps_back;                   /* How often a key asked the cue to do so. */
    uint8_t programs[TRACKS], levels[TRACKS];
    uint8_t is_muted[TRACKS];
    uint8_t sounding[TRACKS][PITCHES];    /* How many hold the pitch. */
    uint8_t has_sounded[TRACKS][PITCHES]; /* Since forget_sounds. */
    struct Tone tones[MAX_TONES];         /* The same in their order. */
    int tone_count;
    uint16_t pixels[SCREEN_SIZE * SCREEN_SIZE];
    int refusals;                         /* So many bands the LCD will not take. */
    int flash_tries, flash_writes, flash_erases;
    int flash_bytes;
    int bytes_until_power_fails;          /* Negative while the power is on. */
    uint32_t unreadable_byte;
    int read_failures;                    /* Negative for a persistent error. */
};

extern struct Board board;

/* Switch on, with or without the memory of the last time. */
void board_start(int is_new);

void board_run(int milliseconds);

void hold_button(enum Button button);
void release_button(enum Button button);
void press_button(enum Button button);
void turn_knob(enum Knob knob, int steps);
void turn_volume(unsigned level);

/* Keys count from the lowest one of the panel. */
void hold_key(int key);
void set_keys(uint32_t keys);
void set_scanned_keys(uint32_t held, uint32_t buttons, const volatile struct PanelEvents *events);
void release_key(int key);

int sounding_notes(void);
void forget_sounds(void);

/* Find a label by the beginning of its text. */
const struct Label *find_label(const char *text);

/* The memory where the instrument keeps its projects and HearKey-1 its progress. */
uint8_t *flash_sector(int sector);

#endif
