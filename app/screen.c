/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * The way from the instrument into HearKey-1. Reads the keys, buttons and knobs of the
 * panel, lights its lamps and draws the LCD.
 */
#include <string.h>

#include "fm1.h"
#include "hearkey/cues.h"
#include "hearkey/panel.h"
#include "hearkey/performance.h"
#include "hearkey/sound.h"
#include "hearkey/strikes.h"
#include "hearkey/view.h"
#include "instrument.h"

enum {
    SHORTEST_KEY = 24  /* A tap may end before the audio takes notice of it. */
};

static struct Trainer trainer;

static uint32_t keys_down, buttons_down;

/* The keys that sound, with their pitches and the time of their attack. */
static uint32_t sounding_keys;
static uint8_t sounding_pitches[KEYS];
static uint32_t struck_at[KEYS];

/* Grading is immediate. Two buffered melody notes need distinct attacks on the
 * keyboard track, even if the control task first sees them in the same pass. */
struct Tap { uint8_t key, pitch, separate; };
static struct Tap waiting[MAX_EVENTS];
static unsigned first_tap, tap_count;
static uint32_t last_tap;
/* The last graded stroke can still be queued when the learner pauses. */
static int queued_answer, sounding_answer, ending_key;

/* A change can occur between two events in one panel read. */
static int was_browsing, was_question_open;

/* The pitch that SEL sounds, or zero. */
static int sounding_reference;
static uint32_t reference_at;
static struct Instrument reference_sound;

/* PLAY went down on a lesson that can be resumed. */
static int is_play_held;
static uint32_t play_tick;

static int is_set(uint32_t bits, int i)
{
    return bits >> i & 1;
}

static void silence_key(int key)
{
    if (!is_set(sounding_keys, key)) return;
    sound_stop(KEYBOARD_TRACK, sounding_pitches[key]);
    sounding_keys &= ~(1U << key);
    if (sounding_answer == key) sounding_answer = NONE;
    if (ending_key == key) ending_key = NONE;
}

/* After OCT another key may still hold the same pitch. */
static void silence_pitch(int pitch)
{
    for (int key = 0; key < KEYS; key++)
        if (sounding_pitches[key] == pitch) silence_key(key);
}

static void release_keys(uint32_t now)
{
    for (int key = 0; key < KEYS; key++)
        if ((key == ending_key || !is_set(keys_down, key)) && now - struck_at[key] >= SHORTEST_KEY)
            silence_key(key);
}

static void stop_keyboard(int finish)
{
    tap_count = 0;
    queued_answer = sounding_answer = NONE;
    ending_key = finish;
    for (int key = 0; key < KEYS; key++)
        if (key != finish) silence_key(key);
}

static void sound_key(int key, int pitch, uint32_t now)
{
    silence_key(key);
    silence_pitch(pitch);
    sounding_keys |= 1U << key;
    sounding_pitches[key] = pitch;
    struck_at[key] = now;
    sound_start(KEYBOARD_TRACK, pitch);
    cue_step_back();
    last_tap = now;
}

/* Never send note-on and note-off for a charged key in the same audio block.
 * End the hold now, but let that one attack finish even if HOME came in the
 * same panel read. A later key in the list cannot earn a sound this way. */
static void pause_keyboard(uint32_t now)
{
    if (trainer.paused_miss && queued_answer != NONE) {
        struct Tap tap = waiting[queued_answer];
        sound_key(tap.key, tap.pitch, now);
        sounding_answer = tap.key;
    }
    int finish = trainer.paused_miss && sounding_answer != NONE &&
                 now - struck_at[sounding_answer] < SHORTEST_KEY;
    stop_keyboard(finish ? sounding_answer : NONE);
}

static void follow_question(uint32_t now)
{
    int browsing = trainer.mode == BROWSING, open = is_question_open(&trainer);
    if (browsing && !was_browsing) pause_keyboard(now);
    /* Clear old holds before accepting the first new key, even on resume. */
    if (open && !was_question_open) stop_keyboard(NONE);
    was_browsing = browsing;
    was_question_open = open;
}

static void play_taps(uint32_t now)
{
    while (tap_count) {
        struct Tap next = waiting[first_tap];
        if (next.separate && now - last_tap < SHORTEST_KEY) break;
        if (is_set(sounding_keys, next.key) && now - struck_at[next.key] < SHORTEST_KEY) break;
        sound_key(next.key, next.pitch, now);
        if ((int)first_tap == queued_answer) {
            sounding_answer = next.key;
            queued_answer = NONE;
        }
        first_tap = (first_tap + 1) % MAX_EVENTS;
        tap_count--;
    }
}

