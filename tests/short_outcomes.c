/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Enumerate verdicts, independently of the pitch and keyboard checks. A miss
 * on either half of a combined question consumes one heart and no credit. */
#include <stdio.h>

#include "check.h"
#include "hearkey/progress.h"

struct Counts {
    int passed, failed, retried, checkpoints;
};

static void follow(struct Progress p, int right, int wrong, int part, struct Counts *counts)
{
    struct Attempt *a = &p.attempt;
    int n = a->lesson;
    CHECK(a->passed == right && hearts_left(a) == HEARTS - wrong && a->round == part,
          "L%d: progress after %d credits and %d misses, part %d", n, right, wrong, part);
    CHECK(is_finished(a) == (right == QUESTIONS) && is_failed(a) == (wrong == HEARTS),
          "L%d: incorrect outcome", n);
    if (right == QUESTIONS) {
        CHECK(is_finished_lesson(&p, n) && !!is_perfect_lesson(&p, n) == (!wrong && !a->variation),
              "L%d: final marks", n);
        if (a->variation) counts->retried++;
        else counts->passed++;
        return;
    }
    CHECK(!is_finished_lesson(&p, n), "L%d: premature credit", n);
    if (wrong == HEARTS) {
        int saved = right >= CHECKPOINT && has_checkpoint(n);
        CHECK(can_retry_section(&p) == saved, "L%d: wrong retry destination", n);
        if (a->variation) counts->retried++;
        else counts->failed++;
        progress_start_lesson(&p, n, 10);
        CHECK(hearts_left(a) == HEARTS && !a->round && a->passed == (saved ? CHECKPOINT : 0),
              "L%d: credit or heart lost on retry", n);
        return;
    }
    if (right == CHECKPOINT && !part && !a->variation && has_checkpoint(n) &&
        p.checkpoint.misses == wrong) {
        /* One retry tree per distinct path into the checkpoint. */
        struct Progress retry = p;
        while (!is_failed(&retry.attempt)) attempt_miss(&retry.attempt, key_on(0, 0));
        progress_start_lesson(&retry, n, 10);
        CHECK(retry.attempt.variation, "L%d: no new draw", n);
        if (retry.attempt.variation) follow(retry, CHECKPOINT, 0, 0, counts);
        counts->checkpoints++;
    }
    struct Key key = key_on(0, 0);
    attempt_hear(a, key);
    struct Progress missed = p;
    attempt_miss(&missed.attempt, key);
    follow(missed, right, wrong + 1, 0, counts);
    int second = !part && rounds_due(a) == 2;
    progress_pass(&p, key);
    follow(p, right + !second, wrong, second, counts);
}

int main(void)
{
    int whole = 0, retries = 0;
    for (int n = 1; n <= LESSONS; n++) {
        struct Progress p = {.attempt = attempt_start(n, n * 1327217885u), .bookmark = n};
        struct Counts c = {0};
        follow(p, 0, 0, 0, &c);
        /* With k successes, a zero, one or two miss finish has
         * 1, k or k(k+1)/2 placements before the last correct answer.
         * A loss has C(k+2,3) placements. Each miss may fall on either
         * part of a combined question. A duet credits each part separately. */
        int parts = rounds_in(&lessons[n], 0);
        CHECK(parts == 1 || parts == 2, "L%d: unexpected parts", n);
        int wins = 1 + 12 * parts + 78 * parts * parts;
        int losses = 364 * parts * parts * parts;
        int sections = has_checkpoint(n) ? 1 + 6 * parts + 21 * parts * parts : 0;
        int endings = 1 + 6 * parts + 21 * parts * parts + 56 * parts * parts * parts;
        CHECK(c.passed == wins && c.failed == losses, "L%d: missing outcome paths", n);
        CHECK(c.checkpoints == sections && c.retried == sections * endings,
              "L%d: missing checkpoint paths", n);
        whole += c.passed + c.failed;
        retries += c.retried;
    }
    printf("%d lessons, %d full verdict sequences and %d after checkpoint retry\n",
           LESSONS, whole, retries);
    return report("verdict paths");
}
