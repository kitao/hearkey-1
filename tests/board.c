/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "board.h"

#include <assert.h>
#include <string.h>

#include "fm1.h"
#include "fm_patch.h"
#include "hearkey/cues.h"
#include "instrument.h"

enum { PASS = 10, FLASH_SIZE = 64 * FM1_FLASH_SECTOR_BYTES };

#ifdef TEST_SCANNER
#include "contacts.h"
#endif

struct Board board;
static struct fm1_controls controls;
static const volatile struct PanelEvents *scanned;
static uint8_t flash[FLASH_SIZE];

/* The side of the test. */

void board_start(int is_new)
{
    enum { FIRST_MUTED = 5 }; /* As the instrument starts. */
    if (is_new) memset(flash, 0xff, sizeof flash);
    memset(&controls, 0, sizeof controls);
    board = (struct Board){.now = board.now, .bytes_until_power_fails = -1};
    for (int track = FIRST_MUTED; track < TRACKS; track++) board.is_muted[track] = 1;
    groove_screen_init();
    groove_screen_control();
}

void board_run(int milliseconds)
{
    for (int time = 0; time < milliseconds; time += PASS) {
        board.now += PASS;
        groove_screen_control();
    }
}

void hold_button(enum Button button)
{
    controls.buttons |= 1U << button;
    board_run(PASS);
}

void release_button(enum Button button)
{
    controls.buttons &= ~(1U << button);
    board_run(PASS);
}

void press_button(enum Button button)
{
    hold_button(button);
    release_button(button);
}

void turn_knob(enum Knob knob, int steps)
{
    controls.encoders[knob] = steps;
    board_run(PASS);
}

void turn_volume(unsigned level)
{
    controls.knob = level;
    board_run(PASS);
}

void set_keys(uint32_t keys)
{
    controls.keys = keys;
    board_run(PASS);
}

void set_scanned_keys(uint32_t held, uint32_t buttons, const volatile struct PanelEvents *events)
{
    controls.buttons = buttons;
    scanned = events;
    set_keys(held);
    scanned = NULL;
}

const volatile struct PanelEvents *panel_events(void)
{
    return scanned;
}

void hold_key(int key)
{
    set_keys(controls.keys | (1U << key));
}

void release_key(int key)
{
    set_keys(controls.keys & ~(1U << key));
}

int sounding_notes(void)
{
    int count = 0;
    for (int track = 0; track < TRACKS; track++)
        for (int pitch = 0; pitch < PITCHES; pitch++) count += board.sounding[track][pitch];
    return count;
}

void forget_sounds(void)
{
    memset(board.has_sounded, 0, sizeof board.has_sounded);
    board.tone_count = 0;
}

const struct Label *find_label(const char *text)
{
    const struct Label *labels = canvas_labels();
    int count = canvas_label_count();
    size_t length = strlen(text);
    for (int i = 0; i < count; i++)
        if ((!length || labels[i].text[0] == text[0]) && !strncmp(labels[i].text, text, length))
            return &labels[i];
    return NULL;
}

/* The side of the program: panel and screen. */

uint32_t fm1_millis(void)
{
    return board.now;
}

void fm1_controls_init(void)
{
#ifdef TEST_SCANNER
    reset_contacts();
#endif
}

void fm1_controls_read(struct fm1_controls *state)
{
    *state = controls;
#ifdef TEST_SCANNER
    scanned = scan_contacts(state);
#endif
    memset(controls.encoders, 0, sizeof controls.encoders);
}

void fm1_led_set(unsigned lamp, int on)
{
    uint32_t *lamps = lamp < BUTTONS ? &board.lit_buttons : &board.lit_keys;
    uint32_t bit = 1U << (lamp < BUTTONS ? lamp : lamp - BUTTONS);
    *lamps = on ? *lamps | bit : *lamps & ~bit;
}

void fm1_screen_init(void)
{
}

#ifdef HEARKEY_SHORT_COURSE
static int display_ink(uint16_t value)
{
    return value == PAPER || value == QUIET || value == FAINT || value == PITCH ||
           value == NUMBER || value == ACCENT || value == LOVE || value == CAUTION;
}
#endif

int fm1_screen_blit(unsigned x, unsigned y, unsigned width, unsigned height,
                    const uint16_t *pixels, size_t count)
{
    if (x + width > SCREEN_SIZE || y + height > SCREEN_SIZE || count < width * height) return -1;
    if (board.refusals) return board.refusals--, -1;
#ifdef HEARKEY_SHORT_COURSE
    assert(x % 12 == 0 && y % 16 == 0 && width % 12 == 0 && height % 16 == 0);
    for (unsigned top = 0; top < height; top += 16) {
        for (unsigned left = 0; left < width; left += 12) {
            uint16_t first = pixels[top * width + left], second = first;
            for (unsigned row = top; row < top + 16; row += 2) {
                const uint16_t *line = pixels + row * width + left;
                assert(!memcmp(line, line + width, 12 * sizeof *line));
                for (unsigned col = 0; col < 12; col += 2) {
                    assert(line[col] == line[col + 1]);
                    if (line[col] != first && second == first) second = line[col];
                    assert(line[col] == first || line[col] == second);
                }
            }
            assert(display_ink(first) && display_ink(second));
        }
    }
#endif
    for (unsigned row = 0; row < height; row++)
        memcpy(&board.pixels[(y + row) * SCREEN_SIZE + x], &pixels[row * width], 2 * width);
    return 0;
}

