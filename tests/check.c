/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "check.h"

#include <stdarg.h>
#include <stdio.h>

enum { SHOWN_FAILURES = 20 };

static int failures;

void check_failed(const char *file, int line, const char *condition, const char *format, ...)
{
    va_list arguments;
    if (++failures > SHOWN_FAILURES) return;
    printf("%s:%d: %s: ", file, line, condition);
    va_start(arguments, format);
    vprintf(format, arguments);
    va_end(arguments);
    putchar('\n');
    fflush(stdout);
}

int report(const char *name)
{
    if (failures) printf("%s: %d checks failed\n", name, failures);
    else printf("%s: ok\n", name);
    return failures > 0;
}
