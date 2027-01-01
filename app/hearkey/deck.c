/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "deck.h"

#include <string.h>

#include "dice.h"
#include "pages.h"

void deck_deal(struct Deck *deck, const struct Lesson *lesson, uint32_t seed)
{
    deck->count = QUESTIONS;
    deck->last_return = 0;
    deck->paired = lesson->kind == DUET;
    deck->is_song = lesson->kind == SONG || deck->paired;
    dice_start(seed, ORDER_PAGE);
    if (deck->is_song) {
        for (int i = 0; i < QUESTIONS; i++) deck->slots[i] = i;
    } else {
        shuffle(deck->slots, QUESTIONS);
        if (lesson->kind == STUDY && subject_count(lesson) == 2 && deck->slots[0] % 2) {
            /* Put a uniformly chosen focus slot first. */
            int next = 1;
            while (deck->slots[next] % 2) next++;
            uint8_t first = deck->slots[0];
            deck->slots[0] = deck->slots[next];
            deck->slots[next] = first;
        }
    }
}

int first_question_of(const struct Deck *deck, int slot)
{
    int question = 0;
    while (deck->slots[question] != slot) question++;
    return question;
}

struct Turn turn_at(const struct Deck *deck, int question)
{
    struct Turn turn = {.slot = deck->slots[question]};
    turn.first = first_question_of(deck, turn.slot);
    for (int i = 0; i < question; i++) {
        if (deck->slots[i] != turn.slot) continue;
        turn.misses++;
        turn.recent = question - i <= RETURN_GAP;
    }
    for (int i = 0; i < turn.first; i++)
        turn.place += first_question_of(deck, deck->slots[i]) == i;
    return turn;
}

void deck_return(struct Deck *deck, int question, uint32_t seed)
{
    enum { FARTHEST = 5 };
    dice_start(seed, RETURN_PAGE + question);
    int place = question + 1 + roll_between(RETURN_GAP, FARTHEST), last = deck->count - 1;
    int end = deck->is_song && question < last ? last : deck->count;
    if (place <= deck->last_return) place = deck->last_return + 1;
    if (place > end) place = end;
    if (deck->paired) {
        /* Insert between complete phrases. At the end, finish the pair first. */
        int earliest = question + 1 + RETURN_GAP;
        if (earliest <= deck->last_return) earliest = deck->last_return + 1;
        if (place < deck->count && deck->slots[place] % 2 &&
            first_question_of(deck, deck->slots[place]) == place)
            place += place > earliest ? -1 : 1;
    }
    uint8_t *slot = &deck->slots[place];
    memmove(slot + 1, slot, deck->count - place);
    *slot = deck->slots[question];
    deck->last_return = place;
    deck->count++;
}
