/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * M762/M767. A key read in the pass that sounds the first question note
 * is already down on the scanner. A Workbench key arrives at that instant. */
#include <stdio.h>

#include "check.h"
#include "hearkey/composer.h"
#include "learner.h"

enum { PASS_MS = 10 };

static void check_start(int n)
{
    board.now = 0;
    open_lesson(n);
    struct Question q = question_due();
    int intro = q.hides_home ? 0 : 12;
    while (board.tone_count <= intro && board.now < 6000) board_run(PASS_MS);
    CHECK(board.tone_count > intro, "%d: no first note", n);
    uint32_t onset = board.now;
    for (int offset = -1; offset <= 2; offset++) {
        board.now = 0;
        open_lesson(n);
        int wait = (int)(onset - board.now) + (offset - 1) * PASS_MS;
        CHECK(wait >= 0, "%d: no time before the first note", n);
        if (wait < 0) continue;
        board_run(wait);
#ifdef TEST_SCANNER
        int counts = offset > 0;
#else
        int counts = offset >= 0;
#endif
        int first = key_to_show(&q, 0, 0);
        play_key(first);
        struct Attempt a = remembered().attempt;
        int accepted = a.passed || a.round || notes_found(&a.answer);
        CHECK(!a.misses && accepted == counts, "%d: first stroke at offset %d got %d",
              n, offset, accepted);
        /* After the premature key, the same pitch must still be due.
         * Otherwise go on with the next actual key, even on a repeated pitch. */
        for (int k = counts; k < q.note_count; k++) play_key(key_to_show(&q, k, 0));
        a = remembered().attempt;
        CHECK(!a.misses && a.passed + a.round == 1 && !notes_found(&a.answer),
              "%d: misplaced stroke after offset %d", n, offset);
    }
}

int main(void)
{
    for (int n = 1; n <= LESSONS; n++) check_start(n);
    printf("%d onset sequences on %d lessons\n", LESSONS * 4, LESSONS);
    return report("first stroke and following answer");
}
