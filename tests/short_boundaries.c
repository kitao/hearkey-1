/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Audit each response on the silent panel. Derive the expected sounds from
 * the score, independently of the trainer's choice of introduction. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "check.h"
#include "hearkey/cues.h"
#include "hearkey/names.h"
#include "learner.h"

struct Coverage {
    int responses, introductions, changes, hidden, switches, dashes, second, repeats;
};

static int has_sel(void)
{
    for (int i = 0; i < canvas_label_count(); i++)
        if (!strcmp(canvas_labels()[i].text, "SEL")) return 1;
    return 0;
}

static void check_passage(int n, const struct Question *q, int chords)
{
    int offset = chords * 4;
    CHECK(board.tone_count == offset + q->sound_count, "%d: %d attacks, expected %d + %d",
          n, board.tone_count, offset, q->sound_count);
    for (int i = 0; i < offset; i++) {
        const struct Tone *tone = &board.tones[i];
        CHECK(tone->track == GUIDE_TRACK && tone->start == board.tones[i / 4 * 4].start &&
              tone->end && tone->end <= board.tones[offset].start, "%d: unexpected lead-in", n);
    }
    if (chords)
        CHECK(board.tones[offset].start - board.tones[offset - 1].end >= 230,
              "%d: introduction too close to target", n);
    /* The score groups notes by voice, the panel by time. Match each once. */
    uint8_t found[MAX_SOUNDS] = {0};
    for (int i = offset; i < board.tone_count; i++) {
        const struct Tone *tone = &board.tones[i];
        int j = 0;
        for (; j < q->sound_count; j++) {
            const struct Sound *s = &q->sounds[j];
            int pitch = s->pitch + OCTAVE * q->band.instruments[s->voice].octave;
            if (found[j] || tone->track != s->voice || tone->pitch != pitch) continue;
            found[j] = 1;
            break;
        }
        CHECK(j < q->sound_count && tone->end, "%d: unscored or held note at %d", n, i);
    }
    CHECK(!sounding_notes(), "%d: held notes after the passage", n);
}

static void check_help(int n, const struct Question *q)
{
    const struct Label *sel = find_label("SEL");
    CHECK(sel && sel->color == CONTROL && find_label("Reference"), "%d: no SEL instructions", n);
    const struct Label *reference = find_label("Reference"), *dial = find_label("SELECT");
    CHECK(sel && reference && dial && reference->color == FAINT && dial->color == CONTROL &&
          reference->x == dial->x + LEGEND_WIDTH + CELL_WIDTH &&
          dial->x == sel->x && dial->y == sel->y + 32 && dial->legend == KEY_SELECT && sel->legend == KEY_SEL,
          "%d: SEL and SELECT run together", n);
    const struct Label *step = find_label(PLUS_MINUS "1"), *unit = find_label("lesson");
    CHECK(step && unit && unit->x == step->x + label_width(step) + CELL_WIDTH &&
          unit->y == step->y && find_label("Lessons"), "%d: unclear dial action", n);
    char tonic[4] = "";
    append_tonic(tonic, q->key);
    int names = 0;
    for (int i = 0; i < canvas_label_count(); i++) {
        const struct Label *a = canvas_labels() + i;
        if (!reference || a->y != reference->y || a->x <= reference->x) continue;
        CHECK(!strcmp(a->text, tonic), "%d: reference does not match the sound", n);
        names++;
    }
    CHECK(names == !q->hides_home, "%d: missing or disclosed tonic", n);
    uint32_t choices = board.lit_keys;
    CHECK(!find_label(LIT_KEY) && (!choices || (choices & (choices - 1))), "%d: unsolicited lamp", n);
    if (q->hides_home)
        CHECK(!choices && reference_pitch(q) == MIDDLE_C && find_label("Reference") && !find_label("Do =") && !find_label("La =") &&
              !find_label("New key"), "%d: unclear or disclosed home note", n);
    int pitch = reference_pitch(q) + OCTAVE * q->band.instruments[q->voice].octave;
    int credit = dots(), lives = hearts();
    hold_button(SEL);
    check_screen();
    board_run(100);
    CHECK(sounding_notes() == 1 && board.sounding[REFERENCE_TRACK][pitch] &&
          find_label(LIT_KEY) && board.lit_keys && !(board.lit_keys & (board.lit_keys - 1)),
          "%d: wrong comparison pitch", n);
    release_button(SEL);
    board_run(100);
    CHECK(board.lit_keys == choices && !sounding_notes() && credit == dots() && lives == hearts(), "%d: SEL graded", n);
}

