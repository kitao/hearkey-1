/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * Compares the lessons of the program with the table and the rules of curriculum/course.md.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "hearkey/composer.h"
#include "hearkey/lesson.h"

enum { STAGES = 16, MAX_ROW = 1000, MAX_TITLE = 60 };
enum Column { TITLE, PART, KEYS_OF_LESSON, MATERIAL, COLUMNS };

/* The table. */

struct Row {
    int number, stage;
    char *columns[COLUMNS];
};

/* Cut "| 1 | Title | Part | Keys | ..." into its columns. */
static struct Row read_row(char *text)
{
    struct Row row = {.number = atoi(text + 2)};
    for (int i = 0; i < COLUMNS; i++) {
        char *next = strstr(text, " | ");
        if (!next) return (struct Row){0};
        text = next + 3;
        row.columns[i] = text;
    }
    for (int i = 0; i < COLUMNS; i++) {
        char *end = strstr(row.columns[i], " |");
        if (!end || end == row.columns[i]) return (struct Row){0};
        *end = '\0';
    }
    return row;
}

/* Every way to play something, once: "H2/3/W2/3". */
static void write_part(char *part, const struct Lesson *lesson)
{
    const char *formats[MAX_SUBJECTS] = {lesson->format};
    int count = subject_count(lesson);
    for (int i = 0; i < count; i++) formats[i] = subjects[lesson->subjects[i]].format;
    part[0] = '\0';
    for (int i = 0; i < count || !i; i++) {
        int is_new = 1;
        for (int j = 0; j < i; j++) is_new &= strcmp(formats[i], formats[j]) != 0;
        if (!is_new) continue;
        if (i) strcat(part, "/");
        strcat(part, formats[i]);
    }
}

/* One bit for each key. Six sharps are the same key as six flats. */
static uint32_t key_bit(int signature, int is_minor)
{
    return 1U << (2 * (signature == -6 ? 12 : signature + 6) + is_minor);
}

static uint32_t keys_in(struct KeyRange range, int modes)
{
    uint32_t keys = 0;
    for (int signature = range.least; signature <= range.most; signature++)
        for (int is_minor = 0; is_minor <= 1; is_minor++)
            if (modes & (is_minor ? MINOR_KEYS : MAJOR_KEYS))
                keys |= key_bit(signature, is_minor) | key_bit(-signature, is_minor);
    return keys;
}

/* A column with words names all keys of a range that the subjects have. */
static uint32_t read_keys(const char *text, int modes)
{
    static const struct {
        const char *words;
        struct KeyRange range;
        int modes;
    } ranges[] = {
        {"near", {0, 1}, 0},
        {"through 3", {0, 3}, ALL_KEYS},
        {"major through 4", {0, 4}, MAJOR_KEYS},
        {"minor through 3", {0, 3}, MINOR_KEYS},
        {"all", {0, 6}, ALL_KEYS},
        {"major", {0, 6}, MAJOR_KEYS},
        {"minor", {0, 6}, MINOR_KEYS},
        {"its keys", {0, 6}, 0},
        {"one signature", {0, 6}, 0},
        {"a near signature", {0, 1}, 0},
        {"a remote signature", {4, 6}, 0},
        {"two or three accidentals", {2, 3}, 0},
        {"four to six accidentals", {4, 6}, 0}};
    for (unsigned i = 0; i < sizeof ranges / sizeof *ranges; i++)
        if (!strcmp(text, ranges[i].words))
            return keys_in(ranges[i].range, ranges[i].modes ? ranges[i].modes : modes);
    /* Read one key at a time. Reject stray letters and repeated keys. */
    static const int fifths[] = {['A'] = 3, ['B'] = 5, ['C'] = 0, ['D'] = 2,
                                 ['E'] = 4, ['F'] = -1, ['G'] = 1};
    uint32_t keys = 0;
    for (;;) {
        if (*text < 'A' || *text > 'G') return 0;
        int signature = fifths[(int)*text++];
        if (*text == 'b' || *text == '#') signature += *text++ == 'b' ? -7 : 7;
        int minor = *text == 'm';
        if (minor) {
            signature -= 3;
            text++;
        }
        if (signature < -6 || signature > 6) return 0;
        uint32_t bit = key_bit(signature, minor);
        if (keys & bit) return 0;
        keys |= bit;
        if (!*text) return keys;
        if (*text++ != ' ') return 0;
    }
}

/* The modes of the form or of all its subjects. */
static int modes_of(const struct Lesson *lesson)
{
    int modes = lesson->form ? lesson->form->mode : 0;
    for (int i = 0; i < subject_count(lesson); i++) modes |= subjects[lesson->subjects[i]].modes;
    return modes;
}

/* The opening bass exercises name the upper harmony. Count distinct notes
 * across the bar, since the last four questions can break the chord. */
