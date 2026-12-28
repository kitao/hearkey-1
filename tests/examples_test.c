/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * The first demonstration must contain the sound named in the title. Inspect the notes
 * after arranging and transposing them, including every example of a subject.
 */
#include "check.h"
#include "hearkey/composer.h"
#include "hearkey/walk.h"

static int pitch(const struct Question *q, int i)
{
    return q->notes[i].pitch;
}

static int above(const struct Question *q, int i, int interval)
{
    for (int j = i + 1; j < q->note_count && q->notes[j].match == TOGETHER; j++)
        if (pitch_class(pitch(q, j) - pitch(q, i)) == interval) return 1;
    return 0;
}

static int on_degree(const struct Question *q, int i, int degree)
{
    return pitch_class(pitch(q, i) - q->key.tonic) == degree;
}

static int preparation(const struct Question *q, int i)
{
    return above(q, i, MINOR_THIRD) && above(q, i, MINOR_SEVENTH);
}

static int dominant(const struct Question *q, int i)
{
    return above(q, i, MAJOR_THIRD) && above(q, i, MINOR_SEVENTH);
}

static int characteristic(int subject, int example, const struct Question *q)
{
    switch (subject) {
    case SCALE_DEGREES_1:
    case LOW_NOTES_1:
        return example < 2 && q->note_count == 1 &&
               pitch(q, 0) == reference_pitch(q) + (example ? PERFECT_FIFTH : MAJOR_THIRD);
    case SCALE_DEGREES_2:
        return q->note_count == 1 && pitch(q, 0) == reference_pitch(q) + PERFECT_FOURTH;
    case SCALE_DEGREES_3:
        return q->note_count == 1 && pitch(q, 0) == reference_pitch(q) - MINOR_THIRD;
    case BASS_NOTES_1:
        return q->note_count == 1 && pitch(q, 0) == reference_pitch(q) - 1;
    case MINOR_LEADING_TONE:
        return q->key.is_minor && q->note_count == 1 && on_degree(q, 0, MAJOR_SEVENTH);
    case CHROMATIC_PAIRS:
        return q->note_count == 2 && example < 2 &&
               !is_in_scale(pitch(q, 1 - example) - q->key.tonic, key_scale(q->key));
    case CHROMATIC_NEIGHBORS:
        return q->note_count == 4 && on_degree(q, 0, example ? 3 : 4) &&
               on_degree(q, 1, 5) && on_degree(q, 2, 4) && on_degree(q, 3, example ? 4 : 3);
    case CHROMATIC_NOTES: {
        if (example == 3)
            return q->note_count == 4 && on_degree(q, 0, 4) && on_degree(q, 1, 4) &&
                   on_degree(q, 2, 3) && on_degree(q, 3, 4);
        const int degrees[] = {3, 6, 10};
        return example < 3 && q->note_count == 1 && on_degree(q, 0, degrees[example]);
    }
    case INVERSIONS:
        return example ? on_degree(q, 0, 7) && above(q, 0, 5) && above(q, 0, 9)
                       : on_degree(q, 0, 11) && above(q, 0, 3) && above(q, 0, 8);
    case SEVENTH_CHORDS:
    case FULL_SEVENTH_CHORDS:
        return example ? (q->key.is_minor ? preparation(q, 0) : above(q, 0, MAJOR_SEVENTH))
                       : dominant(q, 0);
    case SUSPENSIONS:
        return pitch(q, 2) - pitch(q, 3) >= 1 && pitch(q, 2) - pitch(q, 3) <= 2;
    case SEVENTH_QUALITIES:
        return above(q, 0, DIMINISHED_FIFTH) && above(q, 0, example ? 9 : 10);
    case MAJOR_II_V_I:
        return on_degree(q, 0, 2) && preparation(q, 0) && dominant(q, 3) && on_degree(q, 6, 0);
    case SEVENTH_INVERSIONS:
        return on_degree(q, 0, 11) && above(q, 0, 8);
    case MINOR_II_V_I:
        return on_degree(q, 0, 2) && preparation(q, 0) && above(q, 0, DIMINISHED_FIFTH) &&
               dominant(q, 4) && on_degree(q, 8, 0) && preparation(q, 8);
    case SUSPENDED_SEVENTHS:
        return above(q, 4, 5) && above(q, 4, 10);
    case SIX_NOTE_TURNS:
        return !has_tone(scale_of(q->key), pitch(q, 1)) &&
               !has_tone(scale_of(q->key), pitch(q, 3));
    case PASSING_CHORDS:
        return above(q, 4, 3) && above(q, 4, 6) && above(q, 4, 9);
    case NINTHS:
        return dominant(q, 0) && above(q, 0, 2);
    case ADDED_NOTES:
        return on_degree(q, 0, 2) && preparation(q, 0) && above(q, 0, PERFECT_FOURTH) &&
               on_degree(q, 4, PERFECT_FIFTH) && dominant(q, 4) && above(q, 4, 2);
    case ALTERED_NINTHS:
        return dominant(q, 0) && above(q, 0, example ? 3 : 1) &&
               pitch_class(pitch(q, 1) - pitch(q, 0)) == MAJOR_THIRD;
    case TRITONE_SUBSTITUTION:
        return on_degree(q, 4, 1) && dominant(q, 4) && above(q, 4, 2) &&
               pitch_class(pitch(q, 5) - pitch(q, 4)) == MAJOR_THIRD;
    case ALTERED_DOMINANTS:
        return dominant(q, 0) && above(q, 0, example ? 8 : 6);
    case EXTENDED_CHORDS:
        if (!example)
            return on_degree(q, 0, 2) && preparation(q, 0) && above(q, 0, DIMINISHED_FIFTH) &&
                   above(q, 0, PERFECT_FOURTH);
        return on_degree(q, 0, PERFECT_FIFTH) && above(q, 0, PERFECT_FOURTH) &&
               above(q, 0, MINOR_SEVENTH) && above(q, 0, 2);
    case CHORD_VOICINGS:
        return on_degree(q, 0, 2) && preparation(q, 0) && above(q, 0, DIMINISHED_FIFTH) &&
               above(q, 0, example ? 8 : 2) && on_degree(q, 5, PERFECT_FIFTH) &&
               above(q, 5, PERFECT_FOURTH) && above(q, 5, MINOR_SEVENTH) &&
               above(q, 5, example ? 1 : 9);
    case RELATIVE_KEYS:
    case RELATIVE_CADENCES:
        return is_same_key(relative_key(q->key), q->last_key);
    case CHROMATIC_II_V:
        return pitch_class(pitch(q, 9) - pitch(q, 6)) == 11 && dominant(q, 9);
    case CONSECUTIVE_II_V:
        return preparation(q, 0) && dominant(q, 3) && preparation(q, 6) && dominant(q, 9) &&
               !is_same_key(q->key, q->last_key);
    default: return 1;
    }
}

