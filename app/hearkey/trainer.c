/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "trainer.h"

#include "composer.h"
#include "cues.h"
#include "player.h"
#include "walk.h"

/* Milliseconds. */
enum {
    BEFORE_EXAMPLE = 80,
    BETWEEN_PARTS = 1000, /* Leaves time to read. */
    AFTER_CORRECT = 600,  /* The chime ends before the next music, ... */
    BEFORE_ANSWER = 850,  /* ... and the buzzer before the answer. */
    AFTER_WALK = 500,
    AFTER_ANSWER = 900,   /* Leaves time to read the names. */
    UNREAD = 600,         /* A second press on PLAY may still mean the screen before. */
    BUZZ_END = 650,       /* The second pulse has finished. */
    TOGETHER_TIME = 120   /* From the first to the last finger of a chord. */
};

int next_lesson(const struct Trainer *trainer)
{
    const struct Progress *progress = &trainer->progress;
    return is_finished(&progress->attempt) ? progress->bookmark : progress->attempt.lesson;
}

void trainer_init(struct Trainer *trainer)
{
    player_stop();
    *trainer = (struct Trainer){.mode = BROWSING};
    trainer->has_lesson = progress_load(&trainer->progress);
    trainer->cursor = next_lesson(trainer);
}

int is_performing(const struct Trainer *trainer)
{
    int is_waiting = trainer->mode == BROWSING || trainer->mode == ANSWERING ||
                     trainer->mode == RESULT;
    return !is_waiting;
}

int has_reference(const struct Trainer *trainer)
{
    int is_over = trainer->mode == BROWSING || trainer->mode == RESULT;
    if (SHORT_COURSE) return is_question_open(trainer);
    return !is_over && (present_lead_in() || !is_answer_performed());
}

/* On replay the learner can already answer during the introductory chords. */
int is_reference_lit(const struct Trainer *trainer)
{
    if (SHORT_COURSE) return trainer->reference_requested && can_sound_reference(trainer);
    return has_reference(trainer) && (is_question_open(trainer) || has_reference_begun());
}

int can_sound_reference(const struct Trainer *trainer)
{
    return has_reference(trainer) && !present_lead_in();
}

static void miss(struct Trainer *trainer, uint32_t now);

static void protect_message(struct Trainer *trainer, uint32_t now)
{
    trainer->play_locked = 1;
    trainer->turned_at = now;
}

/* The list of lessons. */

/* An open lesson stays chosen, and otherwise the next one is. When the learner returns, the key is
 * introduced once more. */
void browse(struct Trainer *trainer, uint32_t now)
{
    if (trainer->early_tones) miss(trainer, now);
    const struct Attempt *attempt = &trainer->progress.attempt;
    int is_open = trainer->mode != BROWSING && !is_finished(attempt);
    if (trainer->mode != BROWSING) trainer->paused_miss = trainer->mode == EXPLAINING;
    player_stop();
    if (!trainer->buzzing) cue_start(NO_CUE);
    if (trainer->mode != BROWSING) progress_pause(&trainer->progress);
    trainer->last_key_heard = (struct Key){0};
    trainer->is_in_flow = 0;
    trainer->mode = BROWSING;
    trainer->cursor = is_open ? attempt->lesson : next_lesson(trainer);
}

/* Away from the list the way begins at the lesson on the screen. */
void move_cursor(struct Trainer *trainer, int lessons_forward, uint32_t now)
{
    if (trainer->mode != BROWSING) {
        browse(trainer, now);
        trainer->cursor = trainer->progress.attempt.lesson;
    }
    trainer->cursor = lesson_at(position_of(trainer->cursor) + lessons_forward);
}

int is_paused(const struct Trainer *trainer)
{
    return trainer->mode == BROWSING && is_under_way(&trainer->progress.attempt);
}

int are_keys_silent(const struct Trainer *trainer)
{
    int is_between_parts = trainer->mode == CONFIRMING && trainer->progress.attempt.round;
    return is_paused(trainer) || is_between_parts || (SHORT_COURSE && trainer->mode == CONFIRMING);
}

int can_resume(const struct Trainer *trainer)
{
    const struct Attempt *attempt = &trainer->progress.attempt;
    return trainer->cursor == attempt->lesson && is_under_way(attempt);
}