static void strike_key(int key, uint32_t tick, uint32_t now, int separate)
{
    if (are_keys_silent(&trainer)) return;
    int pitch = LOWEST_KEY + key + OCTAVE * trainer.octave;
    if (tap_count < MAX_EVENTS) {
        int slot = (first_tap + tap_count++) % MAX_EVENTS;
        waiting[slot] = (struct Tap){key, pitch, separate};
        if (is_question_open(&trainer)) queued_answer = slot;
        play_taps(now);
    }
    take_key(&trainer, pitch, tick, now);
    follow_question(now); /* The last key closes a part before PLAY can begin the next one. */
}

/* The tonic sounds as long as SEL is held and follows the music into another key. */
static void sound_reference(uint32_t now)
{
    if (!can_sound_reference(&trainer) || !is_set(buttons_down, SEL)) trainer.reference_requested = 0;
    int is_wanted = SHORT_COURSE ? trainer.reference_requested
                                 : is_set(buttons_down, SEL) && can_sound_reference(&trainer);
    if (!is_wanted && panel_events() && sounding_reference && can_sound_reference(&trainer)
        && now - reference_at < SHORTEST_KEY) return;
    int pitch = is_wanted ? reference_pitch(&trainer.question) : 0;
    const struct Question *q = &trainer.question;
    struct Instrument voice = q->band.instruments[q->voice];
    if (pitch == sounding_reference &&
        (!pitch || (voice.program == reference_sound.program &&
                    voice.level == reference_sound.level && voice.octave == reference_sound.octave)))
        return;
    if (sounding_reference) sound_stop(REFERENCE_TRACK, sounding_reference);
    if (pitch) {
        reference_at = now;
        reference_sound = voice;
        sound_set_instrument(REFERENCE_TRACK, voice);
        sound_start(REFERENCE_TRACK, pitch);
    }
    sounding_reference = pitch;
}

/* In the list a tap on PLAY resumes the lesson under way. A long press starts it over. */
static void choose_lesson(uint32_t pressed, uint32_t tick, uint32_t now)
{
    if (is_set(pressed, PLAY) && can_resume(&trainer)) {
        is_play_held = 1;
        play_tick = tick;
    } else if (is_set(pressed, PLAY)) {
        start_lesson(&trainer, trainer.cursor, now);
    } else if (is_play_held && tick - play_tick >= panel_ticks(PLAY_HOLD_MS)) {
        is_play_held = 0;
        start_lesson(&trainer, trainer.cursor, now);
    } else if (is_play_held && !is_set(buttons_down, PLAY)) {
        is_play_held = 0;
        resume_lesson(&trainer, now);
    }
}

static void press_buttons(uint32_t pressed, uint32_t tick, uint32_t now)
{
    if (is_set(pressed, SEL) && can_sound_reference(&trainer)) trainer.reference_requested = 1;
    if (is_set(pressed, HOME)) {
        is_play_held = 0;
        browse(&trainer, now);
    } else if (is_set(buttons_down, HOME)) {
        return; /* HOME + PLAY bypasses audio startup on the Workbench. */
    } else if (trainer.mode == BROWSING) {
        choose_lesson(pressed, tick, now);
    } else if (is_set(pressed, PLAY)) {
        press_play(&trainer, now);
    }
    shift_octave(&trainer, is_set(pressed, OCTAVE_UP) - is_set(pressed, OCTAVE_DOWN));
}

static void turn_knobs(int lessons_forward, int tens, uint32_t now)
{
    if (trainer.mode == BROWSING && COURSE_SIZE > 10) lessons_forward += 10 * tens;
    if (lessons_forward) {
        is_play_held = 0;
        move_cursor(&trainer, lessons_forward, now);
    }
}

/* A later button cannot cancel an earlier answer. Keep the time of each
 * contact for grading even when an LCD update or a save delayed this read. */