static int count_responses(int n)
{
    int count = 0;
    for (int i = 0; i < QUESTIONS; i++) count += rounds_in(&lessons[n], i);
    return count;
}

/* Inspect the actual panel after every strike, including the first
 * half of a pair. All symbols must stay in place and each part must
 * retain its own number until the next passage begins. */
static const struct Label *at_row(int y, const char *text)
{
    for (int i = 0; i < canvas_label_count(); i++) {
        const struct Label *a = canvas_labels() + i;
        if (a->y == y && !strcmp(a->text, text)) return a;
    }
    return NULL;
}

static void check_response(int n, const struct Question *q, int accepted)
{
    const char *names[] = {
        [PLAY_MELODY] = "Melody", [PLAY_BASS] = "Bass",
        [PLAY_HOME] = "Tonic", [PLAY_CHORDS] = "Chords"
    };
    const char *name = names[q->task];
    if (q->task == PLAY_CHORDS && q->notes[q->note_count - 1].match != TOGETHER)
        name = "Chords & bass";
    if (q->task == PLAY_HOME && !q->hides_home) name = "Final tonic";
    if (q->has_line_above) name = "Inner melody";
    const struct Label *role = at_row(96, name);
    const char *choices = degree_choices(&lessons[n]);
    const struct Label *prompt = find_label("Play ");
    if (*choices) {
        int done = accepted == q->note_count;
        const char *count = q->note_count == 1 ? (done ? "1 note done" : "Play 1 note")
                                               : (done ? "2 notes done" : "Play 2 notes");
        CHECK(!!prompt != done, "%d: unexpected play instruction", n);
        prompt = at_row(128, count);
        CHECK(prompt && prompt->color == MUTED,
              "%d: missing answer length", n);
    } else CHECK(role && !prompt, "%d: missing or competing part", n);
    if (q->parts > 1) {
        const struct Label *fraction = at_row(80, q->is_second_part ? "Part 2/2" : "Part 1/2");
        CHECK(role && fraction && fraction->color == MUTED &&
              fraction->x * 2 + label_width(fraction) == 240 && abs(role->x * 2 + label_width(role) - 240) <= CELL_WIDTH,
              "%d: detached part number", n);
    }
    CHECK(at_row(160, "SEL") && at_row(176, "PLAY") && at_row(192, "SELECT") &&
          at_row(208, "HOME"), "%d: control moved", n);
    int x = 240, end = 0, keys = 0, rests = 0, chords = 0;
    int segments = 0;
    for (int k = 0; k < q->note_count; k++) chords |= q->notes[k].match == TOGETHER;
    for (int i = 0; i < canvas_label_count(); i++) {
        const struct Label *a = canvas_labels() + i;
        if (!strcmp(a->text, DOT) || !strcmp(a->text, RING) || !strcmp(a->text, SMALL_DOT)) {
            int left = 48 + CELL_WIDTH * segments++;
            CHECK(a->x == left && a->y == 64, "%d: progress moved", n);
            CHECK(board.pixels[72 * SCREEN_SIZE + left] == a->color,
                  "%d: progress mark off its baseline", n);
        }
        if (!strcmp(a->text, REST)) rests++;
        else if (!strcmp(a->text, REST_PAIR)) rests += 2;
        else if (!strcmp(a->text, BLANK) || !strcmp(a->text, NOTE)) {
            if (keys && chords && q->notes[keys].match != TOGETHER && i &&
                strcmp(canvas_labels()[i - 1].text, REST) && strcmp(canvas_labels()[i - 1].text, REST_PAIR))
                CHECK(a->x - end >= CELL_WIDTH, "%d: joined two different chords", n);
            int done = keys < accepted;
            int expected = done ? ACCENT : keys == accepted ? NUMBER : QUIET;
            CHECK(!strcmp(a->text, done ? NOTE : BLANK) && a->color == expected,
                  "%d: unclear credit for key %d", n, keys);
            const uint16_t *origin = board.pixels + a->y * SCREEN_SIZE + a->x;
            int scale = a->scale;
            for (int y = 0; y < CELL_HEIGHT * scale; y++)
                for (int col = 0; col < CELL_WIDTH * scale; col++) {
                    int dx = abs(2 * col + 1 - CELL_WIDTH * scale);
                    int dy = abs(2 * y + 1 - CELL_HEIGHT * scale);
                    int width = 8 * scale, height = 8 * scale;
                    int inside = dx < width && dy < height;
                    int border = dx >= width - 4 * scale || dy >= height - 4 * scale;
                    int ink = inside && (done || border);
                    CHECK(origin[y * SCREEN_SIZE + col] == (ink ? expected : PAPER),
                          "%d: response slot %d at %d,%d", n, keys, col, y);
                }
            keys++;
        } else continue;
        int expected_y = 144 - a->scale * CELL_HEIGHT;
        CHECK(a->y == expected_y, "%d: unaligned mark", n);
        if (x == 240) x = a->x;
        end = a->x + a->scale * canvas_width(a->text);
    }
    if (*choices && prompt) {
        CHECK(x == prompt->x + label_width(prompt) + CELL_WIDTH, "%d: detached boxes", n);
        for (int i = 0; i < canvas_label_count(); i++) {
            const struct Label *subject = canvas_labels() + i;
            if (subject->y != 96) continue;
            int step = subject->scale * CELL_WIDTH;
            for (int j = 0; subject->text[j]; j++) {
                if (subject->text[j] == ' ') continue;
                int left = subject->x + j * step;
                CHECK(end <= left || x >= left + step, "%d: box points to pitch %c", n, subject->text[j]);
            }
        }
        x = prompt->x;
    }
    CHECK(segments == QUESTIONS, "%d: wrong number of progress marks", n);
    CHECK(keys == q->note_count && rests == q->rest_count && abs(x + end - SCREEN_SIZE) <= CELL_WIDTH,
          "%d: incomplete or off-center answer", n);
    check_screen();
}

