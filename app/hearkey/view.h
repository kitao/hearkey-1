/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Shows the state of the trainer on the LCD.
 */
#ifndef HEARKEY_VIEW_H
#define HEARKEY_VIEW_H

#include "trainer.h"

void view_init(void);
void view_draw(const struct Trainer *trainer);

#endif
