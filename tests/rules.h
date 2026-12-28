/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Numbers of curriculum/design.md. They are written down once more, so a test notices when
 * the program departs from them.
 */
#ifndef HEARKEY_RULES_H
#define HEARKEY_RULES_H

enum { FULL_HEARTS = 3, ALL_DOTS = 12 };

/* Milliseconds from the last key to the next music and to the answer. */
enum { AFTER_RIGHT_KEY = 350, AFTER_WRONG_KEY = 850 };

/* The fingers of a chord come together, and the end of a lesson can be read. */
enum { CHORD_TIME = 120, UNREAD = 600 };

#endif