static void check_upper_harmony(const struct Row *row)
{
    const char *material = row->columns[MATERIAL];
    if (row->stage != 1 || row->columns[PART][0] != 'B') return;
    int dyad = strstr(material, "dyad") != NULL;
    int triad = strstr(material, "triad") != NULL;
    if (!dyad && !triad) return;
    int changes = strstr(material, "two triads") != NULL;
    for (int seed = 1; seed <= 12; seed++) {
        struct Attempt a = attempt_start(row->number, seed);
        while (!is_finished(&a)) {
            struct Question q;
            compose(&q, &a);
            uint16_t upper[2] = {0};
            for (int i = 0; i < q.sound_count; i++) {
                struct Sound s = q.sounds[i];
                if (s.voice != CHORDS) continue;
                int bar = changes && s.at >= q.notes[1].at;
                upper[bar] |= one_tone(s.pitch);
            }
            for (int bar = 0; bar <= changes; bar++)
                CHECK(count_tones(upper[bar]) == (dyad ? 2 : 3),
                      "lesson %d, question %d: %d upper notes for %s", row->number,
                      a.passed + 1, count_tones(upper[bar]), material);
            if (strstr(material, " tonic triad"))
                CHECK(upper[0] == (one_tone(0) | one_tone(4) | one_tone(7)),
                      "lesson %d: the upper notes are not C E G", row->number);
            attempt_hear(&a, q.key);
            attempt_pass(&a, q.last_key);
        }
    }
}

/* An opening example starts a series and its last exercise returns in
 * review. Print the range only when a title covers several series. */
static int names_subject(const char *name, const struct Subject *subject, int before)
{
    const char *range = strstr(name, " #");
    size_t length = range ? (size_t)(range - name) : strlen(name);
    int first = 0, last = 0, start = 0, total = 0;
    for (int n = 1; n <= LESSONS; n++) {
        const struct Lesson *source = &lessons[n];
        if (source->kind != SUBJECT || strncmp(source->title, name, length) ||
            strncmp(source->title + length, " #", 2)) continue;
        total++;
        if (source->new_subject) start = total;
        if (n < before && subject_in(source, 0) == subject) {
            first = start;
            last = total;
        }
    }
    if (!first) return 0;
    if (first == 1 && last == total) return !range;
    char expected[MAX_TITLE];
    snprintf(expected, sizeof expected, " #%d-%d", first, last);
    return range && !strcmp(range, expected);
}

/* Check which subjects actually occupy the twelve slots. Matching the
 * number of keys alone cannot distinguish two exercises of the same size. */
static void check_review_material(const struct Row *row)
{
    const struct Lesson *lesson = &lessons[row->number];
    char *name = row->columns[MATERIAL];
    /* The printed table uses an en dash where the LCD has a hyphen. */
    for (char *dash; (dash = strstr(name, "–"));) {
        *dash = '-';
        memmove(dash + 1, dash + strlen("–"), strlen(dash + strlen("–")) + 1);
    }
    char *count = strrchr(name, ',');
    int each = 0, end = 0;
    if (count) sscanf(count, ", %d of each%n", &each, &end);
    int total = subject_count(lesson);
    if (!end || count[end] || total < 2 || total > 4 || each != QUESTIONS / total) {
        CHECK(0, "lesson %d: wrong share in %s", row->number, name);
        return;
    }
    *count = '\0';
    for (int i = 0; i < total; i++) {
        char *next = strstr(name, " / ");
        if (!!next != (i + 1 < total)) {
            CHECK(0, "lesson %d: expected %d subjects", row->number, total);
            return;
        }
        if (next) *next = '\0';
        const struct Subject *subject = subject_in(lesson, i);
        int found = 0;
        for (int slot = 0; slot < QUESTIONS; slot++)
            found += subject_in(lesson, slot) == subject;
        CHECK(names_subject(name, subject, row->number) && found == each,
              "lesson %d: expected %d questions on %s", row->number, each, name);
        if (next) name = next + 3;
    }
}

static void check_row(const struct Row *row)
{
    const struct Lesson *lesson = &lessons[row->number];
    int modes = modes_of(lesson);
    char part[MAX_ROW];
    write_part(part, lesson);
    for (const char *c = lesson->title; *c; c++)
        CHECK(isgraph((unsigned char)*c) || *c == ' ', "the LCD cannot write \"%s\"",
              lesson->title);
    CHECK(!strcmp(lesson->title, row->columns[TITLE]), "lesson %d is \"%s\" instead of \"%s\"",
          row->number, lesson->title, row->columns[TITLE]);
    CHECK(!strcmp(part, row->columns[PART]), "%s asks for %s instead of %s", lesson->title, part,
          row->columns[PART]);
    CHECK(keys_in(lesson->keys, modes) == read_keys(row->columns[KEYS_OF_LESSON], modes),
          "%s has the modes %d with %d to %d accidentals instead of the keys %s", lesson->title,
          modes, lesson->keys.least, lesson->keys.most, row->columns[KEYS_OF_LESSON]);
    check_upper_harmony(row);
    if (lesson->kind == REVIEW) check_review_material(row);
}