/* Sound. Like the synthesizer, the board counts who holds a pitch. */

static void begin_tone(int track, int pitch)
{
    board.sounding[track][pitch]++;
    board.has_sounded[track][pitch] = 1;
    if (board.tone_count < MAX_TONES)
        board.tones[board.tone_count++] =
            (struct Tone){.track = track, .pitch = pitch, .start = board.now};
}

static void end_tone(int track, int pitch)
{
    int i = board.tone_count - 1;
    if (board.sounding[track][pitch]) board.sounding[track][pitch]--;
    while (i >= 0 && (board.tones[i].track != track || board.tones[i].pitch != pitch)) i--;
    if (i >= 0 && !board.tones[i].end) board.tones[i].end = board.now;
}

int groove_midi_local(const uint8_t *message, size_t bytes)
{
    enum { NOTE_OFF = 8, NOTE_ON = 9, CONTROL_CHANGE = 11, CHANNEL_VOLUME = 7 };
    int kind = message[0] >> 4, track = message[0] & 15, pitch = message[1];
    if (bytes != 3 || track >= TRACKS) return -1;
    if (kind == NOTE_ON && !board.is_muted[track]) {
        begin_tone(track, pitch);
    } else if (kind == NOTE_OFF) {
        end_tone(track, pitch);
    } else if (kind == CONTROL_CHANGE && message[1] == CHANNEL_VOLUME) {
        board.levels[track] = message[2];
    }
    return 0;
}

unsigned groove_midi_input_channel(unsigned track)
{
    return track;
}

unsigned groove_source_type(unsigned track)
{
    (void)track;
    return GROOVE_DX7;
}

int groove_source_set(unsigned track, unsigned source)
{
    (void)track;
    (void)source;
    return 0;
}

void groove_get_view(unsigned track, unsigned step, struct groove_view *view)
{
    (void)step;
    *view = (struct groove_view){.type = GROOVE_DX7, .muted = board.is_muted[track]};
}

void groove_mix_toggle(unsigned track, int solo)
{
    if (!solo) board.is_muted[track] ^= 1;
}

void groove_fm_factory(uint8_t patch[156], unsigned program)
{
    memset(patch, program, 156); /* The board knows the sound by its number. */
}

int groove_fm_import(unsigned track, const uint8_t patch[156])
{
    board.programs[track] = patch[0];
    return 0;
}

int groove_master_update(unsigned level)
{
    board.volume = level;
    return 0;
}

void cue_start(enum Cue cue)
{
    board.cue = cue;
}

void cue_set_key(struct Key key)
{
    board.cue_key = key;
}

void cue_step_back(void)
{
    board.cue_steps_back++;
}

/* Flash memory. Erased bits are ones, and writing can only clear them. */

uint8_t *flash_sector(int sector)
{
    return &flash[sector * FM1_FLASH_SECTOR_BYTES];
}

int fm1_flash_read(uint32_t at, void *data, size_t bytes)
{
    if (at + bytes > FLASH_SIZE) return -1;
    if (board.read_failures && board.unreadable_byte >= at && board.unreadable_byte < at + bytes) {
        if (board.read_failures < 0) return FM1_FLASH_IO;
        board.read_failures--;
        return FM1_FLASH_BUSY;
    }
    memcpy(data, flash + at, bytes);
    return 0;
}

int fm1_flash_write(uint32_t at, const void *data, size_t bytes)
{
    const uint8_t *source = data;
    if (at + bytes > FLASH_SIZE) return -1;
    board.flash_tries++;
    for (size_t i = 0; i < bytes; i++) {
        if (!board.bytes_until_power_fails) return -1;
        if (board.bytes_until_power_fails > 0) board.bytes_until_power_fails--;
        flash[at + i] &= source[i];
        if (flash[at + i] != source[i]) return -1;
    }
    board.flash_writes++;
    board.flash_bytes += bytes;
    return 0;
}

int fm1_flash_erase(uint32_t at)
{
    if (at % FM1_FLASH_SECTOR_BYTES || at >= FLASH_SIZE) return -1;
    if (!board.bytes_until_power_fails) return -1;
    memset(flash + at, 0xff, FM1_FLASH_SECTOR_BYTES);
    board.flash_erases++;
    return 0;
}

uint32_t groove_crc32(uint32_t sum, const void *data, unsigned bytes)
{
    const uint8_t *byte = data;
    while (bytes--) {
        sum ^= *byte++;
        for (int bit = 0; bit < 8; bit++) sum = sum >> 1 ^ (sum & 1 ? 0xedb88320U : 0);
    }
    return sum;
}
