# Changelog

## 0.9.1 (2027-01-02)

- The FM-1 volume knob gives finer control at low levels. Instrument sounds, the correct-answer chime and lesson endings are better balanced.
- If a save fails, HearKey-1 retries when you return to the lesson list. The notice appears only in the list, so you can keep playing.

## 0.9.0 (2027-01-02)

- The new [184-lesson course](curriculum/shorter-course.md) starts with single notes and pairs and ends with unfamiliar jazz and J-pop phrases.
- Short chords establish the key before each new question unless finding the key is the exercise.
- The new display shows pitch choices and progress. Tap **PLAY** to resume a paused lesson or hold it to start over.

## 0.8.2 (2026-12-29)

The FM-1 app is identical to 0.8.0 and 0.8.1. If HearKey-1 is already running, you don’t need to reinstall it.

- Use the new installer for installations and V15 recovery. It checks the device and software before writing, clears the backup confirmation on reconnection and asks you to confirm the target before resuming an interrupted transfer.
- The installer now identifies HearKey-1 by name and confirms installation after the FM-1 restarts. It no longer tries to initialize unused samples.
- The [installation guide](https://kitao.dev/hearkey-1/#installation) covers connection, optional backups, installation and V15 recovery in English and Japanese.

## 0.8.1 (2026-12-29)

The FM-1 app and all 465 lessons are unchanged. If you installed 0.8.0, you do not need to update your FM-1.

- Try HearKey-1 directly on the [project page](https://kitao.dev/hearkey-1/#play). The simulator uses the original FM-1 panel layout and controls.
- The installation steps and download follow the simulator. The source code, license and credits are together at the end of the page.
- The [guide](curriculum/guide.md) distinguishes the online simulator from the offline Workbench and its keyboard shortcuts.

## 0.8.0 (2026-12-28)

Standalone ear training for the FM-1, with the manufacturer's Web Workbench for reference.

- 465 lessons, from single notes to songs in the manner of J-pop and jazz that change key again and again. The program draws music for each attempt.
- Chord practice now offers different basses and upper notes at the same point in a song, even when the listening dashes are identical. An unfinished lesson keeps the music it started with.
- In the Web Workbench, pressing HOME or choosing another lesson while audio starts cancels a pending PLAY and preserves the previous position.
- The lamps follow a single note and its path home in the same octave. The first melody and bass lessons use the same three white keys.
- When a lesson introduces the bass against a quiet backing, the upper parts play more softly so the low note is easier to follow as it fades. The full arrangement keeps its original balance.
- In a bass exercise the whole chord over a dash now uses the accompaniment sound. The bass instrument plays only the notes you need to enter.
- Chromatic Notes introduces three pitches individually, then demonstrates a four-note phrase over the tonic. Lessons 87 and 94 use the same small steps over a wider choice of chords. Lesson 102 brings the contrast back as a pair. Unfinished attempts keep their original music.
- Minor Scale Forms asks for both the natural and the raised sixth. In Melody over Dominants and Borrowed Notes the learner now plays the altered notes in the melody even when the accompaniment already contains them.
- After returning to the lesson list, the reference lamp now waits for the new sound. The screen keeps the task name during the short lead-in. A quick return or lesson change accepts PLAY immediately and lets both buzzer pulses finish before the next chord.
- The first two-note melody and bass exercises leave room for a second, third or fourth in either direction from every starting note.
- Single-note lessons give extra practice on new pitches and their familiar neighbors. An unfinished question from the preceding build keeps its original draw.
- The list shows the step sizes for both dials. A tap on PLAY resumes a paused lesson. Holding PLAY restarts it from the beginning, even after the halfway point. A new attempt includes the opening example even if someone has already completed the lesson on the same instrument.
- The FM-1 input driver keeps the order of repeated notes, descending lines and changes of controls between reads. A delayed read no longer extends the time allowed for the lowest note of a chord.
- The lesson list remembers which lesson started, even during an example. Pausing immediately after a mistake preserves the short key sound, both buzzer pulses, the reason and the remaining hearts. A note struck just after releasing PLAY to resume also sounds.
- Automatic saves use half the space per record and still read the earlier records. A chord received in one read needs only one save.
- The panel shows **Unsaved** when a write fails. The list explains what happens at power-off. If records cannot be read at startup, practice continues in memory and existing progress stays untouched until a clean restart. The Web reference also warns when the browser cannot save.
- The last songs include four in minor. The instrument for each voice stays the same across a song. The two final three-key tasks have different jazz and pop progressions.
- Twelve right answers complete a lesson. The first wrong key closes a question and costs a heart. The skill returns for another try. A third miss ends the attempt.
- Long lessons keep the first six successes after a late failure. The retry starts with three hearts. Progress includes partially played answers.
- The computer key map covers all 27 keys. SEL repeats the comparison note with the instrument of the part to play.
- The Web panel announces the selected lesson, the part to play, the result and the remaining hearts. The next question clears the previous result.
- The first lessons show how the choices grow from three notes to five and then all seven. Single-note examples and the first four correct answers let the learner hear the attack just before the backing. Examples name the part to listen for and introduce the direction of two-note answers. A single-note correction plays the target instrument alone. The confirmation shows your answer. On small touchscreens the display comes back into view after the last finger lifts.
- The downloadable installer includes the FM-1 app, the Web version and the original V15 recovery image. It works offline.
