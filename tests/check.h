/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * A failed check says where it happened. The run goes on to show the other failures.
 * The message tells what is wrong.
 */
#ifndef HEARKEY_CHECK_H
#define HEARKEY_CHECK_H

/* CHECK(condition, "lesson %d", lesson) */
#define CHECK(condition, ...) \
    ((condition) ? (void)0 : check_failed(__FILE__, __LINE__, #condition, __VA_ARGS__))

void check_failed(const char *file, int line, const char *condition, const char *format, ...)
    __attribute__((format(printf, 4, 5)));

/* The exit status of the test. */
int report(const char *name);

#endif
