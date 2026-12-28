/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Writes the question that is due. The same attempt always gets the same music.
 */
#ifndef HEARKEY_COMPOSER_H
#define HEARKEY_COMPOSER_H

#include "attempt.h"
#include "question.h"

void compose(struct Question *question, const struct Attempt *attempt);

/* An example of what the lesson brings in, counted from zero. It is none of its questions. */
void compose_example(struct Question *question, const struct Attempt *attempt, int number);

#endif