static struct Coverage follow(int n)
{
    board.now = 0;
    open_lesson(n);
    struct Coverage c = {0};
    struct Question last = {0};
    int expected = count_responses(n);
    while (c.responses < expected && !has_passed()) {
        int first = !c.responses;
        if (!first) board_run(1100);
        int waiting = !!find_label("Skip");
        if (waiting) {
            CHECK(!find_label("Play ") && has_sel() && find_label("SEL")->color == QUIET &&
                  !find_label("New key") && !find_label("Listen first"),
                  "%d: conflicting cues before answer %d", n, c.responses + 1);
            check_screen();
        }
        struct Question q = await_music();
        check_screen();
        int change = !first && !is_same_key(last.last_key, q.key);
        int intro = !q.hides_home && !(q.parts > 1 && q.is_second_part);
        CHECK(waiting == (first || intro), "%d: wrong scoring boundary at response %d", n, c.responses + 1);
        CHECK(!find_label("Answer anytime") && !find_label("Same instrument") && !find_label("Example ") &&
              !find_label(NOTE) && !find_label("Dashes mean listen"), "%d: wrong task", n);
        int switched = !first && last.task != q.task;
        if (switched) {
            CHECK(q.is_second_part != last.is_second_part, "%d: unexpected change of part", n);
            CHECK(q.band.instruments[q.voice].level > last.band.instruments[q.voice].level &&
                  last.band.instruments[last.voice].level > q.band.instruments[last.voice].level,
                  "%d: music did not bring the new part forward", n);
        }
        static uint16_t lcd[SCREEN_SIZE * SCREEN_SIZE];
        memcpy(lcd, board.pixels, sizeof lcd);
        await_turn();
        CHECK(!memcmp(lcd, board.pixels, sizeof lcd) && find_label(BLANK) && !find_label(NOTE),
              "%d: LCD changed while listening", n);
        check_passage(n, &q, intro ? 3 : 0);
        if (intro && board.tone_count >= 13) {
            int beat = first ? 750 : 480;
            for (int i = 0; i < 3; i++) {
                const struct Tone *root = &board.tones[i * 4];
                int tonic = q.key.tonic + (i == 1 ? PERFECT_FIFTH : 0);
                CHECK(pitch_class(root->pitch - tonic) == 0 &&
                      distance(root->start - board.tones[0].start, i * beat) <= 10,
                      "%d: incorrect root or beat in chord %d", n, i + 1);
            }
        }
        check_help(n, &q);
        if (first || q.is_second_part) {
            struct Attempt a = remembered().attempt;
            forget_sounds();
            press_button(PLAY);
            if (hearings_left(&a)) {
                await_turn();
                check_passage(n, &q, 0);
                c.repeats++;
            } else CHECK(!board.tone_count && find_label("No replays"), "%d: extra play", n);
        }
        board.cue = NO_CUE;
        check_response(n, &q, 0);
        for (int i = 0; i < q.note_count; i++) {
            play_key(q.notes[i].pitch);
            check_response(n, &q, i + 1);
        }
        CHECK(board.cue == CORRECT_CUE && hearts() == HEARTS, "%d: missed credit", n);
        CHECK(!find_label("Correct") && !find_label(BLANK) && find_label(NOTE) && find_label(NOTE)->color == ACCENT,
              "%d: task replaced on confirmation", n);
        check_screen();
        forget_sounds();
        c.responses++;
        c.introductions += intro;
        c.changes += change && intro;
        c.hidden += q.hides_home;
        c.dashes += !!q.rest_count;
        c.switches += switched;
        c.second += q.is_second_part;
        last = q;
    }
    board_run(1100);
    CHECK(has_passed() && c.responses == expected, "%d: incomplete run", n);
    return c;
}