/* From question to question. */

/* The phrases of a song follow each other as in music. Only a miss or a pause brings the
 * reference back. */
static int continues_song(const struct Trainer *trainer)
{
    return trainer->is_in_flow && lessons[trainer->progress.attempt.lesson].kind == SONG;
}

static enum LeadIn choose_lead_in(const struct Trainer *trainer)
{
    const struct Question *question = &trainer->question;
    struct Key before = trainer->last_key_heard;
    const struct Attempt *attempt = &trainer->progress.attempt;
    if (SHORT_COURSE) {
        if (question->hides_home) return NO_LEAD_IN;
        /* A saved hearing does not establish the key after a break. */
        if (!before.tonic) return SLOW_CHORDS;
        if (attempt->hearings || attempt->round) return NO_LEAD_IN;
        return NEW_CHORDS;
    }
    if (continues_song(trainer)) return NO_LEAD_IN;
    if (question->hides_home || question->is_second_part)
        return before.tonic ? REFERENCE : FIRST_REFERENCE;
    if (!before.tonic) return SLOW_KEY_AND_REFERENCE;
    return is_same_key(question->key, before) ? REFERENCE : KEY_AND_REFERENCE;
}

/* The register of the music never moves the keyboard under the learner’s fingers. */
static void prepare_question(struct Trainer *trainer)
{
    trainer->silent_resume = 0;
    compose(&trainer->question, &trainer->progress.attempt);
    cue_set_key(trainer->question.last_key);
}

/* Accept PLAY immediately in the list. Keep the new key and the lamps
 * together, after both pulses, even on a second trip through HOME. */
static int before_music(const struct Trainer *trainer, uint32_t now)
{
    uint32_t elapsed = now - trainer->missed_at;
    int wait = trainer->buzzing && elapsed < BUZZ_END ? BUZZ_END - elapsed : 0;
    return BEFORE_EXAMPLE + wait;
}

/* Save the outcome of leaving now. An upper tone alone would be a miss. Its bass
 * within the grace period replaces that record with the notes actually found. */
void save_answer(const struct Trainer *trainer)
{
    if (!trainer->early_tones) {
        progress_save(&trainer->progress);
        return;
    }
    struct Progress interrupted = trainer->progress;
    attempt_miss(&interrupted.attempt, trainer->question.key);
    progress_save(&interrupted);
}

/* The hearing counts from the first note on. It is saved right before, or switching off would
 * undo it. */
static void begin_question(struct Trainer *trainer)
{
    trainer->mode = LISTENING;
    attempt_hear(&trainer->progress.attempt, trainer->question.key);
    save_answer(trainer);
}

/* During a scan, trainer_update starts the hearing after the final contact.
 * The first notes still start before the new task is displayed. */
static void listen(struct Trainer *trainer, uint32_t now)
{
    enum LeadIn lead = choose_lead_in(trainer);
    int delay = lead != NO_LEAD_IN || trainer->buzzing ? before_music(trainer, now) : 0;
    /* With no cadence, the protected preview must finish before Replay lights up. */
    if (SHORT_COURSE && lead == NO_LEAD_IN && trainer->play_locked && delay < UNREAD)
        delay = UNREAD;
    perform_example(&trainer->question, lead, delay, now);
    trainer->last_key_heard = trainer->question.key;
    if (!trainer->reading_contacts && has_question_begun()) {
        begin_question(trainer);
        player_play();
    } else trainer->mode = LEADING_IN;
}

static void skip_lead_in(struct Trainer *trainer, uint32_t now)
{
    perform_example(&trainer->question, NO_LEAD_IN, BEFORE_EXAMPLE, now);
}

static void ask_question(struct Trainer *trainer, uint32_t now)
{
    progress_save(&trainer->progress);
    prepare_question(trainer);
    listen(trainer, now);
}

/* What is new is heard before it is asked. */
static void present(struct Trainer *trainer, uint32_t now)
{
    const struct Attempt *attempt = &trainer->progress.attempt;
    int number = example_count(&lessons[attempt->lesson]) - trainer->examples_left--;
    compose_example(&trainer->question, attempt, number);
    trainer->mode = PRESENTING;
    perform_answer(&trainer->question, choose_lead_in(trainer), before_music(trainer, now),
                   AFTER_ANSWER, now);
}

