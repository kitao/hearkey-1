/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * After a slip, the key pressed in error belongs to the delayed comparison.
 * It must not choose the music in the intervening questions. */
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "hearkey/composer.h"

enum { STARTS = 256 };

static int note(struct Attempt *a, struct Question *q)
{
    compose(q, a);
    attempt_hear(a, q->key);
    return step_in_key(q->notes[0].pitch, q->key);
}

static void answer(struct Attempt *a, struct Question *q, int key, int right)
{
    struct Answer response = {0};
    enum Verdict result = judge(&response, q, key, 0);
    CHECK(result == (right ? RIGHT : WRONG_NOTE), "unexpected verdict");
    if (right) attempt_pass(a, q->last_key);
    else {
        remember_comparison(a, q, key);
        attempt_miss(a, q->key);
    }
}

int main(void)
{
    static const int scale[] = {0, 2, 4, 5, 7, 9, 11};
    for (int l = 1; l <= 6; l++) {
        int changed = 0, limited = 0, total = 0, compared = 0;
        const char *choices = degree_choices(&lessons[l]);
        int count = strlen(choices);
        for (unsigned i = 1; i <= STARTS; i++) {
            struct Attempt a = attempt_start(l, i * 1327217885u);
            struct Question q;
            int heard = note(&a, &q);
            int index = strchr(choices, '1' + heard) - choices;
            int wrong = choices[(index + 1) % count] - '1';
            int other = choices[(index + 2) % count] - '1';
            struct Attempt b = a;
            answer(&a, &q, 60 + scale[wrong], 0);
            answer(&b, &q, 60 + scale[other], 0);
            int back = deck_of(&a).last_return;
            int different = 0, variety = 0;
            for (int j = 1; j <= QUESTIONS; j++) {
                int current = note(&a, &q);
                if (j <= back) {
                    struct Question alternate;
                    int second = note(&b, &alternate);
                    if (j < back) different |= current != second;
                    else compared += current != second;
                    answer(&b, &alternate, 60 + scale[second], 1);
                }
                variety |= current != heard && current != wrong;
                total += current == heard || current == wrong;
                answer(&a, &q, 60 + scale[current], 1);
            }
            changed += different;
            limited += !variety;
            CHECK(is_finished(&a) && a.misses == 1, "%d: extra work after one slip", l);
        }
        printf("L%d %d starts, changed before return %d, changed on return %d, "
               "pair only %d, pair answers %d/%d\n", l, STARTS, changed, compared,
               limited, total, STARTS * QUESTIONS);
        CHECK(!changed && compared, "%d: comparison outside the return or absent", l);
    }
    return report("practice after one slip");
}