/* Compare the actual notes of the two demonstrations. Their guide tones
 * must stay in the same octave, not just have the same pitch class. */
static void check_extension(const struct Attempt *attempt, const struct Question *second)
{
    struct Question first;
    compose_example(&first, attempt, 0);
    int changes = 0;
    for (int i = 0; i < 4; i++)
        changes += pitch(&first, i) != pitch(second, i);
    CHECK(changes == 1, "%d: the two extensions move %d notes", attempt->lesson, changes);
}

/* The lower voice stays distinct, and the return reaches the reference in its own register. */
static void check_model(const struct Question *q, int lesson, int example)
{
    int path[MAX_NOTES], count = pitches_home(q, path);
    CHECK(count > 1 && path[count - 1] == reference_pitch(q),
          "%d: example %d ends in another octave", lesson, example);
    const struct Note *target = &q->notes[0];
    int home = nearest_on_keyboard(reference_pitch(q), 0);
    CHECK(key_to_show(q, 0, 0) - home == target->pitch - reference_pitch(q),
          "%d: example %d shows a different interval", lesson, example);
    int matches = 0;
    for (int i = 0; i < q->sound_count; i++) {
        const struct Sound *sound = &q->sounds[i];
        if (sound->at >= target->at + target->length || target->at >= sound->at + sound->length)
            continue;
        if (sound->voice == q->voice) {
            matches += sound->pitch == target->pitch && sound->at == target->at;
        } else if (sound->voice == BASS || q->voice == BASS) {
            int gap = q->voice == BASS ? sound->pitch - target->pitch : target->pitch - sound->pitch;
            CHECK(gap > 2, "%d: example %d almost meets or crosses the bass", lesson, example);
        }
    }
    CHECK(matches == 1, "%d: example %d has %d matching attacks", lesson, example, matches);
}

int main(void)
{
    enum { TRIES = 300 };
    for (int number = 1; number <= LESSONS; number++) {
        const struct Lesson *lesson = &lessons[number];
        if (number <= 2) CHECK(example_count(lesson) == 2, "missing opening comparison");
        if (number == 70) CHECK(example_count(lesson) == 4, "missing chromatic example");
        if (lesson->new_subject && (lesson->subjects[0] == EXTENDED_CHORDS ||
                                    lesson->subjects[0] == CHORD_VOICINGS))
            CHECK(example_count(lesson) == 2, "missing example of an extension in %d", number);
        for (int i = 0; i < example_count(lesson); i++) {
            int index = i;
            const struct Subject *model = example_subject(lesson, &index);
            for (unsigned seed = 1; seed <= TRIES; seed++) {
                struct Attempt attempt = attempt_start(number, seed);
                struct Question question;
                compose_example(&question, &attempt, i);
                if (number >= 3 && number <= 6) {
                    int distance = question.notes[0].pitch - reference_pitch(&question);
                    int degree = pitch_class(distance);
                    int shift = distance - degree;
                    int other = number <= 4 ? OCTAVE : degree >= PERFECT_FIFTH ? -OCTAVE : 0;
                    CHECK(!shift || shift == other, "lesson %d example %d distance %d",
                          number, i, distance);
                }
                if (model->traits & COMMON_HOME) check_model(&question, number, i);
                int slot = lesson->new_subject - 1;
                int subject = lesson->subjects[slot];
                if (i == 1 && (subject == ALTERED_NINTHS || subject == ALTERED_DOMINANTS))
                    check_extension(&attempt, &question);
                if (i == 1 && subject == CHORD_VOICINGS) {
                    struct Question first;
                    compose_example(&first, &attempt, 0);
                    CHECK(is_same_key(first.key, question.key), "comparison changed key");
                    for (int j = 0; j < 10; j += 5)
                        CHECK(pitch(&first, j) == pitch(&question, j), "comparison changed bass");
                }
                struct Format format = format_in(lesson, slot);
                if (lesson->kind == SONG)
                    CHECK(question.note_count == 3, "no introduction to three notes");
                if (question.task == PLAY_CHORDS)
                    CHECK(question.note_count == format.chords * (format.width + format.has_links),
                          "%d: %d notes in example %d", number, question.note_count, i);
                CHECK(question.note_count && characteristic(lesson->subjects[slot], i, &question),
                      "%d: example %d, seed %u misses its subject", number, i, seed);
            }
        }
    }
    return report("examples");
}