static void show_result(struct Trainer *trainer, uint32_t now)
{
    int has_failed = is_failed(&trainer->progress.attempt);
    progress_save(&trainer->progress);
    cue_start(has_failed ? FAILED_CUE : COMPLETE_CUE);
    trainer->mode = RESULT;
    protect_message(trainer, now);
}

static void go_on(struct Trainer *trainer, uint32_t now)
{
    const struct Attempt *attempt = &trainer->progress.attempt;
    if (is_failed(attempt) || is_finished(attempt)) show_result(trainer, now);
    else if (trainer->examples_left) present(trainer, now);
    else ask_question(trainer, now);
}

/* Whoever comes back again and again finds the question silent, with the notes that were right.
 * A pause is no way to hear it more often. */
void resume_lesson(struct Trainer *trainer, uint32_t now)
{
    struct Attempt *attempt = &trainer->progress.attempt;
    protect_message(trainer, now);
    if (notes_found(&attempt->answer)) trainer->octave = attempt->answer.octave;
    prepare_question(trainer);
    trainer->mode = ANSWERING;
    if (hearings_left(attempt)) listen(trainer, now);
    else trainer->silent_resume = 1;
}

/* The lesson before is given up at once, or switching off would bring its question back. */
void start_lesson(struct Trainer *trainer, int lesson, uint32_t now)
{
    trainer->has_lesson = 1;
    progress_start_lesson(&trainer->progress, lesson, now);
    progress_save(&trainer->progress);
    protect_message(trainer, now);
    trainer->last_key_heard = (struct Key){0};
    trainer->is_in_flow = 0;
    /* A completion mark on a shared instrument may belong to another player. */
    trainer->examples_left = trainer->progress.attempt.passed ? 0 : example_count(&lessons[lesson]);
    go_on(trainer, now);
}

/* From one degree the scale leads home, after an example as after a right answer. */
static void return_home(struct Trainer *trainer, uint32_t now)
{
    if (!walk_home(&trainer->question)) {
        go_on(trainer, now);
        return;
    }
    trainer->mode = RETURNING;
    perform_answer(&trainer->question, NO_LEAD_IN, BEFORE_EXAMPLE, AFTER_WALK, now);
}

/* The answer. */

/* The study confirms each response. A dot still requires the whole question. */
static void confirm(struct Trainer *trainer, uint32_t now)
{
    struct Attempt *attempt = &trainer->progress.attempt;
    int is_new = !is_finished_lesson(&trainer->progress, attempt->lesson);
    progress_pass(&trainer->progress, trainer->question.last_key);
    trainer->completed_course = is_new && is_finished(attempt) &&
                                is_finished_course(&trainer->progress);
    trainer->last_key_heard = trainer->question.last_key;
    trainer->is_in_flow = 1;
    trainer->mode = CONFIRMING;
    if (SHORT_COURSE || !attempt->round) cue_start(CORRECT_CUE);
    int rest = SHORT_COURSE || attempt->round ? BETWEEN_PARTS : AFTER_CORRECT;
    if (!SHORT_COURSE && continues_song(trainer) && !is_finished(attempt)) rest += BEFORE_EXAMPLE;
    perform_rest(rest, now);
}

static void finish_confirmation(struct Trainer *trainer, uint32_t now)
{
    if (SHORT_COURSE || trainer->progress.attempt.round) go_on(trainer, now);
    else return_home(trainer, now);
}

/* The mistake is saved at once, or switching off would undo it. */
static void miss(struct Trainer *trainer, uint32_t now)
{
    trainer->missed_note = notes_found(&trainer->progress.attempt.answer);
    attempt_miss(&trainer->progress.attempt, trainer->question.key);
    trainer->early_tones = 0;
    trainer->is_in_flow = 0;
    trainer->mode = EXPLAINING;
    protect_message(trainer, now);
    trainer->missed_at = now;
    trainer->buzzing = 1;
    cue_start(WRONG_CUE);
    progress_save(&trainer->progress);
    perform_correction(&trainer->question, trainer->missed_note, BEFORE_ANSWER, AFTER_ANSWER, now);
}