static int read_events(const volatile struct PanelEvents *list, uint32_t now)
{
    int struck = 0;
    uint32_t previous = 0;
    trainer.reading_contacts = 1;
    for (unsigned i = 0; i < list->count; i++) {
        struct PanelEvent event = list->events[i];
        check_bass(&trainer, event.tick, now);
        if (event.control >= BUTTONS + KEYS) {
            int knob = event.control - BUTTONS - KEYS;
            turn_knobs(knob == SELECT ? event.change : 0, knob == K1 ? event.change : 0, now);
        } else if (event.control < BUTTONS) {
            uint32_t bit = 1U << event.control;
            if (event.change) buttons_down |= bit;
            else buttons_down &= ~bit;
            press_buttons(event.change ? bit : 0, event.tick, now);
            if (event.control == SEL && event.change) sound_reference(now);
        } else {
            int chord = is_question_open(&trainer) && trainer.question.task == PLAY_CHORDS;
            int separate = !chord && (struck ? event.tick != previous : tap_count != 0);
            strike_key(event.control - BUTTONS, event.tick, now, separate);
            struck = 1;
            previous = event.tick;
            continue;
        }
        follow_question(now);
    }
    trainer.reading_contacts = 0;
    return struck;
}

/* The lamp of a pitch, or of the same note in an octave that the panel holds. */
static uint32_t lamp(int pitch)
{
    int octave = trainer.octave;
    return 1U << (nearest_on_keyboard(pitch, octave) - LOWEST_KEY - OCTAVE * octave);
}

static uint32_t choose_lamps(void)
{
    const struct Question *question = &trainer.question;
    uint32_t lamps = 0;
    if (SHORT_COURSE && is_question_open(&trainer) && !is_reference_lit(&trainer) &&
        !strcmp(degree_choices(&lessons[trainer.progress.attempt.lesson]), "135")) {
        int home = reference_pitch(question);
        lamps = lamp(home) | lamp(home + MAJOR_THIRD) | lamp(home + PERFECT_FIFTH);
    }
    if (is_reference_lit(&trainer)) lamps |= lamp(reference_pitch(question));
    for (int i = 0; is_answer_performed() && i < question->note_count; i++)
        if (note_sounds(i)) lamps |= lamp(key_to_show(question, i, trainer.octave));
    return lamps;
}

static void light_lamps(void)
{
    uint32_t lamps = choose_lamps();
    for (int key = 0; key < KEYS; key++) fm1_led_set(BUTTONS + key, is_set(lamps, key));
    fm1_led_set(PLAY, is_performing(&trainer));
    fm1_led_set(OCTAVE_DOWN, trainer.octave < 0);
    fm1_led_set(OCTAVE_UP, trainer.octave > 0);
}

/* The instrument calls these. */

void groove_screen_init(void)
{
    fm1_controls_init();
    view_init();
    sound_init();
    trainer_init(&trainer);
    keys_down = buttons_down = sounding_keys = was_question_open = 0;
    was_browsing = 1;
    is_play_held = sounding_reference = 0;
    first_tap = tap_count = 0;
    queued_answer = sounding_answer = ending_key = NONE;
}

void groove_screen_control(void)
{
    struct fm1_controls controls;
    uint32_t now = fm1_millis();
    fm1_controls_read(&controls);
    groove_master_update(controls.knob);
    uint32_t new_keys = controls.keys & ~keys_down;
    keys_down = controls.keys;
    const volatile struct PanelEvents *events = panel_events();
    int struck;
    if (events) {
        /* What the player did before the first note sounded cannot cost a hearing. */
        release_keys(now);
        struck = read_events(events, now);
        check_bass(&trainer, events->tick, now);
        buttons_down = controls.buttons;
        press_buttons(0, events->tick, now); /* A long PLAY hold need not produce another event. */
        trainer_update(&trainer, now);
        sound_reference(now);
        follow_question(now);
        play_taps(now);
    } else {
        trainer_update(&trainer, now);
        check_bass(&trainer, panel_ticks(now), now);
        uint32_t pressed = controls.buttons & ~buttons_down;
        buttons_down = controls.buttons;
        turn_knobs(controls.encoders[SELECT], controls.encoders[K1], now);
        press_buttons(pressed, panel_ticks(now), now);
        follow_question(now);
        sound_reference(now);
        release_keys(now);
        play_taps(now);
        struck = new_keys != 0;
        for (int key = 0; key < KEYS; key++)
            if (is_set(new_keys, key)) strike_key(key, panel_ticks(now), now, 0);
    }
    if (struck) save_answer(&trainer);
    light_lamps();
    view_draw(&trainer);
}

/* There is no sequencer that a tape machine could start or stop. */
void groove_screen_mmc(unsigned command)
{
    (void)command;
}