/* The kinds of lessons. */

static int starts_with(const char *text, const char *beginning)
{
    return !strncmp(text, beginning, strlen(beginning));
}

static void expect_sound(const struct Lesson *lesson, int beats, int hearings)
{
    CHECK(lesson->beats == beats && lesson->hearings == hearings,
          "%s has %d beats and %d hearings instead of %d and %d", lesson->title, lesson->beats,
          lesson->hearings, beats, hearings);
}

static void check_song(const struct Lesson *lesson, int stage)
{
    int beats = stage <= 5 ? 80 : stage <= 9 || stage == 15 ? 100 : 120;
    expect_sound(lesson, beats, stage <= 2 ? 0 : stage <= 6 ? 2 : 1);
    CHECK(!lesson->form == (stage < STAGES), "%s has a wrong form", lesson->title);
}

/* The first fifteen stages close with melody and accompaniment in that
 * order. The final stage combines familiar tasks in new songs. */
static void check_stage(int stage, int first, int last)
{
    if (stage < STAGES) {
        CHECK(last - first >= 2, "stage %d needs exercises before its songs", stage);
        for (int n = first; n <= last; n++) {
            const struct Lesson *lesson = &lessons[n];
            CHECK((lesson->kind == SONG) == (n >= last - 1),
                  "stage %d: misplaced lesson %d", stage, n);
            if (lesson->kind != SONG) continue;
            for (int i = 0; i < subject_count(lesson); i++) {
                struct Format task = format_in(lesson, i);
                CHECK(n == last ? task.bass || task.chords : task.melody && !has_two_parts(&task),
                      "stage %d: wrong part in %s", stage, lesson->title);
            }
        }
        return;
    }
    for (int n = first; n <= last; n++) {
        const struct Lesson *lesson = &lessons[n];
        CHECK(lesson->kind != SUBJECT, "new subject in the last stage: %s", lesson->title);
        if (lesson->kind != SONG || !lesson->form) continue;
        int prepared = 0;
        for (int j = 1; j < first; j++)
            if (lessons[j].kind == SUBJECT &&
                !strcmp(subject_in(&lessons[j], 0)->format, lesson->format)) prepared = 1;
        CHECK(prepared, "no earlier exercise for %s in %s", lesson->format, lesson->title);
    }
}

static void check_subject(const struct Lesson *lesson)
{
    if (!strcmp(lesson->title, "Two Notes #12")) expect_sound(lesson, 80, 2);
    else if (!strcmp(lesson->title, "Two Notes #14")) expect_sound(lesson, 100, 1);
    else expect_sound(lesson, 80, 0);
}

/* A subject returns three times at most, after longer and longer times. */
static void check_reviews(void)
{
    static const int gaps[] = {0, 12, 40, 80}, beats[] = {0, 80, 100, 120};
    static const int hearings[] = {0, 2, 1, 1};
    static int last_lesson[SUBJECTS], returns[SUBJECTS];
    for (int number = 1; number <= LESSONS; number++) {
        const struct Lesson *lesson = &lessons[number];
        for (int i = 0; i < subject_count(lesson); i++) {
            int subject = lesson->subjects[i], turn = returns[subject] += lesson->kind == REVIEW;
            if (lesson->kind == REVIEW) {
                int is_known = turn <= 3 && last_lesson[subject];
                CHECK(is_known, "%s has nothing to repeat", lesson->title);
                if (!is_known) continue;
                CHECK(number - last_lesson[subject] > gaps[turn], "%s comes after %d lessons",
                      lesson->title, number - last_lesson[subject]);
                expect_sound(lesson, beats[turn], hearings[turn]);
            }
            if (lesson->kind != SONG) last_lesson[subject] = number;
        }
    }
}

/* A subject has two lessons, one in near keys and one in all, and the first one opens with
 * its sound. A row of single lessons does so only once, and where new degrees come in. */