static void early_and_wrong(int n)
{
    open_lesson(n);
    if (!question_due().hides_home) {
        board_run(400);
        hold_key(0);
        hold_button(SEL);
    check_screen();
        await_music();
        board_run(100);
        for (int p = 0; p < PITCHES; p++)
            CHECK(!board.sounding[KEYBOARD_TRACK][p] && !board.sounding[REFERENCE_TRACK][p],
                  "%d: held control crossed the boundary", n);
        release_key(0);
        release_button(SEL);
        CHECK(hearts() == HEARTS && !dots(), "%d: premature grade", n);
    }
    struct Question q = await_music();
    forget_sounds();
    play_wrong_key(&q);
    CHECK(hearts() == HEARTS - 1 && board.cue == WRONG_CUE, "%d: missing penalty", n);
    CHECK(find_label("Wrong note") && !find_label("Answer") && marked_name() < 0,
          "%d: premature answer during the buzzer", n);
    board_run(900);
    CHECK(find_label("Wrong note") && find_label("Wrong note")->color == CAUTION && at_row(96, "Answer") && marked_name() >= 0, "%d: no correction", n);
    check_screen();
    int pitches[MAX_NOTES] = {0};
    CHECK(read_names(&q, pitches) == q.note_count, "%d: incomplete correction", n);
    for (int i = 0; i < canvas_label_count(); i++) {
        const struct Label *a = canvas_labels() + i;
        if (a->y != 112 || a->color != CAUTION) continue;
        if (q.note_count == 1)
            CHECK(a->scale == 2 && 2 * a->x + label_width(a) == SCREEN_SIZE,
                  "%d: small or off-center single pitch", n);
    }
    for (int i = 0; i < q.note_count; i++)
        CHECK(pitches[i] == pitch_class(q.notes[i].pitch), "%d: wrong name %d", n, i);
    int corrected = 0;
    for (int i = 0; i < board.tone_count; i++) {
        const struct Tone *tone = &board.tones[i];
        if (tone->track == KEYBOARD_TRACK) continue;
        if (q.task != PLAY_HOME)
            CHECK(tone->track == q.voice, "%d: changed instrument for correction", n);
        corrected++;
    }
    CHECK(corrected, "%d: silent correction", n);
    struct Question after = await_music();
    CHECK(hearts() == HEARTS - 1, "%d: lost another heart", n);
    play_answer(&after);
    CHECK(board.cue == CORRECT_CUE, "%d: answer after error refused", n);

    open_lesson(n);
    if (!question_due().hides_home) {
        board_run(700);
        press_button(PLAY);
        forget_sounds();
    }
    q = await_turn();
    check_passage(n, &q, 0);
    play_wrong_key(&q);
    press_button(HOME);
    forget_sounds();
    press_button(PLAY);
    board_run(400);
    CHECK(!board.tone_count, "%d: music overlaps buzzer on immediate resume", n);
    await_music();
    CHECK(hearts() == HEARTS - 1, "%d: immediate resume lost the miss", n);
}

/* Read the heard triads, including inversions. The closing single note
 * carries no harmonic information. Look for the latest major dominant
 * prepared by a chord in its key, allowing a deceptive resolution. */
static int heard_home(int count)
{
    unsigned chords[MAX_SOUNDS];
    int size = 0;
    for (int i = 0; i < count;) {
        uint32_t onset = board.tones[i].start;
        unsigned notes = 0;
        for (; i < count && board.tones[i].start == onset; i++)
            if (board.tones[i].track < VOICES)
                notes |= 1U << pitch_class(board.tones[i].pitch);
        if (__builtin_popcount(notes) == 3) chords[size++] = notes;
    }
    for (int i = size - 2; i > 0; i--) {
        for (int root = 0; root < OCTAVE; root++) {
            unsigned dominant = (1U << root) | (1U << pitch_class(root + MAJOR_THIRD)) |
                                (1U << pitch_class(root + PERFECT_FIFTH));
            if (chords[i] != dominant) continue;
            int home = pitch_class(root + PERFECT_FOURTH);
            for (int minor = 0; minor <= 1; minor++) {
                unsigned scale = 0;
                for (int step = 0; step < STEPS_PER_OCTAVE; step++)
                    scale |= 1U << pitch_class(home + (minor ? MINOR : MAJOR)[step]);
                if (!((chords[i - 1] | chords[i + 1]) & ~scale)) return home;
            }
        }
    }
    return -1;
}

