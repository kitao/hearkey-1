/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * The pages of the dice. What must not depend on each other has a page of its own.
 */
#ifndef HEARKEY_PAGES_H
#define HEARKEY_PAGES_H

/* Below them lie the pages of the roles of a song, and above them some for each question. */
enum {
    ORDER_PAGE = 16,
    KEYS_PAGE,
    STARTS_PAGE,
    WAYS_PAGE, /* One for each of two phrases. */
    BAND_PAGE = 24,
    RETURN_PAGE = 32,
    DRAW_PAGES = 64,
    HALF_PAGES = 96,
    CHROMATIC_PAGES = 100,
    PAIR_PAGE = 166,
    NEIGHBOR_PAGE,
    CONTRAST_ORDER_PAGE,
    COMPARISON_PAGES = 174,
    QUESTION_PAGES = 256,
    ARRANGEMENT_PAGES = 512,
    KEY_PAGES = 768
};

#endif