static void check_first_lessons(void)
{
    static int uses[SUBJECTS], seen[SUBJECTS];
    for (int i = 1; i <= LESSONS; i++)
        if (lessons[i].kind == SUBJECT) uses[lessons[i].subjects[0]]++;
    for (int i = 1; i <= LESSONS; i++) {
        const struct Lesson *lesson = &lessons[i];
        int subject = lesson->subjects[0], is_first_of_row = !!strstr(lesson->title, " #1");
        if (lesson->kind != SUBJECT) {
            CHECK(lesson->new_subject == (i == 34 || i == 35 ? 2 : 0),
                  "%s has the wrong opening example", lesson->title);
            continue;
        }
        is_first_of_row &= strlen(strstr(lesson->title, " #")) == 3;
        int is_first = uses[subject] == 2 ? !seen[subject] : is_first_of_row;
        CHECK(uses[subject] <= 2, "%s has too many lessons", lesson->title);
        if (subjects[subject].example_line || subjects[subject].example_harmony)
            is_first = !seen[subject];
        CHECK(lesson->new_subject == is_first, "%s opens %s an example", lesson->title,
              is_first ? "without" : "with");
        if (seen[subject]) CHECK(lesson->keys.most == 6, "%s leaves keys out", lesson->title);
        seen[subject] = 1;
    }
}

/* "Two Notes #3" follows "Two Notes #2". */
static void check_numbers(void)
{
    for (int i = 1; i <= LESSONS; i++) {
        const char *title = lessons[i].title, *mark = strstr(title, " #");
        CHECK(mark, "%s has no number", title);
        int last = 0;
        for (int j = 1; mark && j < i; j++)
            if (starts_with(lessons[j].title, title) || !strncmp(lessons[j].title, title,
                                                                 mark + 2 - title))
                last = atoi(lessons[j].title + (mark + 2 - title));
        CHECK(!mark || atoi(mark + 2) == last + 1, "%s follows #%d", title, last);
    }
}

static void check_foundation(void)
{
    int high = 0, low = 0;
    for (int i = 1; i <= 67; i++) {
        for (int slot = 0; slot < QUESTIONS; slot++) {
            struct Format f = format_in(&lessons[i], slot);
            high += !!f.melody;
            low += !!f.bass;
            int count = f.melody + f.bass;
            if (lessons[i].kind == SONG) {
                CHECK(count == 2 + slot % 2, "no bridge to three notes");
                CHECK((i % 2 ? f.bass : f.melody) == count, "wrong register for lesson %d", i);
            } else CHECK(count <= 2, "early jump in length in lesson %d", i);
        }
        if (i == 35 || i == 67) {
            CHECK(3 * low >= 2 * high && 3 * high >= 2 * low,
                  "foundation stage ending at %d has %d high and %d low", i, high, low);
            high = low = 0;
        }
    }
}

/* The two hands of a pianist get the same attention. */
static void check_balance(void)
{
    int melodies = 0, accompaniments = 0;
    for (int i = 1; i <= LESSONS; i++)
        for (int slot = 0; slot < QUESTIONS; slot++) {
            struct Format format = format_in(&lessons[i], slot);
            melodies += format.melody > 0;
            accompaniments += format.bass > 0 || format.chords > 0;
        }
    CHECK(melodies * 5 > accompaniments * 4 && accompaniments * 5 > melodies * 4,
          "%d questions for the melody, %d for the accompaniment", melodies, accompaniments);
}

int main(void)
{
    char text[MAX_ROW];
    int stage = 0, first = 1, count = 0;
    FILE *file = fopen("curriculum/course.md", "r");
    if (!file) {
        perror("curriculum/course.md");
        return 1;
    }
    do {
        if (!fgets(text, sizeof text, file)) {
            fprintf(stderr, "Cannot read the lesson heading in curriculum/course.md\n");
            fclose(file);
            return 1;
        }
    } while (strcmp(text, "## The lessons\n"));
    while (fgets(text, sizeof text, file)) {
        if (starts_with(text, "### ")) {
            if (stage) check_stage(stage, first, count);
            first = count + 1;
            stage++;
            CHECK(atoi(text + 4) == stage, "expected stage %d", stage);
        }
        if (!starts_with(text, "| ") || !isdigit((unsigned char)text[2])) continue;
        struct Row row = read_row(text);
        if (row.number != count + 1 || row.number > LESSONS || !stage) {
            CHECK(0, "stage %d: expected lesson %d, read %d", stage, count + 1, row.number);
            continue;
        }
        row.stage = stage;
        count++;
        check_row(&row);
        if (lessons[count].kind == SONG) check_song(&lessons[count], row.stage);
        if (lessons[count].kind == SUBJECT) check_subject(&lessons[count]);
    }
    int incomplete = ferror(file);
    if (fclose(file) || incomplete) {
        fprintf(stderr, "Cannot read the complete curriculum/course.md\n");
        return 1;
    }
    check_stage(stage, first, count);
    CHECK(count == LESSONS && stage == STAGES, "the table has %d lessons in %d stages", count,
          stage);
    check_reviews();
    check_first_lessons();
    check_numbers();
    check_foundation();
    check_balance();
    return report("lessons");
}