/* Independent of the LCD, LEDs, saved state and answer generator. SEL
 * identifies the part's instrument by ear. Here we can check the program
 * numbers exactly. This cannot test human perception of the mix. */
static int follow_sound(int lesson, int home)
{
    board.now = 0;
    open_lesson(lesson);
    int octave = 0;
    for (int round = 0; round <= 2 * QUESTIONS; round++) {
        /* Allow the chime, a possible cadence, then the entire sounding
         * passage. No need to know its length or when scoring opens. */
        board_run(4600);
        if (board.cue == COMPLETE_CUE) return round;
        int quiet = 0;
        for (int t = 0; t < 90000 && quiet < 1500; t += 100) {
            board_run(100);
            quiet = sounding_notes() ? 0 : quiet + 100;
        }
        int count = board.tone_count;
        hold_button(SEL);
    check_screen();
        board_run(100);
        CHECK(board.tone_count == count + 1 && board.tones[count].track == REFERENCE_TRACK,
              "%d: no comparison available", lesson);
        int instrument = board.programs[REFERENCE_TRACK];
        release_button(SEL);
        board_run(100);
        board.cue = NO_CUE;
        if (home) {
            int tonic = heard_home(count);
            if (tonic < 0) {
                CHECK(0, "%d: no clear cadence at %d", lesson, round + 1);
                return -1;
            }
            int key = MIDDLE_C - LOWEST_KEY + tonic;
            hold_key(key);
            release_key(key);
        }
        for (int i = 0; !home && i < count;) {
            uint32_t onset = board.tones[i].start;
            int pitches[OCTAVE], size = 0;
            for (; i < count && board.tones[i].start == onset; i++) {
                struct Tone tone = board.tones[i];
                if (tone.track >= VOICES || board.programs[tone.track] != instrument) continue;
                int j = 0;
                while (j < size && pitch_class(pitches[j] - tone.pitch)) j++;
                if (j == size) pitches[size++] = tone.pitch;
                else if (tone.pitch < pitches[j]) pitches[j] = tone.pitch;
            }
            /* Strike simultaneous notes from the bottom up, once per pitch class. */
            while (size) {
                int low = 0;
                for (int j = 1; j < size; j++) if (pitches[j] < pitches[low]) low = j;
                int pitch = pitches[low];
                pitches[low] = pitches[--size];
                while (octave > -1 && pitch < LOWEST_KEY + octave * OCTAVE) {
                    press_button(OCTAVE_DOWN);
                    octave--;
                }
                while (octave < 1 && pitch > HIGHEST_KEY + octave * OCTAVE) {
                    press_button(OCTAVE_UP);
                    octave++;
                }
                int key = pitch - LOWEST_KEY - octave * OCTAVE;
                if (key < 0 || key >= KEYS) {
                    CHECK(0, "%d: unreachable %d", lesson, pitch);
                    return -1;
                }
                CHECK(board.cue == NO_CUE, "%d: unexpected extra key", lesson);
                hold_key(key);
                board_run(40);
                release_key(key);
                board_run(40);
            }
        }
        if (board.cue != CORRECT_CUE) {
            CHECK(0, "%d: no chime following instrument in response %d", lesson, round + 1);
            return -1;
        }
        forget_sounds();
    }
    CHECK(0, "%d: no completion cue", lesson);
    return -1;
}

int main(void)
{
    FILE *out = fopen(RECORDS "/boundaries.tsv", "w");
    if (!out) return 1;
    fprintf(out, "lesson\tresponses\tcadences\tchanges\thidden\tswitches\tdashes\tsecond\treplays\tcopied_by_instrument\tby_cadence\n");
    int total = 0, copied = 0, inferred = 0;
    for (int n = 1; n <= LESSONS; n++) {
        struct Coverage c = follow(n);
        early_and_wrong(n);
        int home = format_in(&lessons[n], 0).asks_home;
        int heard = follow_sound(n, home);
        CHECK(heard == c.responses, "%d: incomplete run without the screen", n);
        if (home) inferred += heard;
        else copied += heard;
        fprintf(out, "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n", n, c.responses, c.introductions,
                c.changes, c.hidden, c.switches, c.dashes, c.second, c.repeats,
                home ? 0 : heard, home ? heard : 0);
        total += c.responses;
    }
    if (fclose(out)) return 1;
    CHECK(LESSONS == 184 && total == 2412 && copied == 2292 && inferred == 120, "incomplete course coverage");
    return report("all question boundaries");
}
