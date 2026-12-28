/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Plays short lists of notes and watches when they start and stop.
 */
#include "board.h"
#include "check.h"
#include "hearkey/player.h"

enum { STEP = 10, C = MIDDLE_C, D = C + 2 };

static uint32_t now;

static void begin(void)
{
    now = 1000;
    player_start(now);
}

static void pass(int time)
{
    player_advance(now += time);
    player_play();
}

static void play_until(int time)
{
    while (player_time() < time) pass(STEP);
}

static int holders(int pitch)
{
    return board.sounding[MELODY][pitch];
}

static void test_times(void)
{
    begin();
    player_add(MELODY, C, 100, 200);
    player_add(MELODY, D, 150, 300);
    play_until(90);
    CHECK(!sounding_notes(), "the first note is early");
    play_until(100);
    CHECK(holders(C) && !holders(D), "the first note does not sound alone");
    play_until(150);
    CHECK(holders(C) && holders(D), "the notes do not overlap");
    play_until(200);
    CHECK(!holders(C), "the first note goes on");
    CHECK(holders(D) && !player_is_done(), "the second note does not go on");
    play_until(300);
    CHECK(!sounding_notes() && player_is_done(), "the list goes on");
}

static void test_repeated_note(void)
{
    begin();
    forget_sounds();
    player_add(MELODY, C, 0, 100);
    player_add(MELODY, C, 100, 200);
    for (int time = STEP; time < 200; time += STEP) {
        play_until(time);
        CHECK(holders(C) == 1, "%d notes at %d", holders(C), time);
    }
    play_until(200);
    CHECK(!sounding_notes(), "the last note goes on");
    CHECK(board.tone_count == 2 && board.tones[0].end <= board.tones[1].start,
          "the note is struck %d times", board.tone_count);
}

/* The longest pieces take minutes. */
static void test_long_list(void)
{
    enum { MINUTES = 5 * 60000 };
    begin();
    player_add(MELODY, C, MINUTES, MINUTES + 100);
    play_until(MINUTES - STEP);
    CHECK(!sounding_notes(), "the note is early");
    play_until(MINUTES);
    CHECK(holders(C), "the note is late");
    play_until(MINUTES + 100);
    CHECK(!sounding_notes(), "the note goes on");
}

/* Writing to the flash memory holds the program up. The music waits meanwhile. */
static void test_delay(void)
{
    begin();
    player_add(MELODY, C, 100, 200);
    player_add(MELODY, D, 200, 300);
    play_until(50);
    pass(5000);
    CHECK(player_time() < 100 && !sounding_notes(), "the music jumps to %d", player_time());
    play_until(100);
    CHECK(holders(C) && !holders(D), "the notes sound at once");
}

static void test_stop(void)
{
    begin();
    player_add(MELODY, C, 0, 1000);
    player_add(MELODY, D, 500, 1000);
    play_until(100);
    player_stop();
    CHECK(!sounding_notes() && player_is_done(), "the player goes on");
    pass(STEP);
    CHECK(!sounding_notes(), "a note begins after the stop");
    begin();
    player_add(MELODY, C, 0, 1000);
    play_until(100);
    begin();
    CHECK(!sounding_notes() && player_time() == 0, "a new list takes over old notes");
}

static void test_rest(void)
{
    begin();
    player_add(MELODY, C, 0, 100);
    player_rest(400);
    play_until(490);
    CHECK(!player_is_done(), "the rest is too short");
    play_until(500);
    CHECK(player_is_done(), "the rest is too long");
}

/* After the end the time stands still, or it would overflow after some weeks. */
static void test_long_silence(void)
{
    begin();
    player_add(MELODY, C, 0, 100);
    play_until(100);
    int end = player_time();
    for (int i = 0; i < 100; i++) pass(STEP);
    CHECK(player_time() == end, "the time goes on to %d", player_time());
}

int main(void)
{
    test_times();
    test_repeated_note();
    test_long_list();
    test_delay();
    test_stop();
    test_rest();
    test_long_silence();
    return report("player");
}
