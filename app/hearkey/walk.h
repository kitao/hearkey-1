/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * After a single degree the scale leads home, so the ear learns where the degree leans.
 */
#ifndef HEARKEY_WALK_H
#define HEARKEY_WALK_H

#include "question.h"

/* The whole path, including the first lamp and the tonic. */
int pitches_home(const struct Question *question, int pitches[MAX_NOTES]);

/* Turn the question into the walk from its answer to the tonic. Zero means that there is
 * nothing to walk. */
int walk_home(struct Question *question);

#endif
