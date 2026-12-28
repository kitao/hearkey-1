/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Each group needs a separate instrument, clock and flash memory. Wait for
 * all of them, including when one of them fails. */
#ifndef HEARKEY_GROUPS_H
#define HEARKEY_GROUPS_H

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include "check.h"

static int run_groups(const char *name, int count, void (*run)(int group, int count))
{
    fflush(NULL);
    for (int group = 0; group < count; group++) {
        pid_t process = fork();
        CHECK(process >= 0, "%s group %d cannot begin", name, group);
        if (process) continue;
        run(group, count);
        exit(report(name));
    }
    int successes = 0;
    for (;;) {
        int status;
        if (wait(&status) < 0) {
            if (errno == EINTR) continue;
            break;
        }
        successes += WIFEXITED(status) && !WEXITSTATUS(status);
    }
    return successes != count;
}

#endif
