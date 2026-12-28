# Building and testing

HearKey-1 is designed to run on the physical FM-1. The following build is a reference for the [instrument](#the-instrument). Verify physical operation separately after Web acceptance.

## Where to start

| To change | Start here |
| --- | --- |
| The course or the music in an exercise | [Lessons](../app/hearkey/lesson.c) and [musical material](../app/hearkey/subjects.c) |
| Answers, retries and progress | [Key presses](../app/hearkey/judge.c), [attempts](../app/hearkey/attempt.c) and [progress](../app/hearkey/progress.c) |
| The display or the physical controls | [Screen](../app/screen.c) and [panel input](../app/board/panel.c) |
| Browser controls | [Workbench integration](../web/hearkey/) |
| The public site | [Introduction and deployment](../site/) |

The FM-1 and the browser share the C code in `app/hearkey/`. The manufacturer's
`sdk/` includes a manifest checked during the firmware build. Keep its files intact.

## Run it in a browser

You need Python 3.10 or later and the [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html) 5.0.3 with `emcc` on the path.

```sh
python3 tools/build_web.py
```

This writes `build/hearkey-1.html`, the manufacturer's Workbench with the firmware and its sounds in it. It works without a network. Open it in a browser and press **PLAY**. The browser remembers your progress for each address, so always open the file from the same place.

## The website

With the same SDK and Node.js 24 or later, run `npm ci` and `npm run dev` in `site/`. Open
`http://127.0.0.1:4173/hearkey-1/`. The introduction uses the English text and
support links in the README. The application is at `app/`. The site builds it
from the files in `source.zip` and points the Workbench source link at that archive.
It leaves the standalone page and its saved progress alone.

Run `npm run deploy:check` for tests and a dry run. The separate Cloudflare Worker
serves only `kitao.dev/hearkey-1` and its subpaths. The homepage is maintained in
`kitao-dev`. Deploy the project before adding its link to the homepage. The
maintainer's `npm run deploy` requires committed files and Cloudflare OAuth in
the OS keychain.

## Test it

```sh
python3 tests/run.py
```

This uses a C compiler with AddressSanitizer and UndefinedBehaviorSanitizer. Each invocation runs every requested check. The runner reports build and test times separately. It reuses compiled files when the compiler version, options, sources, project headers, linked library and outputs still match. A fresh build directory starts from scratch. The tests run the real program without waiting for the music, press the keys and buttons of a simulated panel and read its display, its lamps and its memory. Give the names of tests to run only those, for example `python3 tests/run.py judge`. Include `curriculum/course.md` when checking a separate build directory. The lesson test reads the table directly.

```sh
python3 tests/page_test.py
```

This checks that the page is the Workbench as the manufacturer has published it. Chromium and WebKit each run two independent sessions in parallel. One tests the controls and the two tabs that share progress. The other follows both reference notes and the phone layout. The order of gestures in each route stays the same. The test measures the sound inside the page and reloads it in the middle of a lesson. It needs `pip install playwright` and `playwright install chromium webkit`. Nothing reaches the loudspeakers.

### Exercise the instrument input path

```sh
python3 tests/run.py keyboard_scan
python3 tests/run.py --scanner
python3 tests/return_page.py --keys build/tests/scanner/returns
```

The first test feeds the FM-1 contact decoder a scan at a time. It includes all 729 ordered pairs of keys, chatter, two fingers, SELECT phases, a PLAY release just before its hold threshold, an interrupted one-hearing introduction, pending chords and clock wrap. The scanner varies the phase of the contact clock and both read delays around the 120 ms chord and 900 ms hold boundaries. The first two lessons also receive keys on three successive passes around the first sounding note. The simulated instrument records note-on and note-off times without rendering samples.

The second command runs the controls, panel, storage, practice, section and power tests with the same contact decoder and the instrument branch of `screen.c`. Each contact is steady for one 10 ms pass. The test supplies full detents for lesson jumps. It omits electrical noise, DMA, interrupt scheduling and actual flash delays. The simulated records go to a separate directory. Compare them with `build/tests/returns` after running the ordinary practice and section tests.

For the control checks alone, run `python3 tests/run.py controls` and `python3 tests/run.py --scanner controls`. In Lesson 1 these repeat eight actions from ten starting points including the two verdicts, the correction, a pause and both endings. Each combination starts on a fresh board. The two OCT checks also reverse the shift. In all 465 lessons repeat the eight actions during the first question and after its last note. After each action answer the original question and check credit and hearings. That gives 7,504 routes per input path.

The third command reopens the saved records in the manufacturer's reference. With `--keys`, check the heading on a fresh instrument, after turning the dial, after starting each lesson and on reboot. Resume each lesson and try every possible first key in a fresh copy. Check that every octave of exactly one pitch class works. On a mistake check the remaining heart, message and question count through HOME or SELECT and a second resume. No samples are needed. None of these steps builds or installs a device image.

### Power on again in every lesson

An archived `returns/` directory can hold a single `sectors.zip` with the same 2,790 file names at its root. Pass the directory to `return_page.py` as usual. The reader streams one sector pair at a time. A mixture of fresh and archived files stops the test so that an incomplete board run cannot borrow results from an older revision.

The `practice` and `sections` tests above write two simulated flash sectors for each return under `build/tests/returns`. To refresh just those records, run `python3 tests/run.py practice sections`. Run `python3 tests/return_page.py` on the matching Web build. It checks a perfect and a mixed completion, an early failure, a successful retry, a pause after a miss and a failure after eleven successes for each lesson. The last record comes from the progression test. The other five come from playing through the simulated panel.

Each browser boots the Workbench firmware from those records, checks its LCD, and operates PLAY, HOME and the lesson knobs without advancing the sound clock. On boot the Workbench must leave both sectors intact. Confirm completion and perfect credit with the native reader in `practice_test.c` and `storage_test.c`. Each entry on the panel contains a number and title. Check **Last**, **Paused** and **Resume** separately. These runs test compatibility of the records and the first actions after power-on. The separate browser tests cover reloading the page and browser storage. Power loss during a write and physical operation need their own checks.

To compare formats, keep the simulated return files from the earlier build before refreshing them. Pass both directories to the same test. For example, on the review machine run `python3 tests/return_page.py build/review/8c40e3d1/returns build/tests/returns`. The older records occupy 512 bytes per save and the newer ones occupy 256. Each late failure with an earned checkpoint also gets a second boot after PLAY. It must offer **Resume** with the same six answers and three hearts. These are generated practice records. No instrument backup is needed.

### Compare the opening exercises before running the course

The opening checks and the full board suite include the comparison automatically. To run just the comparison after changing a single-note draw, use `python3 tests/run.py opening_compare`. This uses the real composer, judge and attempts without sound. The four plans use the same four lessons, six adjacent comparisons, two pairs of new degrees and two groups of starts. The last two plans differ only in 5 and 6. The listener recognizes the other pitches and learns which member of a confused pair sounded from the verdict. Thirteen of the 31 strategies also hear the direction from the reference, including separate counts of high and low notes by part. Check the other eighteen individually for unchanged results.

The first group uses the teacher’s 5,000 starts in each lesson. The second uses the learner’s 3,000 starts. The test reproduces the earlier switching result before comparing the maxima. Read the raw counts in `build/tests/comparisons/` in the order of the Strategy enumeration. The first six numbers are the lesson, first seed, runs, plan, familiar degree and new degree. The next 31 numbers count passes. The last column counts clean starts that present both new degrees on both sides of Do for the two full-scale plans under comparison. Other rows have zero there. Each branch shares the prefix until two decisions differ. Complete results are reused for the same program digest, lesson, plan and starts. A change of program uses a separate directory.

Finish local comparisons before a new course-wide review. Keep the complete candidate suite and independent checks. For the power and return sweeps pass all earlier directories in a single invocation. Every record is read and the direct and scanned power files are compared. The same browser on the same page can reuse a complete SDK batch if the SHA-256 of its full input matches. Each batch starts a fresh core. This reuse ends with the browser run and cannot carry a page result into another build. Executed and matched counts are printed separately.

### Check one ambiguous pitch pair

```sh
python3 tests/run.py contrast
```

In 107 and 117 the player knows the other note in each pair and has to guess the sixth. The test tries always playing the natural sixth, always playing the raised sixth, guessing from the other note and using the direction between two sixths as an extra clue. A pass by any of these four strategies in the 5,000 starts per lesson fails the test.

This optional silent comparison uses the real composer, judge and returns in 70, 79, 87, 94, 92 and 100. Two more rows compare the natural and raised seventh of minor, including a guess based on the less frequent of the two so far. The last four test the dominant and borrowed melodies in 187, 199, 219 and 233. Assume the player either misses every altered pitch or makes one mistake on each entirely natural line. In the latter case the test charges the mistake at the last key. Both use the normal returns. For each altered degree, try each adjacent natural. The simulated player gets everything else right. Read the counts as specific error patterns, not learning rates. The ordinary deck test checks systematic mistakes and counting. The comparison tries each choice rule against the same 5,000 starts and reports switches, alternation, using past verdicts and tossing a coin. The counts for all four lessons use a different seed range in each lesson. For each strategy the last count is the number of runs that passed all four first attempts, without requiring the learner to play them in sequence. It reuses a question only for a byte-identical attempt. Every strategy still plays the keys through the judge, including every return.

### Switch off during an answer

```sh
python3 tests/run.py power
python3 tests/run.py --scanner power
python3 tests/power_page.py
python3 tests/reload_page.py
python3 tests/reading_page.py
python3 tests/project_page.py build/hearkey-1.html
python3 tests/project_page.py build/hearkey-1-checkpoint.html
```

The first two commands are already part of the complete board and scanner runs respectively. Each starts all 465 lessons, hears each part once on a silent clock and restarts before **each key**. The key follows the lamp placement, cycling through all three OCT settings across the questions. One answer per lesson goes wrong on the last key of its last part. Both runs must earn twelve dots and advance the bookmark. Each writes a `power.bin` of about 110 MiB with the gestures and the two simulated sectors before and after every part.

`power_page.py` compares both files as it reads them. In each part it loads the initial sectors once. Every subsequent reboot of that part reads the Workbench's own data. Chromium and WebKit check the remaining hearts, note symbols, OCT, hearing allowance, part number, result and exact final sectors.

Before the first key in each part, the same test reads the task and the size and spacing of the groups on the LCD. It reconstructs the notation in [the course table](course.md#notation) and checks the entire set of formats in each lesson. For instance, three groups of four and four groups of three both have twelve blanks. A moving bass has a separate blank after each group. Two calls asking for the same skill in an opening lesson or a review retain one format. A melody followed by the accompaniment is a combined format in that order. This check uses the Workbench display and saved gestures without playing audio.

`reload_page.py` uses the live Workbench in both browsers. In 97 and 430 it starts a reload within 55 ms of the last key going down, with that key still held. In 1, 2, 128, 175, 71 and 465 the first confirmation on the LCD triggers the reload. The test checks the restored question, hearts, dots and notes even if a write missed the deadline. It records writes on either side of the last key, the reload request and the gap between keys on both the page and AudioContext clocks. Both clocks are read on the page. Neither measures the exact instant the firmware read a contact or the time the instrument takes to write flash.

To check a revision that changes the suggested keys while keeping the same record layout and lesson order, retain both board files from the previous revision. Run the current page against that directory too. For example, `python3 tests/power_page.py build/review/566eeaae/source/build/tests` takes the previous keystrokes and sector pairs while still using the current Workbench and its current checkpoint rules. Both direct and scanned inputs must agree for the earlier revision as well.

When testing several generations of saves, pass the current directory and all the earlier directories to one invocation of each script. Use these commands in place of the corresponding single-directory runs. For instance, with the two archives below, run the following and append any further directories to the respective commands.

```sh
python3 tests/power_page.py build/tests build/review/a4fd04c5 build/review/ec7c3f2e
python3 tests/return_page.py --keys build/tests/returns build/tests/scanner/returns \
  build/review/a4fd04c5/returns build/review/ec7c3f2e/returns
```

Each browser starts with an empty cache. The first occurrence of each complete batch runs on a fresh Workbench core. Identical batches within that invocation can reuse the result on that browser. A separate process for each archive would lose that reuse. Power records still have to match byte for byte on the direct and scanned boards. The return check includes all 27 keys after resuming every lesson. Keep the HTML and save files fixed throughout. Check both browser results for each directory and each exit status. Run the time-sensitive live reload check separately from bulk playback and capture.

### What the tests cover

| Test | What it protects |
| --- | --- |
| `judge_test.c` | Which keys count as right: octaves, chords, repeated notes |
| `deck_test.c` | Question order, return delays, every pair of misses by part in 3 through 6, register balance, and passing while always missing a particular new degree or familiar neighbor |
| `lessons_test.c` | Numbering, order, titles, formats and keys of all 465 lessons against [course.md](course.md), the subjects and question counts of all 88 reviews, the size of the upper dyads and triads in the first bass exercises, the pair of songs ending each of the first fifteen stages and prior practice of each final song format |
| `answer_layout_test.c` | Position and color as each answer is revealed, margins and line breaks at chords and changes of key |
| `harmony_test.c` | Every chord and every change of key that the material can bring |
| `songs_test.c` | Minor cadences, genre-specific three-key movements, chorus changes and returns in the final songs |
| `phrases_test.c` | Melodic constraints and estimated pass rates under the guessing models |
| `opening_test.c` | Passing Lessons 1 and 2 when any two of the three notes are confused, or 3 through 6 without distinguishing the new pair, using feedback, separate counts and direction from Do |
| `preparation_test.c` | Earlier practice for the pitch sets of chords in the songs, including the bass, and coverage of the paired progressions |
| `examples_test.c` | Demonstrations of each named skill, the number of notes to play, the opening lamps and the exact register on the way home |
| `pace_test.c` | Time to the next question after a miss, and full-course time under explicit input assumptions |
| `sections_test.c` | Failure after five, six or eleven successes in every lesson, including repeated retries, outstanding mistakes and the saved key |
| `workload_test.c` | The halfway rule against elapsed time on the simulated trainer clock |
| `arranger_test.c` | Voices, registers, instruments, rhythm and loudness of the questions |
| `names_test.c` | The names of keys and notes |
| `player_test.c` | When notes begin and end |
| `cues_test.c` | The chime, the buzzer and both endings |
| `controls_test.c` | Eight panel actions at ten points in Lesson 1 and in two states across all 465 lessons, with direct and scanned input |
| `panel_test.c` | Buttons, knobs and lamps, the words beside them and the sounds around a question |
| `practice_test.c` | All lessons from beginning to end: without a mistake, with misses, at once, failed and interrupted |
| `storage_test.c` | Old and new records, interrupted reads and writes, power failures, project protection, bytes written and erases |
| `power_test.c` and `power_page.py` | A restart before every stroke including partial answers, a miss and completion in every lesson |
| `reload_page.py` | Live reload during a held key, an incomplete chord or melody, and the first confirmation of a part, question or halfway point. Check the next part and saved score during the new reference in 1, 2 and 128 |
| `keyboard_scan_test.c` | Contact filtering, ordered attacks, held and repeated keys, control timing, saving chords and interruptions |
| `page_test.py` | The page: the manufacturer's Workbench and no other, picture, sound, input and saved progress |
| `reading_page.py` | The accessibility tree in both browsers, including a press during playback, grouped chords, a correction and a two-part answer. Use a screen reader separately to check the spoken result. |
| `project_page.py` | On the main page compare the first answer and the stereo samples in memory with eight instrument settings or external messages. On both pages check that unreadable saves survive a run and that a valid save works afterward. |
| `return_page.py` | All lessons after power-on, including bookmarks, clean titles, saved bytes, retry position, dots and hearts |

### Virtual reader

Use the browser module `lib/esm/index.browser.js` from [Guidepup Virtual Screen Reader 0.36.0](https://github.com/guidepup/virtual-screen-reader). Pass its local path to `python3 tests/screen_reader.py` with optional browser names. The test checks the pinned file digest. It uses the manufacturer's page in Chromium and WebKit one at a time, with the speaker connection intercepted. It takes the context offline before loading the reader. No module is included in the product.

The test requires the lesson choice, demonstrations, answer prompt, error, next question and resume instruction to reach the reader in order. It separately checks the browser's own accessibility tree. The log must exclude the hidden engine readiness message and the audio state must still be exposed as a status. A session with an actual screen reader is still a separate observation.

## Compare the retry rules

```sh
python3 tests/run.py workload
python3 tests/retry_model.py
```

The first test reports the current foundation median and checks the calibrated 73-second unit, each stored duration and the checkpoint decisions against five draws per lesson. The comparison also shows what would change if the unit moved with the new median. After a change affecting the duration of a lesson, use `build/tests/workload --details` to check the music time and key count, then `build/tests/workload --write` to refresh `app/hearkey/workload.inc`. Rerun the test after regenerating the table, then rebuild both pages. The Python comparison uses those measured times and explicit probability assumptions described in [the course](course.md#difficulty-and-time).

## Listen and measure

```sh
python3 tests/run.py listening
python3 tests/listening.py
python3 tests/listening_report.py
python3 tests/listening.py --endings
python3 tests/listening.py --first
python3 tests/listening.py --attacks
python3 tests/listening.py --finals
python3 tests/interruption_sound.py
```

First the silent board writes timed gestures. Every 10 ms of each question it checks the reference lamp and its symbol, the absence of a previous verdict and the pitch on the requested track for each highlighted note. At the first highlight of each blank it also requires a fresh attack on that track at that pitch. This catches two consecutive notes played as one held note. It checks for silence when the question stops.

Then Chromium plays the gestures through the embedded Workbench engine, with no connection to a loudspeaker. The first route plays a correct answer, an error with its correction and another success in each lesson. A separate route plays Lessons 1, 46 and 465 to both endings. When measuring attacks, time each part from its scheduled musical start. The answer prompt can appear during the reference, before the first note.

The `--endings` command keeps stereo audio from the onset of each result. It measures the mean square from the first to the last stereo frame above −70 dBFS. Including all the trailing silence would make the shorter signal appear quieter. The difference must stay below 1.5 dB in each lesson.

For an audio-only check of the feedback, first run `--endings` and `--review`, then run `python3 tests/covered_display.py` once. Give the listener only the numbered files in `covered/`. Ask which sound they heard in each clip, a correct key and chime, a wrong key and buzzer, a successful ending or a failed ending. Record the answers before opening `covered.json` beside that directory. Each of the eighteen clips keeps 1.5 seconds of the original stereo samples at their original speed and gain. Two seconds of silence follow so that the last part of the feedback is well inside the playback window. The key records the source lesson, event, start in the source WAV and SHA-256 of each excerpt. A second run stops to protect an existing set.

During long presses in the live Workbench, measure both the audio clock and wall time. The simulator advances from rendered samples. Starting audio can take longer than a 1,050 ms wall hold, especially on a cold page. The button test keeps PLAY down through 1,050 ms of audio for a pointer and 1,300 ms for a key. The scan test checks the actual 900 ms threshold independently.

The `--first` recordings in `first/` cover all twenty responses in each of Lessons 1 through 6. The first four positions take one key each. Each of the last eight needs two separate one-key responses to earn its dot. Listen across the fifth and ninth questions for the change in the backing. The `--attacks` recordings in `attacks/` cover all of 34, 71 and 175. Follow the melody through the song in 34. Listen for extra attacks over the sustained bass in the last four questions of 71. Compare the four melody notes with the three bass notes in the two hearings of each phrase in 175. Both commands check the key counts against the filled places under **Your answer** on the Workbench. The independent song test in `deck_test.c` uses the earlier seed 190 as well as the standard draws.

The `--finals` route plays through 452, 460 and 465. It retains stereo audio in `finals/` from the ninth correct answer onward. In 452 the player misses phrase ten and hears it again before the final phrase. Compare the last changes of key in 460 and 465. Each JSON file contains the entire trace. Subtract `recording_start_ms` from the event times to locate them in the shorter recording. The board checks the order of the return and the final key. The browser checks the displayed answers, part lengths and completion marks.

The report checks each short performance against the current gestures. It gives the strongest 20 ms window in each passage, the peak sample and the time to the next question after a mistake. This interval includes the correction and the next introduction. To distinguish the music from pauses, it also measures the longest run of consecutive 20 ms windows below −60 dBFS in each interval. This threshold helps locate gaps in the signal. It cannot tell whether a listener hears silence or can follow a particular voice.

After `python3 tests/run.py practice sections`, `interruption_sound.py` uses the upper tone saved for Lesson 97 and a wrong note in Lesson 1. Follow the key with HOME, SELECT or PLAY. Measure the 97 interruption after a short tap and both lessons with no audio block between the key and the control. In the latter case wait for the preceding music to die away before the key. Measure the key before the first pulse as well as both pulses and the gap at the original MASTER setting.

Results go in `build/listening/<HTML SHA-256>/`. To keep a stereo recording for a reviewer, give the lesson numbers, for example `python3 tests/listening.py 1 2 71`. Repeating the measurement refreshes an existing recording too. Regenerate the gestures after changing the program. Never combine records from two pages.

### Listen with the display

```sh
python3 tests/listening.py --review
python3 tests/listening_report.py --review
```

The first command also produces the short performance measurements above. Allow about 3.6 GiB per build. Use lesson numbers after `--review` to capture just those lessons. The recording uses a new Workbench core for each lesson at MASTER 35. The browser passes raw stereo samples to the local test as a binary file. Python checks their SHA-256 against the browser's digest before writing the WAV. The transfer uses a local blob and makes no network request. The test suspends the page's separate live engine and sends the recorded core's frames through the manufacturer's own frame receiver. It saves the 240 × 240 canvas and reads the lit keys. Existing measurements of the same performance must agree.

On macOS, `python3 tests/listening.py --review --clone-from OLD_SHA256` can save space on APFS. Supply the full digest of a different build whose review recordings are still present. The Workbench generates each recording in full. If the entire new WAV matches the earlier file, the test requests a separate copy that can share disk blocks. Missing or different recordings get fresh files. Before replacing a file it checks all bytes of the staged result. Leave room for all changed recordings. A filesystem that cannot share blocks may still need the full space.

In `review/` each numbered WAV starts at PLAY. Its JSON record lists the gesture time, event, labels, stereo frame position at 44,100 frames per second and lit contacts. Each entry in `screens` has a matching `<lesson>-<index>.png` numbered from zero. The first image is the opening, then each prompt and verdict in order. A further image shows the correction after the two pulses. Sessions end as the next passage starts. The report checks timing, native dimensions and the recording files. It identifies the collection by hashing the binary SHA-256 digests of each JSON, WAV and numbered PNG in that order, in lesson order. Only a separate listening review assesses the experience.

### Compare earlier listening reports

For a development comparison with no new media on disk, run `python3 tests/run.py listening` and then `python3 tests/compare_listening.py d2bfda86`, substituting the earlier page prefix. Archive the current HTML under `build/review/<prefix>/` first. The test reads the original WAV, LCD and trace files or a previous `performances.json`. It hashes stereo samples in the browser and checks the rendered LCDs, lamps, gestures and traces separately for every lesson. Only the hashes and changed lesson numbers are saved. Investigate any change on the affected route. A byte match supports citing an earlier observation only for that performance.

Before recording, check actual free space on the volume. The recorder reserves 20 GiB for other work on this machine. Before launching Chromium it budgets the uncompressed stereo data for the requested openings, complete lessons or endings. Remeasuring a route with an existing WAV also budgets its replacement. It checks again before each download and before staging a WAV. A full set of openings can require another 3.6 GiB. Stop if space is low. Reuse the current measurements and compare the saved bytes before deciding to make another capture. Keep earlier listening evidence only for the lessons it covers. Shared APFS blocks make the sum of individual file sizes unreliable as a measure of free space.

After generating the board gestures, run `python3 tests/recording_space_test.py` in the browser test environment. The test simulates low space before launch, before a new download and before replacing a saved WAV. It launches no browser and generates no music.

The power tests can stream archived `power.bin.gz` files directly in each of the direct and scanner directories. A newly generated `power.bin` takes precedence. Keep one authoritative version per directory and never expand the entire collection to disk.

Where an older trial has a `.wav.zst` file, `zstd -dc path/to/file.wav.zst` produces the original WAV bytes on standard output. Pipe those bytes into the comparison or meter. Do not play them on the owner's speakers. The current review recordings and the original listening ranges used by `hearing_history.py` remain directly readable.

## Separate checkpoint trial

```sh
python3 tools/build_web.py --checkpoint
python3 tests/run.py sections
python3 tests/run.py --checkpoint
python3 tests/checkpoint_page.py
python3 tests/run.py --scanner sections
python3 tests/checkpoint_page.py --scanner
```

The separate output is `build/hearkey-1-checkpoint.html`. Only Lessons 409, 413 and 465 appear. Each half requires six complete answers. A third miss starts that half again on PLAY, with three hearts. The first half stays complete after a retry of the second. A long press on a paused lesson still starts the whole lesson over.

Build the regular page as well for the comparison. The two C tests write separate pairs of simulated flash sectors before the last key of the sixth answer. On the regular page the browser test earns the sixth dot with one heart left, reloads, loses the last heart, reloads again and retries with three. On the trial page it starts with three hearts or one and checks the refill at six before and after reload. Separate records cover early failure, the first and second failed sections and the warning before switching lessons. The board test checks the result and saved credit after a perfect run and after a retry. The browser checks that both records open the list at the next lesson with no symbols beside the entries. The test also interrupts a pending chord in Lesson 97 on the regular page. Both pages share a temporary browser origin during the test, with separate practice records. No browser profile of the owner is opened.

The final two commands repeat the regular routes with records from the instrument contact decoder. The trial retains its own records. Events can arrive before the first sound of a part in the same panel read. This can combine two saves, so the sector history can differ even when the last answer agrees. Check the resulting position and the next key on both paths.

The test separately denies browser reads and writes. It checks that the warning remains in view on desktop and phone, that progress returns after a later successful write and that a session started without access to existing data cannot replace it. For the firmware's own read and write errors use `python3 tests/run.py storage`. The Workbench does not reproduce the instrument's flash timing or input/output errors.

## The instrument

Follow [Install on the FM-1](../README.md#install-on-the-fm-1) with the extracted archive.
The launcher expects JieLi 2.5.3 under `C:\JL\pi32`. For another installation, set
`FM1_PI32_TOOLCHAIN` to the folder containing `bin\clang.exe`. Windows needs
PowerShell, `curl.exe` and `tar.exe`. The first build downloads WASI SDK 27 (518 MiB).
The launcher calls `build.bat --package` and copies the resulting
`build/official-web/FM1-Official-Open-Source.html` to `HearKey-1.html`.
The browser preview contains no firmware for installation. If the updater reports a
different firmware family, including stock V15, stop. Force flashing may leave the
instrument unable to boot. Restoring V15 can overwrite four voice banks and erase projects
and samples. Keep a recovery path for the firmware you started with.

The program is made for the FM-1 and follows the structure of the [FM1 Open SDK](https://github.com/m-vave/fm1_open) at commit `4c7496daac04a95ff10d1afdcc8f9ead2dbabc41`. It adds `app/hearkey`, `web/hearkey`, `tests`, `tools/build_web.py` and `curriculum`. It replaces `app/screen.c`, mixes its cues in `app/audio_output.c`, reads quick strokes of the keys more carefully in `app/board`, and has a product number of its own in `app/version.h`.

`build.bat` is the SDK's own build for Windows. It needs the toolchain that the [README of the SDK](https://github.com/m-vave/fm1_open/blob/4c7496daac04a95ff10d1afdcc8f9ead2dbabc41/README.md) names. Where its messages point to README.md, they mean that one.

This version has not yet been built for the instrument or tried on it. That begins after the Web version has been accepted. Before a first installation, back up your projects and voices with the [manufacturer's Workbench](https://open.m-vave.com/fm1-workbench).