int is_question_open(const struct Trainer *trainer)
{
    int is_known = trainer->progress.attempt.hearings || trainer->question.is_second_part;
    return trainer->mode == LISTENING || trainer->mode == ANSWERING ||
           (trainer->mode == LEADING_IN && is_known);
}

/* Fingers that fall together arrive one after the other. */
static void wait_for_lowest(struct Trainer *trainer, int pitch, uint32_t tick)
{
    if (!trainer->early_tones) trainer->early_tick = tick;
    trainer->early_tones |= 1 << pitch_class(pitch);
}

void check_bass(struct Trainer *trainer, uint32_t tick, uint32_t now)
{
    if (trainer->early_tones && tick - trainer->early_tick > panel_ticks(TOGETHER_TIME))
        miss(trainer, now);
}

/* The lowest note is there, and the order of the others does not matter. */
static void take_early_tones(struct Trainer *trainer)
{
    for (int tone = 0; tone < OCTAVE; tone++)
        if (trainer->early_tones >> tone & 1)
            judge(&trainer->progress.attempt.answer, &trainer->question, tone, trainer->octave);
    trainer->early_tones = 0;
}

void take_key(struct Trainer *trainer, int pitch, uint32_t tick, uint32_t now)
{
    if (!is_question_open(trainer)) return;
    struct Answer *answer = &trainer->progress.attempt.answer;
    trainer->verdict = judge(answer, &trainer->question, pitch, trainer->octave);
    if (trainer->verdict == NOT_LOWEST) {
        wait_for_lowest(trainer, pitch, tick);
    } else if (is_mistake(trainer->verdict)) {
        remember_comparison(&trainer->progress.attempt, &trainer->question, pitch);
        miss(trainer, now);
        return;
    } else {
        take_early_tones(trainer);
        if (is_complete(answer, &trainer->question)) confirm(trainer, now);
    }
}

/* PLAY and the end of a performance. */

/* An answer that is skipped may not have come to its last key. */
static void finish_performance(struct Trainer *trainer, uint32_t now)
{
    if (trainer->mode == LISTENING) {
        trainer->mode = ANSWERING;
        return;
    }
    trainer->last_key_heard = trainer->question.last_key;
    if (trainer->mode == PRESENTING) return_home(trainer, now);
    else if (trainer->mode == CONFIRMING) finish_confirmation(trainer, now);
    else go_on(trainer, now);
}

/* The last hearing cannot be stopped by mistake. */
int can_press_play(const struct Trainer *trainer)
{
    int is_heard = trainer->mode == LISTENING || trainer->mode == ANSWERING;
    return !is_heard || hearings_left(&trainer->progress.attempt);
}

void press_play(struct Trainer *trainer, uint32_t now)
{
    const struct Attempt *attempt = &trainer->progress.attempt;
    if (!can_press_play(trainer) || trainer->play_locked) return;
    if (trainer->early_tones) {
        miss(trainer, now);
        return;
    }
    if (SHORT_COURSE && trainer->mode == CONFIRMING && player_time() < CHIME_TIME) {
        player_shorten_rest(CHIME_TIME);
        return;
    }
    cue_start(NO_CUE);
    if (trainer->mode == LEADING_IN) {
        skip_lead_in(trainer, now);
    } else if (trainer->mode == LISTENING || trainer->mode == ANSWERING) {
        listen(trainer, now);
    } else if (is_performing(trainer)) {
        player_stop();
        go_on(trainer, now);
    } else if (is_failed(attempt)) {
        start_lesson(trainer, attempt->lesson, now);
    } else {
        start_lesson(trainer, trainer->progress.bookmark, now);
    }
}

void trainer_update(struct Trainer *trainer, uint32_t now)
{
    if (now - trainer->missed_at >= BUZZ_END) trainer->buzzing = 0;
    if (!trainer->buzzing && now - trainer->turned_at >= UNREAD) trainer->play_locked = 0;
    player_advance(now);
    if (trainer->mode == LEADING_IN && has_question_begun()) begin_question(trainer);
    player_play();
    if (is_performing(trainer) && player_is_done()) finish_performance(trainer, now);
}

void shift_octave(struct Trainer *trainer, int octaves)
{
    trainer->octave = clamp(trainer->octave + octaves, -1, 1);
}
