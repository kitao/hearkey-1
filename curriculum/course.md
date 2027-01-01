# The 465 lessons of HearKey-1 0.8

For version 0.9.1 see [the 184 lessons](shorter-course.md). The earlier table below identifies the source material for each task.

The table holds the 465 lessons in their order: title, what is played, keys, material, what is new, why. The rules below hold for all of them. The notes by title say what a lesson must contain so that nobody passes it without the ability.

## Notation

- M4, B4: four attacks of melody, of bass. A tie counts once, a repeated note again.
- H3/4: three chords of four distinct notes. The lowest note is played first, the others once each in any order.
- W2/3: chords as in H, with one attack of the bass after each.
- K1: the tonic, do in major, la in minor.
- M4+H2/3: the same phrase is heard for its melody and played, then heard again for its chords and played.
- A part has at most 12 notes to play, two parts together at most 16.
- near: C, G, F, their relative minors or both, as the subject needs. major: the twelve major keys. minor: the twelve minor keys. all: both. The keys of a lesson come in turn.

## Every lesson

1. Twelve whole questions answered correctly pass the lesson. In Lessons 1 through 6 the first four presentations have one call each. All later presentations have two separately cued calls, one note at a time, for twenty responses on a clean run. A lesson has three hearts. The first wrong key of a question costs one at once and closes the question. The third miss ends the attempt. PLAY starts again with all hearts from the last checkpoint. Long lessons save six whole successes, with no free hearts until an actual retry. See the [workload comparison](design.md#comparing-the-cost-of-another-try).
2. All shares in the table are shares of right answers. Each of the twelve has its skill, and the notes are drawn anew within it, with all the rivals that the skill has. A missed question keeps its place until its skill has been shown. It returns after three to five other questions, or after as many as are left, with a fresh arrangement and in the next key if one is available. With eleven right answers it returns at once, after a new lead-in. A spaced return to a single subject keeps the notes when the lesson can move to a new key and at least three questions have intervened. Otherwise it draws again from all the alternatives for the same skill. In reviews, in songs and where home is asked for it is another question of the same kind, so the answer that was shown need not be the next one.
3. Every key counts from the first note of the question. The demonstration before the questions is for listening. Whoever knows the answer plays it at once, also while the music sounds. Keys are taken in their order, however fast they come.
4. Any octave counts. In a line the direction or repetition must be right. OCT moves the keyboard silently.
5. Nothing judges time, length, touch or simultaneity.
6. In M+H, M+B and M+W questions both parts belong to one answer, with one chime at the end.
7. Rhythm, instrument and register vary from the first lesson on, down to the register of a bass. The band changes between questions in an exercise or review, and between songs. It stays together within a song. The tempo changes only where a rule says so.
8. Playback has 80, 100 or 120 beats a minute. The learner hears the tempo and never has to keep it.
9. Any passed lesson can be played again. The row goes on where it was.
10. A lesson opens with a slow, clear reference that does not tell a home that is asked for. It is plain when the example starts and when to play. A lost heart is seen at once. The wrong note sounds for a moment, then a buzzer, then the right answer is shown, then the next question comes by itself. A right answer has one chime. Success and failure end equally loud. At the end there is one thing to do: go on.
11. In Scale Degrees, Low Notes and Bass Notes every answer fits into each register used. The reference is the home note in the register of the exercise. Through Lesson 6 it stays at middle C for the melody and at the C an octave lower for the bass. In 1 through 4 the group of three or five notes begins at the reference or, one time in four on average, at the next C above it. In 2 and 4 the accompanying voice stays above both sets. In 5 and 6 the scale begins at the reference or the Sol below it. Both windows are equally likely for ordinary draws. For the planned La and Ti calls, [the register rule](design.md#hearing-a-familiar-neighbor-after-a-mistake) spreads each degree across the two windows. Shuffle the eleven planned places together across the two calls. For each degree heard more than once, one of its places favors the lower window. The rest and all singletons favor the upper window. Each draw takes its preferred window with probability 31/32. A comparison after a mistake keeps both choices on the same side of Do when the lower window would separate them. Listen below the reference from Lesson 5 on. A lesson resumed from an older version keeps its previous range.

## What guessing tests cover

1. The design target is at least three possible answers after accounting for incidental clues such as length, register, outline, backing, the notes before, earlier questions, the title, the number of keys and what has not come yet. Answers with the same notes count as one. Where moves are linked, the whole continuation counts. A neighbor on a given side may have two sizes.
2. For a change inside a chord both outer voices stay. For a bass note the upper voices stay.
3. The question says nothing about the kind that comes next, and the screen shows no home while it is asked for.
4. For every subject the best guess of somebody who misses only its skill is counted out: a melody known by its chords, its first note and its outline, a chord by its bass, its highest note and everything around it, a bass by the chords above it and by the notes that come again, a home by the last chord and its relation to the first key, by the notes that come again since the change, or by a place in the bass. Such a listener also knows a note that comes back within two notes, and a bass that comes back at any time. Where such a listener would pass 2 of 100 attempts or more, the subject is changed. One who also recognizes every question that returns and remembers its answer passes less than 3 of 100. Who can relate the notes after a change to the key before it is no guesser. That is the skill. Nor is one who can say how the bass of the last chord lies to the reference. In the first two lessons of Finding the Tonic this is often enough, from the third on it is not.
5. With two parts the melody fits every chord that could have come over the same bass, and it is drawn without regard to the one that comes. Knowing one part says nothing about the other.

The 2% and 3% figures describe the subject and correction models in `phrases_test.c`. There is also a separate comparison for two confusable pitches. That listener knows every other pitch and may use feedback from earlier questions. In `contrast.c` the fixed and single-switch guesses have a 2% test limit and the additional choice rules have a 5% test limit. For Lessons 5 and 6, the opening comparison checks that even the strongest of 31 strategies including pitch direction stays below 3% on both groups of starts. These checks do not establish mastery of every pair.

## Subjects

These rules hold for the 127 subjects from Three Notes on. The foundation and the later lessons of Two Notes follow the table.

1. A subject has two lessons, the first in near keys, the second in all. Only the keys change between them. Tonal Center begins with five signatures, because its home could be guessed among three.
2. The backing is quiet until eight answers were right. Then it reaches full level. A second line competes unless there is already a part to follow against it. In Lesson 2 the higher note stays held. The sound of the part to play is told apart before it starts.
3. 80 beats a minute. The example can be heard again at any time, and the notes already found stay in place. The later lessons of Two Notes limit this: #12 has two hearings, #14 one at 100 beats. The opening demonstration is drawn separately. Its notes can coincide with a question by chance.
4. The first lesson of a subject starts with its new sound, with the keys lit. Each new start of that lesson includes the demonstration, even on a shared instrument with a completion mark. PLAY skips the current example. Resuming an attempt or retrying the second half goes straight to the question. Where a new degree or inflection comes in, it is heard against home, and then the scale leads home from it. A raised note first goes on up into the key, a lowered one down.

## Two notes

These rules hold for the three groups of distances, Two Notes and Bass Motion.

1. Fourths may appear from the first lesson, so that there are always three sizes for one start and one direction.
2. Each position can replace its planned degree by a fresh draw, as described in [Amount](#amount). Each direction is drawn independently so counting earlier pairs cannot give the last one away.
3. Each size is drawn for itself at every try. Nobody can count which one is left.
4. Fifths to Octaves has fifths among its sizes. An octave is the same note again and is recognized as that, so three other sizes have to stand beside it.

## Reviews

1. The reviews stand in the table. Between them lie at least 12, then 40, then 80 lessons, counted from the last own lesson or review of the subject. Songs and later subjects that contain it do not count. Subjects near the end return less often as reviews, because the last songs consist of them.
2. Two to four subjects share the twelve questions evenly. Neither their order nor the number that is left can be seen.
3. First return: 80 beats a minute, a second line competes, two hearings. Second: 100, one hearing. Third: 120, one hearing.
4. Somebody who guesses at one subject of a review and knows all the others passes less than 2 of 100 attempts. Where one question of a subject is not enough for that, two of them, drawn apart, make one question of the review. No subject needs more than two.
5. A subject without reviews is contained in a later one, its host. Every question of the host asks for it, or at least every second one where the list says so.

## Chords and lines

1. A chord to play is one of three that songs put on the same root: major, minor or sus4. With a seventh, m7, 7 or 7sus4, and maj7, 7 or 6. With a lowered fifth, m7, half-diminished or diminished. The highest note belongs to all three. A chord that a cadence needs, such as V7 before I, may stand between without rivals. It is played but proves nothing.
2. One note varies above the same third and seventh. In Ninths, choose 5, 9 or 13 even on a minor chord. In Added Notes the minor choices are 5, 9 and 11. Major and dominant chords offer 5, 9 or 13, and altered dominants offer b9, 9 or #9. With five notes it joins the fifth: 9, 11 or 13 on minor, 9, #11 or 13 on major and dominant.
3. An inverted chord is one of the three chords of the key that contain the bass.
4. A bass to play is the root, the third or the fifth, while the chord above it stays the same. A second bass note belongs to all three chords or lies a step or a semitone from the next bass. No such note is one that the bass has elsewhere in the phrase, and the next bass always follows.
5. A melody moves by distances that are drawn, each size and both directions alike. A note that leads on by a wide leap, and the last one, belongs to the chord or colors it without rubbing against it. Other notes move on by a step, or by a third inside a chord that they do not rub against. After a leap of more than a fifth the line does not leap on in the same direction.
6. A note from outside the key is one of three, with its two neighbors, all on the same side of the note before. It moves on by a step.
7. A change of key goes to one of at least three keys, or stays. A close in the new key confirms it, over a root, third or fifth in the bass. A question about the key ends with one single note, any of the twelve, in several octaves. It says nothing about the key.
8. Guide tones go from the third of one chord to the seventh of the next and back. The note may stay.

## Songs

1. A song has twelve phrases that follow each other. The key in which one ends is the key of the next. After the last correct answer the rising completion call resolves to the tonic triad of the final key. The last answer itself is free.
2. Songs are made anew at every try. No existing song is used. A song asks for all its material together. Each skill by itself is shown by its own lessons and reviews.
3. Stages 1 to 15 end with two songs, one for the melody and one for the accompaniment. In stages 13 to 15 some phrases of the second one ask for both. The phrases take the subjects of the stage in turn, once around for a verse. Every second verse brings back the outlines of the one before with new notes and another end. A returning outline constrains movement, never the first degree. In stages 1 and 2 the sizes are drawn for each phrase.
4. Stages 1 and 2 may be heard as often as the learner likes, 3 to 6 twice, then once. In a phrase with two parts this holds for each part. 80 beats a minute up to stage 5, 100 in 6 to 9 and 15, 120 in 10 to 14 and in 16.
5. Up to stage 12 a song keeps its signature and goes to the relative minor where its material asks for it. From stage 13 on it changes its key and may start in any.
6. In stage 16 each phrase has a role: in J-pop a b a c for the verse, d e d f for the build, g h g i for the chorus, in jazz a b c, a b d, the bridge e f g, and a b h. A role is a way of four chords with a chord that leads on. The same letter comes back with the same way of chords and the outline of its melody. Inside and at the end it has new notes.
7. There is one reference at the start and none at the changes. In the first twelve songs J-pop rises by one to three semitones into the chorus, and jazz goes to another key for the bridge, moves on in it and returns. In the last twelve every phrase has a chord from outside the key, most often from the parallel one, a melody note outside the scale, and a change to any other key that a cadence confirms. In Jazz Key Changes and J-pop Chord Colors every phrase crosses three different keys, and both changes are played in both parts. The jazz song uses half-diminished chords and substitute dominants. Listen for the lowered fifth in the four-note iiø7 before a cadence. The three-note shells that the learner plays omit the fifth. The pop song uses chords from the parallel minor. In each genre, the second and fourth melody lessons bring the preceding melody task into minor. The degree numbers of these progressions refer to natural minor, with a raised leading tone in the dominant.
8. Where fewer than four chords are asked for, the others are heard. Where the key changes, a chord on each side is asked for. Songs of chords or basses have a melody that is only heard.

## Notes by title

- **Low Notes**: #1 holds 2, 4 or 6 above, apart from the answer. Lessons 3 to 6 of the row mix old and new neighbors. The upper two notes move from question to question in lesson 4, the melody within each question in lesson 12.
- **Bass Notes**. In #1 two notes sound above the bass, as in Low Notes #2. The bass now ranges over all seven degrees. In #2 the complete triad stays above the bass through all inversions of I, IV and V. In #3 listen for the bass of any diatonic triad while a melody moves above it.
- **Bass Motion #3, Two Notes #13**: the same companion, moving or held.
- **Finding the Tonic**: the reference is C, G or F and says nothing about home.
- **Three Notes, Four Notes, Six to Eight Notes**: every combination of sizes for each start and outline. A repeated group comes back as it was, by step or by octave, with another note inside.
- **Chord Tones, Broken Chords, Seventh Arpeggios**: complete and interrupted outlines. The seventh itself changes.
- **Two-Part Harmony**: the two notes lie on a marked chord in a way of four chords. The fourth over IV is prepared in Chromatic Notes.
- **Seventh Chords**: the sixth stands beside the two sevenths. Its sound is known from vi over do in Inversions.
- **Minor Leading Tone**: in the two dedicated lessons compare the natural seventh, the raised seventh and the tonic on both sides of a scale tone. Each seventh gets two planned turns at each end, mixed with four free questions. Either can occur more often. The song uses the shorter pair. In **Chromatic Pairs**, two questions begin and two end with a note outside the scale. The other eight may do so too. Neither total can be read off the display.
- **Chromatic Notes, Lowered Degrees, Chromatic Neighbors, Chromatic Pairs, Chromatic Melody**. The learner compares altered pitches with nearby scale tones. Some slots require an alteration. Other slots allow the natural neighbors too. The screen does not identify the slots. In Chromatic Melody the comparison can fall on the first, second or third note. A scale tone ends the phrase.
- **Minor Scale Forms, Minor Melody, Minor Phrases**. Four of the twelve places require a raised sixth. In Minor Scale Forms four other places require a natural sixth. In these eight places either sixth can come before or after either seventh. In Minor Melody and Minor Phrases those four places require a raised seventh instead. Each of the four remaining places in Minor Scale Forms has a one-in-four chance of a freely drawn pair. Otherwise it gives an independent comparison with a seventh. Minor Scale Forms first contrasts the natural and raised sixth in minor. The seventh there is a return.
- **Chromatic Melody, Melody over Dominants, Borrowed Notes**. Four scattered questions require the altered note in the melody itself. A wider last step in both kinds of comparison allows a stable landing when the immediate neighbors clash with the chord. The remaining questions can have either sound. A mixed review or song still draws freely from the whole subject.
- **Melodic Embellishment**: six passing and six neighboring notes.
- **Blue Notes**: two places, each drawn for itself.
- **Seventh Qualities**: the same root and four different notes. **Minor ii-V–i**: the preparation is m7, half-diminished or diminished over the same bass, the fifth is always there, no sixth on the tonic before Sixth Chords.
- **Two or more chords**: a chord before the last one changes apart from the end, and some rows do not arrive.
- **ii-V**: each pair is drawn for itself. V lies seven semitones above its goal, the substitute one. Altered Dominants brings the flat thirteenth.
- **Slash Chords**: the bass is held for two chords in six questions and released in the others, in major as in minor.
- **Modal Mixture, Borrowed Chords, Passing Chords**: an upper note changes over the same bass.
- **Sixth Chords**: 6, 7 and maj7 above a major third, m6, m7 and m(maj7) above a minor one, with the same root and fifth. **Suspended Sevenths**: the fourth changes.
- **Melody and Bass Line**: each link of the bass is drawn for itself. #1 and #2 have three notes in a chord, #3 and #4 four.
- **Melody and Cadence**: one, two and one note over the three chords. ii7, iiø7 or ii°7 under the same upper voice, then V7, then the tonic, vi or VI, or back to IV or iv.
- **Key lessons**: at least three tonics are possible behind the same last chord. A change of mode on one tonic is one answer. Distant Keys and Changing Tonics draw from all twelve distances.
- **All changes of key**: three first notes or chords are possible after the change even for somebody who knows both keys. Where there are two changes, the second does not follow from the first. Pivot Chords uses a chord that belongs to both. Tonicization also returns.
- **Song Bass and Chords, Song Dictation**: the parts in the table in turn. **Song Chords #4**: H3/4, W2/4, H3/4, W2/4 in the order of its subjects, three times.

## Hosts

Every question: Three Notes in Four Notes. Bass in Triads in Bass Progressions. Chromatic Notes in Chromatic Neighbors. Lowered Degrees and Chromatic Neighbors in Chromatic Pairs. Minor Cadences in Minor Bass. Minor Leading Tone in Minor Melody. Four Notes in Five Notes. Minor Scale Forms and Minor Melody in Minor Phrases. Two Triads in Three Triads. Three Triads in Four Triads. Two Seventh Chords in Seventh Progressions. Five Notes in Six Notes. Bass Embellishments in Walking Bass. Six Notes in Seven Notes. Bass and Chords #1–2 in #3–4. Seven Notes in Nine Notes. Melody and Sevenths in Melody and Harmony. Nine Notes in Ten Notes. Extended Chords in Chord Voicings. Two Key Changes in Longer Key Changes. Longer Key Changes in Modulating Phrases.

At least every second question: Leaps and Wide Leaps in Four-Note Leaps. Four-Note Leaps in Five-Note Leaps. Chord Tones in Broken Chords. Melodic Embellishment in Chromatic Melody. Melody in New Keys in Modulating Melody. Bass in New Keys in Changing Bass. Changing Key in Modulation.

Every third question: Ten Notes in Song Melody #12.

## Amount

The 465 lessons comprise 63 foundation lessons, six later returns of two notes, 127 subjects with two lessons each, 88 reviews, 30 songs at the ends of stages and 24 final songs. A complete run takes at least 5,580 correctly answered questions.

- Each paired subject has twelve successes in familiar keys and twelve across the full range. The second lesson can cover all twelve key signatures. Examples of isolated melody and bass notes give the requested instrument an 80 ms head start. In Lessons 1 through 6 this lasts for the first four presentations, even with a miss. Other isolated notes receive it through the first four successes. The backing then starts together with the target. Eight successes with quiet backing give the learner twice as many chances to isolate the sound as to find it among competing voices. Four with a competing line require more successes than the two slips allowed.
- Twelve divides evenly among two, three or four subjects. A review adds six, four or three successes per subject respectively. Some successes require two phrases. The table and the list of hosts above identify where each skill returns. This counts practice opportunities. Whether each skill gets enough practice still needs a retention study.
- In Lessons 1 through 6 each of the first four questions asks for one note. Each of the next eight asks for two separate responses. Hear Do, play a single note, hear Do again and play another single note. Either can be Do, Mi or Sol in 1 and 2. The same exercise uses five notes in 3 and 4 and all seven in 5 and 6. A clean run takes 20 responses for 12 dots. This gives the learner several early successes before asking for two correct decisions in a row. With only twelve single notes a learner who recognizes just Do can earn all twelve dots too often by guessing the others. A second call requires no interval reading or memory of a sequence. On a clean run in 3 through 6 the two orders advance only when that part is presented. Missing the first note leaves the unheard second note for later. Of the twelve first calls six are for the new pair, and of the eight follow-ups five are for that pair. The remaining nine mix in three of each adjacent familiar degree. In 5 and 6 the two neighbors are Do and Sol, leaving three positions for Re, Mi and Fa. Each draw has a one in 144 chance of a free choice so these are planned opportunities. Additional calls are free. Either new degree can come up in any of its places. A lead of four in its own draw gives the less common member three chances in four. If the player mistakes one available degree for another, the missed question returns as a comparison. Either degree is equally likely on each call of that return. On other calls the latest such mistake gets half the draws in 3 and 4 and three quarters in 5 and 6. A miss outside the available notes restores the ordinary draw. In 5 and 6 use the octave starting on Do while comparing a pair that the lower window would put on opposite sides of Do. A wrong key outside the set cannot add a new degree. The demonstrations lead back to the exact reference, from Fa in 3, La in 5 and Ti in 6. An earlier saved attempt keeps its original draws and number of calls.
- In the first melody and bass, Do, Mi and Sol each begin with nine chances. Each draw removes one chance from the chosen note until three remain. Draw the twelve positions this way and shuffle their order. Use a separate draw for the second calls. A note heard often can still come again. This gives the learner practice with all three in most attempts and reduces the value of counting the answers.
- A shuffled plan spreads the starts across all seven degrees for pairs. In each position, independently, there is a one-in-four chance of replacing the planned start by a fresh draw. Thus about nine starts follow the plan on average. There is no minimum that could give away the final answer. Direction is an independent choice. Roots, inversions and most single notes use the same principle. Lessons 73 and 82 devote half the plan to the newly introduced pitches and one position to each neighboring familiar pitch. Any remaining positions use the whole set. Each position has a one-in-twelve chance of a fresh draw from the whole set.
- In 70 and 79 the learner plays four notes on a single chord. The first three attacks of each line distribute the nine pitches twice over six lines, with an independent one-in-36 chance of a free choice at each place. An unreachable note after a free choice also gives way to a free choice. The fourth note is always drawn freely. It may repeat the preceding note or move by up to a major third. In 70 three individual resolutions lead to a four-note example with a repeated attack and a semitone. The Four Notes lessons later apply this length to a change of chord.
- In 87 and 94 the four notes may now sound over I, IV, V or vi. All four positions can have an alteration or a natural neighbor. Keep the first three draws of Chromatic Notes. On one draw in three, suggest lowered Mi, raised Fa or lowered Ti with equal probability for the last note. If it is out of reach, draw freely. This gives roughly equal practice on altered and natural endings. In 102 the comparison returns as a two-note phrase.
- At four lessons a day, gaps of 12, 40 and 80 lessons represent about 3, 10 and 20 days. This is a proposed practice schedule. Its effect on hearing and on playing unfamiliar recordings remains unmeasured.

### Five-note chords before the last songs

In 307 and 320 listen for the ninth, eleventh or flat thirteenth over a half-diminished seventh. Over a suspended seventh compare the flat ninth, ninth and thirteenth. The dominant can also keep its fifth with a flat, natural or sharp ninth. Compare the same three ninths below a common thirteenth on the dominant of I and of VI. These possibilities join the earlier major, minor and dominant sevenths. Each of ten contexts has a turn in twelve questions. The extension itself is always drawn freely.

In 315 and 328 each of six progressions appears twice. In major, either ii7 or iiø7 can lead to V7 or V7sus. In minor, either VImaj7 or iiø7 can lead to an altered V7 or V7sus. Listen to both chords before playing them. The two remaining progressions train an applied or ordinary dominant and a choice under a common top. The two examples in 307 and the two in 315 together demonstrate all six extensions needed over iiø7 and V7sus in 444 and 459. Skipping an example or drawing a different extension can leave a particular combination unheard.

### Melody and accompaniment

A learner may hear one phrase, play its melody, hear it again and then play the chords. That earns one dot for two responses. The [pace test](../tests/pace_test.c) counts each response at the point where the trainer asks for it. An uninterrupted run of the regular course gave the following counts. Chord tasks include their moving bass notes. Identifying the tonic is a separate skill.

| Task | Responses | Keys played |
| --- | ---: | ---: |
| Melody | 2,977 | 15,084 |
| Bass line | 948 | 3,534 |
| Chords | 2,184 | 17,690 |
| Tonic | 390 | 390 |
| Total | 6,499 | 36,698 |

Excluding the tonic, melody takes 48.7% of responses and accompaniment 51.3%. Accompaniment takes 58.5% of the keys because a chord requires several notes. The two parts are intentionally close in the number of listening tasks. A player uses one or two fingers in both registers. These counts describe one correct run and exclude extra practice, demonstrations and mistakes.

The comparisons below bear on the choice of tasks and their order. They give no universal percentage for the time to spend on either part.

- The [Yamaha Piano Grade 10 syllabus for 2014–2016, section IV](https://www.yamaha-mf.or.jp/english/grade/pdf/PG10_Syllabus.pdf#page=6) gives roughly four bars each for reproducing a melody over accompaniment and reproducing a cadence. The [Electone B syllabus, hearing section](https://school.jp.yamaha.com/grade/examination/pdf/electone_grade10-6_202602.pdf#page=58) separates melody and harmony at grades 10 to 8, then asks for them together at 7 and 6. Its accompaniment can itself involve both hands. Those are assessment tasks. They establish neither teaching hours nor a split by physical hand.
- [Berklee's ear training courses](https://college.berklee.edu/academics/academic-divisions/professional-performance-division/ear-training-department/courses-ear-training-department) cover intervals in major first, minor next and then modes and mixed material. Multi-part dictation features in the fourth course. HearKey-1 introduces seconds through fourths and then fourths through sixths in C. Minor begins in 45 and the fifth through octave group in 49. The overlapping spans and these exact lesson numbers are decisions for this course.
- [Zussie's account of the app](https://zussie-piano.com/app-introduction/) explains how the backing establishes a key and the learner follows a melody across changes of accompaniment. [The official games page](https://zussie-piano.com/sample-page/games/) makes every stage of the first edition available in a browser.

On 27 December 2026 we counted the selectable tasks in [that edition](https://zussie-piano.com/games/zussieOnkanWeb/index.html). The menu limits, stage entries and descriptions in the [published page logic](https://zussie-piano.com/games/zussieOnkanWeb/script.js) agree. Groups 1 through 11 contain 8, 1, 1, 1, 3, 2, 1, 2, 3, 2 and 2 choices respectively. The eight choices in group 1 and the first in group 11 take two notes. The other seventeen take three. Both paths check the first note and the successive moves. The three choices about triads also take successive notes of a line. None of the 26 asks the learner to reproduce the backing as a separate bass or chord part. This is a count by task. It gives no physical hand assignment, count of pitches in a low register or time spent playing each part.

Difficulty can rise within a choice, up to level 5. Nine two-note choices therefore cannot be compared one for one with numbered HearKey-1 lessons. HearKey-1 keeps the extended preparation with short lines and also asks for the other part from Lesson 2. This prepares the learner to play back the accompaniment as well as the tune. We did not run the [iOS edition](https://apps.apple.com/jp/app/%E3%81%9A%E3%81%A3%E3%81%97%E3%83%BC%E3%81%AE%E9%9F%B3%E6%84%9F%E3%83%88%E3%83%AC%E3%83%BC%E3%83%8B%E3%83%B3%E3%82%B0/id1453413519) or assume its menu matches the browser edition.

### Counts in the practice material

The Yamaha practice sheets give a second measure of the balance. I counted the numbered listening exercises on the practice pages, excluding sight reading, setting an accompaniment, answers and mock exams.

| Yamaha practice sheet | Reproduce the melody | Reproduce the harmony |
| --- | ---: | ---: |
| [Piano Grade 9, p. 6](https://school.jp.yamaha.com/music/education/lp/support/assets/pdf/piano_grade_9.pdf#page=6) | 2 | 2 |
| [Piano Grade 8, p. 6](https://school.jp.yamaha.com/music/education/lp/support/assets/pdf/piano_grade_8.pdf#page=6) | 2 | 2 |
| [Electone Grade 9, p. 7](https://school.jp.yamaha.com/music/education/lp/support/assets/pdf/electone_grade_9.pdf#page=7) | 2 | 2 |
| [Electone Grade 8, p. 7](https://school.jp.yamaha.com/music/education/lp/support/assets/pdf/electone_grade_8.pdf#page=7) | 2 | 2 |

The Piano Grade 9 instructions make the unit important. A pupil hears the whole accompanied melody and then plays back the halves separately. The harmony task asks for a single response. Both permit another hearing. Eight exercises of each kind therefore need not take equal time or even the same number of responses. This supports giving both parts regular practice. The particular balance in HearKey-1 is a design choice. None of these counts measures physical left and right hand use.

[Zussie's explanation of progression](https://zussie-piano.com/app-introduction/) ties a higher difficulty during play to a run of sufficiently quick correct responses. In HearKey-1 the player can take time to find the keys. Twelve whole correct answers earn the lesson, with a second call or another part where specified. A mistake costs a heart and brings the skill back. The design tests recognition under varying conditions while allowing slow finger movement on a small keyboard. Speed bonuses in the other game cannot be translated into a passing score here. No claim about the exact threshold in the installed mobile app follows from this comparison.

### Difficulty and time

With independent answers of probability `p`, the probability of twelve successes before three failures is `p^12 × (1 + 12(1 − p) + 78(1 − p)^2)`. A guess among three equally likely answers succeeds about once in 12,170 attempts. Random success is possible. The 2% threshold in the tests is a design limit of one expected pass in fifty attempts by a simulated listener missing a skill. The 3% memory limit allows one extra pass per hundred attempts for remembering corrections. Neither limit proves mastery or models every way of using the deck order.

At an assumed independent 98% chance per keystroke, a question with four keys has `p = 0.98^4`. The model gives a 91% chance of passing a lesson of four-key answers, 39% for twelve keys and 21% for sixteen keys. These estimates explain why the [separate checkpoint experiment](design.md#separate-six-answer-checkpoint-experiment) focuses on long tasks. They are not learner observations.

**Which answers must be correct?** Compare three first attempts. Give each the same three hearts and the same 98% independent chance per key. A streak restarts on each miss. A fixed shuffled set accepts ten correct answers out of twelve. The regular rule keeps each earned dot and asks for the missed skill again. This comparison holds the heart budget fixed throughout and excludes retries. The lesson lengths below set the number of keys per question. The music in a song stays in order.

| Keys per answer | Twelve in a row | Ten of twelve | Twelve with returns |
| --- | ---: | ---: | ---: |
| 4 | 76.07% | 93.94% | 91.07% |
| 10 (409) | 24.28% | 61.93% | 51.40% |
| 15 (413) | 7.70% | 35.61% | 24.94% |
| 16 (465) | 6.07% | 31.40% | 21.22% |

In the streak model a single miss can erase eleven successes. In the fixed set a learner can finish without ever correcting the last two tasks. We keep the twelve successes and require those two corrections. A fourth choice, a shuffled set requiring twelve out of twelve, would make two of the three hearts useless. The calculations in `first_pass_rules` compare the three tabulated choices under a simplified model. They cannot establish which one a person will enjoy most.

**Where does a retry start?** The comparison in `tests/retry_model.py` holds the music and the chance per key fixed. It counts every question started, including a miss on the last note. A failed section returns to its first question. In the regular course the first six successes preserve the hearts still available. The comparison trial restores all three immediately.

| Lesson | Keys per question | Restart from zero | Trial refill | Regular checkpoint |
| --- | ---: | ---: | ---: | ---: |
| Lesson 409 | 10 | 22.49 | 16.34 | 17.00 |
| Lesson 413 | 15 | 40.10 | 20.85 | 21.82 |
| Lesson 465 | 16 | 45.69 | 22.01 | 23.02 |

For sixteen keys, the regular checkpoint retains a 21.22% first-pass chance. The refill gives 37.50%. With one retry the chances are 37.94% from zero, 66.58% with a refill and 53.95% with the regular checkpoint. Nobody gains a heart during a regular attempt.

The distinction also matters in a mixed review such as Lesson 217. Suppose someone knows one subject completely and guesses the other independently at one in three. This is a deliberately simple sensitivity test. It enumerates all 924 ways to place six weak slots and returns a miss after three to five others. The first-pass chance rises from 1.97% to 4.46% with the refill. The regular checkpoint leaves it at 1.97%. With one retry it reaches 7.29% instead of 3.89% from zero or 10.96% with a refill. The threshold is for a first attempt. Repeat play can raise cumulative success even without learning.

The first 67 lessons originally took a median of 73 seconds on a clean repeat. Saving halfway at twice that time protects 297 lessons, including all 113 that require at least 120 keys. The added opening practice raised the median to 76 seconds. Moving the threshold with it would remove protection from twelve unchanged lessons. As a sensitivity check, recalculating the threshold at 0.4, 0.8 and 1.2 seconds per key gives medians of 66, 76 and 84 seconds and counts of 269, 285 and 293 lessons. Of the 300 lessons selected at one or more of those speeds, 262 are common to all. The program uses a fixed table so a slower performance cannot change the rules.

In a reproducible run of `tests/pace_test.c` the trainer clock advanced in 10 ms steps, with every demonstration, introduction, question and ending heard once. For the [responses above](#melody-and-accompaniment) it counted 17.16 hours before input time. Allowing 0.8 seconds per key after listening brings the estimate to 25.31 hours. Under that assumption 25 lessons took at least six minutes and Lesson 413 took 9.16 minutes. Tempo, number of attacks and introductions vary. Early answers and skips shorten the time. Mistakes, retries and pauses lengthen it.

## The lessons

### 1. C major, from single notes to the first short phrases

| No. | Title | Part | Keys | Material | New | Why |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Scale Degrees #1 | M1 | C | 1 3 5 over a tonic pad, one note per call | do mi sol | Hear the three places of rest against home |
| 2 | Low Notes #1 | B1 | C | 1 3 5 below an independent higher 2, 4 or 6, one note per call | low register as foreground | Find the bottom even when the top stays |
| 3 | Scale Degrees #2 | M1 | C | 1–5 over I or V | 2 and 4 | Distinguish leaning notes from their neighbors |
| 4 | Low Notes #2 | B1 | C | 1–5 below an upper dyad built from a third, sometimes inverted | ignore the higher notes | Keep the same map when attention moves |
| 5 | Scale Degrees #3 | M1 | C | 1–7 on a tonic pedal | 6 and 7 | Separate both sides of the octave boundary |
| 6 | Bass Notes #1 | B1 | C | 1–7 below an upper dyad built from a third, sometimes inverted | the full low scale | Find low la and ti without a root cue |
| 7 | Seconds to Fourths #1 | M2 | C | 2–4 over I | steps, skips and fourths | Carry two distinct degrees |
| 8 | Bass Notes #2 | B1 | C | root, third or fifth in the bass of I, IV or V under the complete triad | bass below a triad | Follow a low note that need not be the root |
| 9 | Seconds to Fourths #2 | M2 | C | 2–4 over IV or V | different support | Do not measure every landing against I |
| 10 | Bass Motion #1 | B2 | C | 2–4 below one upper dyad built from a third, sometimes inverted | a second low attack | Track the low voice across a short gap |
| 11 | Seconds to Fourths #3 | M2 | C | 2–4 across I–IV or IV–I | moving harmony | Keep a step when the bass leaps |
| 12 | Low Notes #3 | B1 | C | 1–7 under a two-note lead and pad | competing attacks | Resist the more audible line |
| 13 | Seconds to Fourths #4 | M2 | C | 2–4 across V–I or I–V | arrival and departure | Hear both positions of the leading note |
| 14 | Bass Motion #2 | B2 | C | 2–4 below two triads, I–IV or V–I | a change of chord | Separate nearby basses from a changing top |
| 15 | Seconds to Fourths #5 | M2 | C | 2–4 over one chord with a higher counterline | lead inside the texture | Find the tune below the highest voice |
| 16 | Bass Notes #3 | B1 | C | lowest of diatonic triads, all inversions, under a lead | any degree as bass | Break the link between function and root |
| 17 | Seconds to Fourths #6 | M2 | C | 2–4 across vi–IV or ii-V | minor support | Hear the same move over a new function |
| 18 | Bass Motion #3 | B2 | C | 2–4 under a line in similar, contrary or oblique motion | countermotion | Hold the bottom through distraction |
| 19 | Seconds to Fourths #7 | M2 | C | 2–4 over any diatonic pair, offbeat lead | varied entrances | Recall small moves without the downbeat |
| 20 | Fourths to Sixths #1 | M2 | C | 4–6 over I | three wider spans | Separate close sizes of leaps |
| 21 | Bass Motion #4 | B2 | C | 4–6 below a tonic triad | larger low motion | Hear common changes of bass position |
| 22 | Fourths to Sixths #2 | M2 | C | 4–6 over IV or V | leaps against tension | Keep both ends in C |
| 23 | Two Notes #1 | M2 | C | 2–6 over I IV V | steps and leaps together | Remove the size cue before adding keys |
| 24 | Fourths to Sixths #3 | M2 | C | 4–6 across I–IV or IV–I | move against a fourth | Reject automatic doubling of the bass |
| 25 | Bass Motion #5 | B2 | C | 4–6 under two triads | root motion and inversions | Distinguish a fifth from a neighboring size |
| 26 | Fourths to Sixths #4 | M2 | C | 4–6 across ii-V or V–I | cadential leaps | Keep the destination open at a cadence |
| 27 | Two Notes #2 | M2 | C | 2–6 over vi–IV or ii-V with a high counterline | mixed spans inside | Retain the tune through a crossing |
| 28 | Fourths to Sixths #5 | M2 | C | 4–6 against a descending bass | similar and contrary motion | Hear the leap independently of the low line |
| 29 | Bass Motion #6 | B2 | C | 4–6 with a higher moving tune | wide bass under melody | Separate the two contours |
| 30 | Fourths to Sixths #6 | M2 | C | 4–6 across a broken chord pattern | broken backing | Keep accompaniment attacks out of the answer |
| 31 | Bass Motion #7 | B2 | C | 2–6 in two positions of a four-chord loop | mixed low motion | Locate changing basses in a progression |
| 32 | Fourths to Sixths #7 | M2 | C | 4–6 over any diatonic pair, offbeat lead | unprepared leap | Remove the familiar entry point |
| 33 | Two Notes #3 | M2 | C | 2–6 in a new four-bar loop, any lead position | mixed C major dictation | Test a full phrase fragment before moving home |
| 34 | Song Melody #1 | M2/M3 | C | pairs a second to a sixth apart alternate with three-note melody lines in seconds and thirds | join two moves in C before transposing | Hear a run or turn against familiar chords with unlimited hearings |
| 35 | Song Bass #1 | B2/B3 | C | pairs a second to a sixth apart alternate with three-note bass lines in seconds and thirds | join two moves in C before transposing | Hear a run or turn against familiar chords with unlimited hearings |

### 2. All keys, minor and wide leaps

| No. | Title | Part | Keys | Material | New | Why |
| --- | --- | --- | --- | --- | --- | --- |
| 36 | Scale Degrees #4 | M1 | G F | 1–7 over I IV V | one sharp or flat | Move the map before copying a phrase |
| 37 | Two Notes #4 | M2 | G F | 2–6 over I or IV | familiar pairs transposed | Move both fingers away from C habits |
| 38 | Bass Motion #8 | B2 | G F | 2–6 under two diatonic triads | low transposition | Keep bass position across a black key |
| 39 | Finding the Tonic #1 | K1 | C G F | major close in root position or inversion after a named reference, C, G or F, then a single note | unlit home | Locate rest without copying the top |
| 40 | Two Notes #5 | B2 | C G F | 2–6 across ii-V or V–I | low cadences in three keys | Retain C when it ceases to be the default |
| 41 | Scale Degrees #5 | M1 | D Bb | 1–7 over diatonic pairs | two accidentals | Map the next neighboring keys |
| 42 | Bass Motion #9 | B2 | D Bb | 2–6 under a moving lead | bass in two new keys | Keep listening below the tune |
| 43 | Two Notes #6 | M2 | D Bb | 2–6 across a loop boundary | new key across the join | Use the new map in motion |
| 44 | Finding the Tonic #2 | K1 | C G F D Bb | major close, another chord, then a single note | home behind another chord | Avoid copying the last bass |
| 45 | Minor Scale #1 | M1 | Am Em Dm | 1–7 in la minor over i iv v | la at rest | Keep the parent syllables when gravity shifts |
| 46 | Bass Motion #10 | B2 | Am Em Dm | 2–6 over natural minor changes | minor bass | Follow the new center in the low voice |
| 47 | Two Notes #7 | M2 | Am Em Dm | 2–6 against i iv v | melodic pairs in natural minor | Hear familiar distances around la |
| 48 | Scale Degrees #6 | M1 | A Eb | 1–7 over I vi IV V | three accidentals | Recover home on less familiar keys |
| 49 | Fifths to Octaves #1 | M2 | C G F | 5–8 over I | seventh and octave beside sixth | Separate wide motion from a repeated class |
| 50 | Bass Motion #11 | B2 | A Eb | 2–6 under a broken chord | bass inside moving accompaniment | Use the new keys below the tune |
| 51 | Fifths to Octaves #2 | B2 | D Bb A Eb | 5–8 under IV or V | wide bass in new keys | Move the octave boundary |
| 52 | Minor Scale #2 | B1 | Bm Gm F#m Cm | 1–7 over i iv v VI | low degrees in more relative minors | Hear la outside the first three maps |
| 53 | Fifths to Octaves #3 | M2 | minor through 3 | 5–8 over i or iv | wide motion in minor | Hold the la center across a leap |
| 54 | Bass Motion #12 | B2 | through 3 | 4–8 below two chords | octave bass with rivals | Distinguish octave movement from changing class |
| 55 | Scale Degrees #7 | M1 | E Ab | 1–7 over diatonic pairs | four accidentals | Move home one more fifth each way |
| 56 | Fifths to Octaves #4 | B2 | E Ab | 5–8 across V–I or I–V | wide bass over a cadence | Find the new map from either end |
| 57 | Bass Motion #13 | B2 | E Ab | 2–8 under a four-chord loop | full range in four accidentals | Track through changes of register |
| 58 | Fifths to Octaves #5 | M2 | major through 4 | 5–8 against a high counterline | wide leap inside | Keep the lead through a crossing |
| 59 | Scale Degrees #8 | M1 | B Db Gb | 1–7 over I vi IV V | remote major keys | Finish the circle with short attacks |
| 60 | Fifths to Octaves #6 | B2 | B Db Gb | 5–8 under changing upper voices | low leaps in remote keys | Protect both endpoints |
| 61 | Minor Scale #3 | M1 | C#m Fm G#m Bbm Ebm | 1–7 over i iv v VI | remote minor keys | Complete all twelve la centers |
| 62 | Bass Motion #14 | B2 | B Db Gb G#m Bbm Ebm | 2–8 under a moving lead | remote low register | Detach bass from a familiar fingering |
| 63 | Fifths to Octaves #7 | M2 | all | 5–8 across any diatonic pair | wide leaps without a key habit | Check seventh and octave away from C |
| 64 | Finding the Tonic #3 | K1 | all | major close or minor close with its major V, another chord that is not III, then a single note | do or la | Hear mode before choosing the center |
| 65 | Two Notes #8 | M2 | all | 2–8 over any diatonic pair | all spans together | Remove the wide-leap cue |
| 66 | Song Melody #2 | M2/M3 | a remote signature | pairs up to an octave alternate with three-note runs and turns above the chords | the material of this stage in a piece, heard as often as you like | Use it where it belongs, in a piece |
| 67 | Song Bass #2 | B2/B3 | a remote signature | pairs up to an octave alternate with three-note runs and turns below the chords | the material of this stage in a piece, heard as often as you like | Use it where it belongs, in a piece |

### 3. Three notes and two parts

| No. | Title | Part | Keys | Material | New | Why |
| --- | --- | --- | --- | --- | --- | --- |
| 68 | Three Notes #1 | M3 | near | seconds and thirds, one peak, trough or run, clear | a third attack in a run or turn | Join two short moves |
| 69 | Bass in Triads #1 | B3 | near | three successive low attacks from diatonic triads in any position, clear | a third bass in a progression | Carry bass beyond a pair |
| 70 | Chromatic Notes #1 | M4 | C G F | four notes from 2 b3 3 4 #4 5 6 b7 7 over I, up to a major third apart, clear | raised fourth and lowered third and seventh | Separate the two sides of a scale degree |
| 71 | Two-Part Harmony #1 | H1/2 | C G F | bass on I IV V with a third, fourth or fifth above it, the same bass under all three, clear | two simultaneous independent pitches | Separate a simultaneous upper pitch from bass |
| 72 | Leaps #1 | M3 | near | one third, fourth or fifth plus a 2–3 move, either order, clear | moving leap position | Keep the landing and its neighbor |
| 73 | Lowered Degrees #1 | M1 | C G F | all twelve notes with extra practice on b2 and b6, clear | lowered second and sixth | Complete the chromatic map |
| 74 | Minor Cadences #1 | B3 | Am Em Dm | three basses, a minor preparation then v–i, v–VI or iv–i, inversions allowed, clear | three basses with la as center | Follow a natural minor cadence |
| 75 | Two Notes #9 | M2 | all | 2–8 over a diatonic loop, broken backing | mixed leaps against a diatonic loop, broken backing | Recover the whole span range after longer phrases |
| 76 | Chord Tones #1 | M3 | near | triad fragments against passing tones, permute and change one member, clear | a triad outlined or interrupted | Hear the chord inside a tune |
| 77 | Three Notes #2 | M3 | all | seconds and thirds, one peak, trough or run, all twelve keys | all twelve keys | Away from the first keys: join two short moves |
| 78 | Bass in Triads #2 | B3 | all | three successive low attacks from diatonic triads in any position, all twelve keys | all twelve keys | Away from the first keys: carry bass beyond a pair |
| 79 | Chromatic Notes #2 | M4 | major | four notes from 2 b3 3 4 #4 5 6 b7 7 over I, up to a major third apart, all twelve keys | all twelve keys | Away from the first keys: separate the two sides of a scale degree |
| 80 | Two-Part Harmony #2 | H1/2 | major | bass on I IV V with a third, fourth or fifth above it, the same bass under all three, all twelve keys | all twelve keys | Away from the first keys: separate a simultaneous upper pitch from bass |
| 81 | Leaps #2 | M3 | all | one third, fourth or fifth plus a 2–3 move, either order, all twelve keys | all twelve keys | Away from the first keys: keep the landing and its neighbor |
| 82 | Lowered Degrees #2 | M1 | major | all twelve notes with extra practice on b2 and b6, all twelve keys | all twelve keys | Away from the first keys: complete the chromatic map |
| 83 | Minor Cadences #2 | B3 | minor | three basses, a minor preparation then v–i, v–VI or iv–i, inversions allowed, all twelve keys | all twelve keys | Away from the first keys: follow a natural minor cadence |
| 84 | Chord Tones #2 | M3 | all | triad fragments against passing tones, permute and change one member, all twelve keys | all twelve keys | Away from the first keys: hear the chord inside a tune |
| 85 | Song Melody #3 | M3/M1 | a near signature | a new song in twelve linked phrases: Three Notes, a single chromatic note, Leaps, Lowered Degrees, Chord Tones, in turn | the material of this stage in a piece, heard twice | Use it where it belongs, in a piece |
| 86 | Song Bass #3 | B3 | a near signature | a new song in twelve linked phrases: Bass in Triads, Minor Cadences, in turn | the material of this stage in a piece, heard twice | Use it where it belongs, in a piece |

### 4. Triads, minor and notes between

| No. | Title | Part | Keys | Material | New | Why |
| --- | --- | --- | --- | --- | --- | --- |
| 87 | Chromatic Neighbors #1 | M4 | C G F | four notes from 2 b3 3 4 #4 5 6 b7 7 over I, IV, V or vi, clear | an inflection above different chords | Hear the same small steps as the harmony changes |
| 88 | Bass Progressions #1 | B4 | near | four basses across three functions with alternative endings, inversions allowed, clear | four basses with different functions | Retain a four-bar path |
| 89 | Triads #1 | H1/3 | C G F | major, minor and sus4 on any degree inside a loop, the same bass and the same top under all three, clear | three-note harmony in context | Hear the third against a suspension |
| 90 | Wide Leaps #1 | M3 | near | one 6–8 and one 2–3 in either order, clear | a wide leap inside three notes | Place a return after a jump |
| 91 | Minor Bass #1 | B4 | Am Em Dm | four natural minor basses including at least one inversion, clear | inversions across a minor loop | Stay on la through a full loop |
| 92 | Minor Leading Tone #1 | M3 | Am Em Dm | a scale tone between two choices of sol, raised sol or la, clear | natural and raised seventh of minor | Hear the pull into minor |
| 93 | Melodic Embellishment #1 | M3 | C G F | three notes with a passing step or a neighbor in the middle, inside or outside the key, clear | a varied middle inflection | Test the middle of a line |
| 94 | Chromatic Neighbors #2 | M4 | major | four notes from 2 b3 3 4 #4 5 6 b7 7 over I, IV, V or vi, all twelve keys | all twelve keys | Away from the first keys, recognize chromatic steps above different chords |
| 95 | Bass Progressions #2 | B4 | all | four basses across three functions with alternative endings, inversions allowed, all twelve keys | all twelve keys | Away from the first keys: retain a four-bar path |
| 96 | Two Notes #10 | M2 | minor | 2–8 over minor close, moving top | mixed leaps against minor close, moving top | Recover the whole span range after longer phrases |
| 97 | Triads #2 | H1/3 | major | major, minor and sus4 on any degree inside a loop, the same bass and the same top under all three, all twelve keys | all twelve keys | Away from the first keys: hear the third against a suspension |
| 98 | Wide Leaps #2 | M3 | all | one 6–8 and one 2–3 in either order, all twelve keys | all twelve keys | Away from the first keys: place a return after a jump |
| 99 | Minor Bass #2 | B4 | minor | four natural minor basses including at least one inversion, all twelve keys | all twelve keys | Away from the first keys: stay on la through a full loop |
| 100 | Minor Leading Tone #2 | M3 | minor | a scale tone between two choices of sol, raised sol or la, all twelve keys | all twelve keys | Away from the first keys: hear the pull into minor |
| 101 | Melodic Embellishment #2 | M3 | major | three notes with a passing step or a neighbor in the middle, inside or outside the key, all twelve keys | all twelve keys | Away from the first keys: test the middle of a line |
| 102 | Song Melody #4 | M2/M3 | two or three accidentals | a new song in twelve linked phrases: a two-note Chromatic Neighbors phrase, Wide Leaps, a two-note Minor Leading Tone phrase, Melodic Embellishment, in turn | the material of this stage in a piece, heard twice | Use it where it belongs, in a piece |
| 103 | Song Bass #4 | B4 | two or three accidentals | a new song in twelve linked phrases: Bass Progressions, Minor Bass, in turn | the material of this stage in a piece, heard twice | Use it where it belongs, in a piece |

### 5. Inversions and four notes

| No. | Title | Part | Keys | Material | New | Why |
| --- | --- | --- | --- | --- | --- | --- |
| 104 | Four Notes #1 | M4 | near | steps and thirds in two pairs over two chords, clear | a second pair in memory | Group four attacks |
| 105 | Inversions #1 | H1/3 | C G F | triads with bass on root third or fifth, diatonic relatives above a common bass, clear | the root above the bass | Separate bass from root |
| 106 | Pentatonic Melody #1 | M4 | C G F | four notes from do re mi so la while fa and ti sound in the chords below, clear | steps and skips of the major pentatonic | Hear a skip that the scale makes, not the hand |
| 107 | Minor Scale Forms #1 | M2 | Am Em Dm | fa raised-fa or sol plus another scale tone, including natural or raised sol, clear | raised or natural sixth degree of minor | Distinguish minor sixth-degree forms |
| 108 | Bass Inversions #1 | B4 | near | four changing basses, vary one of root third fifth under fixed upper chords, clear | one inversion changed inside a line | Catch a changed inversion mid-loop |
| 109 | Diminished Triads #1 | H1/3 | near | minor diminished sus4 on vii of major or ii of minor, clear | lowered fifth in a triad | Hear a changed fifth |
| 110 | Minor Melody #1 | M3 | Am Em Dm | natural and raised sixth and seventh in approaches, skips and turns, clear | both minor inflections in one line | Choose degrees in either direction |
| 111 | Two Triads #1 | H2/3 | near | two triads from diatonic loops, both with same-bass triad alternatives, clear | two complete chord attacks | Retain two upper sets in order |
| 112 | Two Notes #11 | M2 | all | 2–8 over two diatonic chords, inner lead | mixed leaps against two diatonic chords, inner lead | Recover the whole span range after longer phrases |
| 113 | Bass Under a Melody #1 | B4 | near | four basses under an independent moving lead including a crossing above bass, clear | lead crossing a chord voice over the bass | Ignore a change of prominent voice |
| 114 | Four Notes #2 | M4 | all | steps and thirds in two pairs over two chords, all twelve keys | all twelve keys | Away from the first keys: group four attacks |
| 115 | Inversions #2 | H1/3 | major | triads with bass on root third or fifth, diatonic relatives above a common bass, all twelve keys | all twelve keys | Away from the first keys: separate bass from root |
| 116 | Pentatonic Melody #2 | M4 | major | four notes from do re mi so la while fa and ti sound in the chords below, all twelve keys | all twelve keys | Away from the first keys: hear a skip that the scale makes, not the hand |
| 117 | Minor Scale Forms #2 | M2 | minor | fa raised-fa or sol plus another scale tone, including natural or raised sol, all twelve keys | all twelve keys | Away from the first keys: distinguish minor sixth-degree forms |
| 118 | Bass Inversions #2 | B4 | all | four changing basses, vary one of root third fifth under fixed upper chords, all twelve keys | all twelve keys | Away from the first keys: catch a changed inversion mid-loop |
| 119 | Diminished Triads #2 | H1/3 | all | minor diminished sus4 on vii of major or ii of minor, all twelve keys | all twelve keys | Away from the first keys: hear a changed fifth |
| 120 | Minor Melody #2 | M3 | minor | natural and raised sixth and seventh in approaches, skips and turns, all twelve keys | all twelve keys | Away from the first keys: choose degrees in either direction |
| 121 | Two Triads #2 | H2/3 | all | two triads from diatonic loops, both with same-bass triad alternatives, all twelve keys | all twelve keys | Away from the first keys: retain two upper sets in order |
| 122 | Bass Under a Melody #2 | B4 | all | four basses under an independent moving lead including a crossing above bass, all twelve keys | all twelve keys | Away from the first keys: ignore a change of prominent voice |
| 123 | Song Melody #5 | M4/M2/M3 | four to six accidentals | a new song in twelve linked phrases: Four Notes, Pentatonic Melody, Minor Scale Forms, Minor Melody, in turn | the material of this stage in a piece, heard twice | Use it where it belongs, in a piece |
| 124 | Song Chords #1 | H1/3/H2/3 | four to six accidentals | a new song in twelve linked phrases: Inversions, Diminished Triads, Two Triads, in turn | the material of this stage in a piece, heard twice | Use it where it belongs, in a piece |

### 6. Sevenths and longer progressions

| No. | Title | Part | Keys | Material | New | Why |
| --- | --- | --- | --- | --- | --- | --- |
| 125 | Four-Note Leaps #1 | M4 | near | one leap of 4–8 among two moves of 2–3, vary position, clear | a leap in any of three places | Retain notes on both sides of a leap |
| 126 | Seventh Chords #1 | H1/3 | near | root and two upper notes, fifth omitted, maj7 against 7 and 6, or m7 against 7 and 7sus4, clear | sixth or seventh, third or fourth | Hear which upper note changes |
| 127 | Chromatic Pairs #1 | M2 | near | any chromatic neighbor against its diatonic alternatives, either attack, step or leap, clear | all twelve classes in short motion | Drop the position cue |
| 128 | Chord Review #1 | H1/2/H1/3 | major | Two-Part Harmony / Triads / Inversions, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 129 | Bass by Step #1 | B4 | near | four basses of changing chords that move by steps but for one place, root, third or fifth in each, clear | a displaced step in a bass line | Catch the break in a scale run |
| 130 | Suspensions #1 | M4 | near | a chord tone held over a change until it is outside the chord, counted once, then a step down to a chord tone or one of two skips down, clear | a leaning note over a chord change | Keep the leaning note apart from its goal |
| 131 | Bass Review #1 | B4 | all | Bass Progressions / Minor Bass / Bass Inversions, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 132 | Three Triads #1 | H3/3 | near | three positions of diatonic loops with triad alternatives at two places, clear | a third triad in memory | Keep the middle chord |
| 133 | Broken Chords #1 | M4 | near | ordered triad fragments with a repeated attack, passing tone or leap, clear | a repeated or passing attack inside a triad | Avoid filling in a familiar arpeggio |
| 134 | Full Seventh Chords #1 | H1/4 | near | maj7 against 7 and 6, or m7 against 7 and 7sus4, with the fifth, in root position, clear | four notes including the fifth | Recover the fifth above the bass |
| 135 | Finding the Tonic #4 | K1 | near | close or deceptive continuation, infer home after tonic, dominant or predominant bass, clear | home behind a deceptive ending | Ignore the final root |
| 136 | Two Notes #12 | M2 | all | 2–8, offbeat entries over a loop, two hearings | the off beat over a loop | Recover the whole span range after longer phrases |
| 137 | Two Seventh Chords #1 | H2/3 | near | two chords a fourth, third or step apart, each drawn from three choices on its root, with two upper notes, fifth omitted, clear | two three-note chords in succession | Follow both upper notes from one root to the next |
| 138 | Four-Note Leaps #2 | M4 | all | one leap of 4–8 among two moves of 2–3, vary position, all twelve keys | all twelve keys | Away from the first keys: retain notes on both sides of a leap |
| 139 | Seventh Chords #2 | H1/3 | all | root and two upper notes, fifth omitted, maj7 against 7 and 6, or m7 against 7 and 7sus4, all twelve keys | all twelve keys | Hear sixths against sevenths and thirds against fourths in unfamiliar keys |
| 140 | Chromatic Pairs #2 | M2 | all | any chromatic neighbor against its diatonic alternatives, either attack, step or leap, all twelve keys | all twelve keys | Away from the first keys: drop the position cue |
| 141 | Bass by Step #2 | B4 | all | four basses of changing chords that move by steps but for one place, root, third or fifth in each, all twelve keys | all twelve keys | Away from the first keys: catch the break in a scale run |
| 142 | Suspensions #2 | M4 | all | a chord tone held over a change until it is outside the chord, counted once, then a step down to a chord tone or one of two skips down, all twelve keys | all twelve keys | Away from the first keys: keep the leaning note apart from its goal |
| 143 | Three Triads #2 | H3/3 | all | three positions of diatonic loops with triad alternatives at two places, all twelve keys | all twelve keys | Away from the first keys: keep the middle chord |
| 144 | Broken Chords #2 | M4 | all | ordered triad fragments with a repeated attack, passing tone or leap, all twelve keys | all twelve keys | Away from the first keys: avoid filling in a familiar arpeggio |
| 145 | Full Seventh Chords #2 | H1/4 | all | maj7 against 7 and 6, or m7 against 7 and 7sus4, with the fifth, in root position, all twelve keys | all twelve keys | Recover the fifth above the bass in unfamiliar keys |
| 146 | Finding the Tonic #5 | K1 | all | close or deceptive continuation, infer home after tonic, dominant or predominant bass, all twelve keys | all twelve keys | Away from the first keys: ignore the final root |
| 147 | Two Seventh Chords #2 | H2/3 | all | two chords a fourth, third or step apart, each drawn from three choices on its root, with two upper notes, fifth omitted, all twelve keys | all twelve keys | Follow both upper notes as the roots move in unfamiliar keys |
| 148 | Song Melody #6 | M4/M2 | one signature | a new song in twelve linked phrases: Four-Note Leaps, Chromatic Pairs, Suspensions, Broken Chords, in turn | the material of this stage in a piece, heard twice | Use it where it belongs, in a piece |
| 149 | Song Bass and Chords #1 | B4/H3/3 | one signature | a new song in twelve linked phrases: Bass by Step and three triads with a changing middle and close, in turn | the material of this stage in a piece, heard twice | Use it where it belongs, in a piece |

### 7. ii–V–I and five notes

| No. | Title | Part | Keys | Material | New | Why |
| --- | --- | --- | --- | --- | --- | --- |
| 150 | Seventh Arpeggios #1 | M4 | near | broken maj7 7 m7 with changed third, seventh or approach, clear | a seventh outlined in a line | Hear quality in a moving line |
| 151 | Seventh Qualities #1 | H1/4 | near | m7, half-diminished or diminished seventh on the same root, all four notes, clear | lowered fifth and diminished seventh | Separate fifth and seventh |
| 152 | Chromatic Bass #1 | B4 | near | a bass that runs up or down under one chord, each note drawn from three neighbors inside and outside the key, clear | chromatic links in the lowest voice | Keep color below the chords |
| 153 | Four Triads #1 | H4/3 | near | four positions of a diatonic loop with changed middle and close, clear | a fourth triad in memory | Carry a whole loop |
| 154 | Chromatic Melody #1 | M4 | near | a chromatic or diatonic choice among the first three notes, then a scale tone, clear | turns, runs and leaps with the inflection in different places | Remove the middle-note clue |
| 155 | Major ii-V-I #1 | H3/3 | C G F | ii, V7 and I or vi, the first and the last each drawn from three chords on the same root, clear | three shells in cadential motion | Hear departures from the expected cadence |
| 156 | Five Notes #1 | M5 | near | two plus three or three plus two diatonic notes with a skip, clear | five attacks in unequal groups | Hold an unequal grouping |
| 157 | Melody over ii-V-I #1 | M5 | C G F | two, two and one notes over the major cadence, each group ends on the third, the seventh or a note beside it, clear | a line that follows the harmony | Hear what a tune does above the cadence |
| 158 | Seventh Inversions #1 | H2/4 | near | two full seventh chords with same-bass alternatives in different inversions, clear | a seventh chord over a different member | Bind bass to complete harmony |
| 159 | Key Review #1 | K1 | all | Finding the Tonic #1–3 / Finding the Tonic #4–5, 6 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 160 | Chord Review #2 | H1/3/H1/4 | all | Diminished Triads / Seventh Chords / Full Seventh Chords, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 161 | Two Notes #13 | M2 | all | mixed leaps against a moving or held bass | mixed leaps against bass in contrary motion | Recover the whole span range after longer phrases |
| 162 | Melody and Bass #1 | M4+B3 | near | four-note lead and three basses of the same changing loop, clear | a second pass for the bass | Change attention on a second hearing |
| 163 | Seventh Arpeggios #2 | M4 | all | broken maj7 7 m7 with changed third, seventh or approach, all twelve keys | all twelve keys | Away from the first keys: hear quality in a moving line |
| 164 | Seventh Qualities #2 | H1/4 | all | m7, half-diminished or diminished seventh on the same root, all four notes, all twelve keys | all twelve keys | Away from the first keys: separate fifth and seventh |
| 165 | Melody Review #1 | M4/M2 | all | Pentatonic Melody / Chromatic Pairs / Suspensions, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 166 | Chromatic Bass #2 | B4 | all | a bass that runs up or down under one chord, each note drawn from three neighbors inside and outside the key, all twelve keys | all twelve keys | Away from the first keys: keep color below the chords |
| 167 | Four Triads #2 | H4/3 | all | four positions of a diatonic loop with changed middle and close, all twelve keys | all twelve keys | Away from the first keys: carry a whole loop |
| 168 | Chromatic Melody #2 | M4 | all | a chromatic or diatonic choice among the first three notes, then a scale tone, all twelve keys | all twelve keys | Away from the first keys: remove the middle-note clue |
| 169 | Major ii-V-I #2 | H3/3 | major | ii, V7 and I or vi, the first and the last each drawn from three chords on the same root, all twelve keys | all twelve keys | Away from the first keys: hear departures from the expected cadence |
| 170 | Five Notes #2 | M5 | all | two plus three or three plus two diatonic notes with a skip, all twelve keys | all twelve keys | Away from the first keys: hold an unequal grouping |
| 171 | Chord Review #3 | H1/2/H1/3 | major | Two-Part Harmony / Triads / Inversions, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 172 | Bass Review #2 | B4 | all | Bass Progressions / Minor Bass / Bass Inversions, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 173 | Melody over ii-V-I #2 | M5 | major | two, two and one notes over the major cadence, each group ends on the third, the seventh or a note beside it, all twelve keys | all twelve keys | Away from the first keys: hear what a tune does above the cadence |
| 174 | Seventh Inversions #2 | H2/4 | all | two full seventh chords with same-bass alternatives in different inversions, all twelve keys | all twelve keys | Away from the first keys: bind bass to complete harmony |
| 175 | Melody and Bass #2 | M4+B3 | all | four-note lead and three basses of the same changing loop, all twelve keys | all twelve keys | Away from the first keys: change attention on a second hearing |
| 176 | Song Melody #7 | M4/M5 | one signature | a new song in twelve linked phrases: Seventh Arpeggios, Chromatic Melody, Five Notes, Melody over ii-V–I, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |
| 177 | Song Chords #2 | H1/4/H4/3/H3/3/H2/4 | one signature | a new song in twelve linked phrases: Seventh Qualities, Four Triads, Major ii-V–I, Seventh Inversions, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |

### 8. Secondary dominants and moving bass

| No. | Title | Part | Keys | Material | New | Why |
| --- | --- | --- | --- | --- | --- | --- |
| 178 | Five-Note Leaps #1 | M5 | near | one or two 4–8 leaps in a run or changing arpeggio, clear | two possible jumps in five notes | Regain the line after a second skip |
| 179 | Bass Review #3 | B4 | all | Bass Under a Melody / Bass by Step / Chromatic Bass, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 180 | Minor ii-V-i #1 | H3/4 | Am Em Dm | ii as m7, half-diminished or diminished seventh, V7, then i7, VImaj7 or iv7 over the same bass, clear | three full chords in minor cadence families | Hear minor preparation and resolution |
| 181 | Melody Review #2 | M4 | all | Broken Chords / Seventh Arpeggios / Chromatic Melody, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 182 | Chord Review #4 | H1/4/H4/3/H3/3 | all | Seventh Qualities / Four Triads / Major ii-V–I, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 183 | Bass Embellishments #1 | B4 | near | two attacks per chord, chord member, passing step or chromatic approach between beats, clear | a second low attack between changes | Separate bass motion from chord rhythm |
| 184 | Sixth Chords #1 | H1/4 | near | 6, 7 and maj7 above a major third or m6, m7 and m(maj7) above a minor one, the same root and fifth, clear | added sixth against the seventh | Hear sixth versus seventh |
| 185 | Minor Phrases #1 | M5 | Am Em Dm | natural and raised sixth and seventh over minor cadences, clear | five notes with variable minor degrees | Keep the minor inflections in context |
| 186 | Secondary Dominants #1 | H2/3 | C G F | V7 of V, ii or vi against 7sus4 and m7 on the same root, then its goal, drawn in the same way, clear | local leading tones of V, ii and vi | Hear a local dominant against the scale |
| 187 | Melody over Dominants #1 | M5 | C G F | five notes under one outline, one of them 5, #5 or 6 over III7, 1, #1 or 2 over VI7, 4, #4 or 5 over II7, clear | the raised notes of secondary dominants in a tune | Hear the same harmony from the side of the tune |
| 188 | Chromatic Leaps #1 | M5 | near | two places drawn apart from each other, one of them reached by a leap of a third to a sixth, clear | two separated inflections | Separate a jump from a chromatic change |
| 189 | Suspended Sevenths #1 | H2/4 | near | 7sus4 7 m7 on the same bass before changing resolution, clear | a suspension above a seventh | Hear moving or held suspensions |
| 190 | Melody and Triad #1 | M4+H1/3 | near | four notes and one full triad against varying bass position, clear | a chord after melodic recall | Switch from a line to a chord |
| 191 | Two Notes #14 | M2 | all | 2–8 over two chord changes with a crossing line, one hearing, quicker music | one hearing | Recover the whole span range after longer phrases |
| 192 | Seventh Progressions #1 | H4/3 | near | four shells through loops, cadences and turnarounds, two inside changes, clear | a fourth shell in the progression | Keep guide tones across the bar line |
| 193 | Five-Note Leaps #2 | M5 | all | one or two 4–8 leaps in a run or changing arpeggio, all twelve keys | all twelve keys | Away from the first keys: regain the line after a second skip |
| 194 | Minor ii-V-i #2 | H3/4 | minor | ii as m7, half-diminished or diminished seventh, V7, then i7, VImaj7 or iv7 over the same bass, all twelve keys | all twelve keys | Away from the first keys: hear minor preparation and resolution |
| 195 | Bass Embellishments #2 | B4 | all | two attacks per chord, chord member, passing step or chromatic approach between beats, all twelve keys | all twelve keys | Away from the first keys: separate bass motion from chord rhythm |
| 196 | Sixth Chords #2 | H1/4 | all | 6, 7 and maj7 above a major third or m6, m7 and m(maj7) above a minor one, the same root and fifth, all twelve keys | all twelve keys | Away from the first keys: hear sixth versus seventh |
| 197 | Minor Phrases #2 | M5 | minor | natural and raised sixth and seventh over minor cadences, all twelve keys | all twelve keys | Away from the first keys: keep the minor inflections in context |
| 198 | Secondary Dominants #2 | H2/3 | major | V7 of V, ii or vi against 7sus4 and m7 on the same root, then its goal, drawn in the same way, all twelve keys | all twelve keys | Away from the first keys: hear a local dominant against the scale |
| 199 | Melody over Dominants #2 | M5 | major | five notes under one outline, one of them 5, #5 or 6 over III7, 1, #1 or 2 over VI7, 4, #4 or 5 over II7, all twelve keys | all twelve keys | Away from the first keys: hear the same harmony from the side of the tune |
| 200 | Key Review #2 | K1 | all | Finding the Tonic #1–3 / Finding the Tonic #4–5, 6 of each | mixed, one hearing | Tell them apart without being told which comes |
| 201 | Chord Review #5 | H1/3/H1/4 | all | Diminished Triads / Seventh Chords / Full Seventh Chords, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 202 | Chromatic Leaps #2 | M5 | all | two places drawn apart from each other, one of them reached by a leap of a third to a sixth, all twelve keys | all twelve keys | Away from the first keys: separate a jump from a chromatic change |
| 203 | Suspended Sevenths #2 | H2/4 | all | 7sus4 7 m7 on the same bass before changing resolution, all twelve keys | all twelve keys | Away from the first keys: hear moving or held suspensions |
| 204 | Melody and Triad #2 | M4+H1/3 | all | four notes and one full triad against varying bass position, all twelve keys | all twelve keys | Away from the first keys: switch from a line to a chord |
| 205 | Seventh Progressions #2 | H4/3 | all | four shells through loops, cadences and turnarounds, two inside changes, all twelve keys | all twelve keys | Away from the first keys: keep guide tones across the bar line |
| 206 | Melody Review #3 | M4/M2 | all | Pentatonic Melody / Chromatic Pairs / Suspensions, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 207 | Song Melody #8 | M5 | one signature | a new song in twelve linked phrases: Five-Note Leaps, Minor Phrases, Melody over Dominants, Chromatic Leaps, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |
| 208 | Song Bass and Chords #2 | B4/H4/3 | one signature | a new song in twelve linked phrases: Bass Embellishments and four shells with secondary dominants, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |

### 9. Borrowed and slash chords

| No. | Title | Part | Keys | Material | New | Why |
| --- | --- | --- | --- | --- | --- | --- |
| 209 | Six Notes #1 | M6 | near | two three-note figures with an altered return, steps and leaps, clear | a changed three-note return | Hear a motif without assuming a copy |
| 210 | Secondary Dominants #3 | H2/3 | C G F | V7 of IV, iii or V against 7sus4 and m7 on the same root, then its goal, drawn in the same way, clear | local leading tones of IV and iii | Catch less familiar local goals |
| 211 | Melody Review #4 | M5 | all | Melody over ii-V–I / Five-Note Leaps / Minor Phrases, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 212 | Chord Review #6 | H2/4/H3/4/H1/4 | all | Seventh Inversions / Minor ii-V–i / Sixth Chords, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 213 | Walking Bass #1 | B6 | near | three chord spans with two bass attacks each, chord tone or approach, clear | six walking attacks | Carry an extra moving cell |
| 214 | Blue Notes #1 | M5 | C G F | five notes over major, two places drawn apart from each other out of 2 b3 3, 4 b5 5 or 6 b7 7, clear | variable blue notes over major | Keep the lowered notes apart from minor |
| 215 | Modal Mixture #1 | H2/4 | C G F | IVmaj7, iv7 or iv6, or ii7, half-diminished or diminished ii, then a goal drawn from three, clear | minor subdominant colors in major | Hear borrowed predominant color |
| 216 | Slash Chords #1 | H2/4 | near | IV/5, ii/5 or V7sus4 over the same bass, V/1 and I7/b7 among them, held in half of the questions and released in the others, clear | a stable bass under changing triads | Separate a held bass from its upper shape |
| 217 | Dictation Review #1 | M4+B3/M4+H1/3 | all | Melody and Bass / Melody and Triad, 6 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 218 | Chord Review #7 | H2/3/H2/4/H4/3 | all | Secondary Dominants #1–2 / Suspended Sevenths / Seventh Progressions, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 219 | Borrowed Notes #1 | M6 | C G F | six notes under one outline, one of them 5, b6 or 6 over iv, 2, b3 or 3 over bVI, 6, b7 or 7 over bVII, clear | the notes of the parallel minor in a major tune | Hear the borrowed chord from the side of the tune |
| 220 | Bass Review #4 | B4 | all | Bass Under a Melody / Bass by Step / Chromatic Bass, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 221 | Six-Note Turns #1 | M6 | near | two variable chromatic approaches around a landing or an enclosure plus leap, clear | chromatic enclosure in a longer line | Hold both sides of an approach |
| 222 | Bass and Chords #1 | W1/3 | near | one triad or shell with an additional low chord member, step or chromatic link, clear | a bass link entered after the upper notes | Attach a second bass to one chord |
| 223 | Melody Review #5 | M4 | all | Broken Chords / Seventh Arpeggios / Chromatic Melody, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 224 | Chord Review #8 | H1/4/H4/3/H3/3 | all | Seventh Qualities / Four Triads / Major ii-V–I, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 225 | Melody and Chords #1 | M4+H2/3 | near | four-note tune and two changing triads or shells, clear | two chords after melodic recall | Carry a change on the second hearing |
| 226 | Secondary ii-V #1 | H3/4 | C G F | ii-V7 to ii, iii, IV, V or vi, the first chord m7, half-diminished or diminished, the goal drawn from three, clear | the local predominant as well as its dominant | Recognize temporary arrivals |
| 227 | Six Notes #2 | M6 | all | two three-note figures with an altered return, steps and leaps, all twelve keys | all twelve keys | Away from the first keys: hear a motif without assuming a copy |
| 228 | Secondary Dominants #4 | H2/3 | major | V7 of IV, iii or V against 7sus4 and m7 on the same root, then its goal, drawn in the same way, all twelve keys | all twelve keys | Away from the first keys: catch less familiar local goals |
| 229 | Walking Bass #2 | B6 | all | three chord spans with two bass attacks each, chord tone or approach, all twelve keys | all twelve keys | Away from the first keys: carry an extra moving cell |
| 230 | Blue Notes #2 | M5 | major | five notes over major, two places drawn apart from each other out of 2 b3 3, 4 b5 5 or 6 b7 7, all twelve keys | all twelve keys | Away from the first keys: keep the lowered notes apart from minor |
| 231 | Modal Mixture #2 | H2/4 | major | IVmaj7, iv7 or iv6, or ii7, half-diminished or diminished ii, then a goal drawn from three, all twelve keys | all twelve keys | Away from the first keys: hear borrowed predominant color |
| 232 | Slash Chords #2 | H2/4 | all | IV/5, ii/5 or V7sus4 over the same bass, V/1 and I7/b7 among them, held in half of the questions and released in the others, all twelve keys | all twelve keys | Away from the first keys: separate a held bass from its upper shape |
| 233 | Borrowed Notes #2 | M6 | major | six notes under one outline, one of them 5, b6 or 6 over iv, 2, b3 or 3 over bVI, 6, b7 or 7 over bVII, all twelve keys | all twelve keys | Away from the first keys: hear the borrowed chord from the side of the tune |
| 234 | Six-Note Turns #2 | M6 | all | two variable chromatic approaches around a landing or an enclosure plus leap, all twelve keys | all twelve keys | Away from the first keys: hold both sides of an approach |
| 235 | Bass and Chords #2 | W1/3 | all | one triad or shell with an additional low chord member, step or chromatic link, all twelve keys | all twelve keys | Away from the first keys: attach a second bass to one chord |
| 236 | Melody and Chords #2 | M4+H2/3 | all | four-note tune and two changing triads or shells, all twelve keys | all twelve keys | Away from the first keys: carry a change on the second hearing |
| 237 | Secondary ii-V #2 | H3/4 | major | ii-V7 to ii, iii, IV, V or vi, the first chord m7, half-diminished or diminished, the goal drawn from three, all twelve keys | all twelve keys | Away from the first keys: recognize temporary arrivals |
| 238 | Song Melody #9 | M6/M5 | one signature | a new song in twelve linked phrases: Six Notes, Blue Notes, Borrowed Notes, Six-Note Turns, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |
| 239 | Song Chords #3 | H2/3/H2/4/W1/3/H3/4 | one signature | a new song in twelve linked phrases: Secondary Dominants #3–4, Modal Mixture, Slash Chords, Bass and Chords #1–2, Secondary ii-V, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |

### 10. Eight notes and chord colors

| No. | Title | Part | Keys | Material | New | Why |
| --- | --- | --- | --- | --- | --- | --- |
| 240 | Seven Notes #1 | M7 | near | 3+4 or 4+3 with a varied repeat, chromatic approach or wide leap, clear | a join between three and four attacks | Maintain the unequal join |
| 241 | Borrowed Chords #1 | H3/4 | C G F | bIIImaj7, bVImaj7, bVIImaj7 or iv in loops of three chords, each drawn from three chords on its root, clear | three borrowed roots | Distinguish mixture from a move of home |
| 242 | Bass and Chords #3 | W2/3 | near | two triads or shells with two independent moving bass links, clear | two bass links around a chord change | Play a bass line through a change |
| 243 | Sequences #1 | M6 | near | two related figures, vary the interval of transposition and one inside pitch, clear | a sequence with a changed member | Hear the change in a sequence |
| 244 | Ninths #1 | H1/4 | near | bass, third and seventh with 5, 9 or 13, clear | ninth against fifth and thirteenth | Locate the color within a voicing |
| 245 | Guide Tones #1 | M6 | near | four landings and two notes between them, thirds that lead to sevenths and back, one landing on the third, seventh or fifth, clear | the inner line that carries a progression | Hear the harmony as a melody |
| 246 | Chord Review #9 | H2/3/H2/4 | all | Secondary Dominants #3–4 / Modal Mixture / Slash Chords, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 247 | Melody Review #6 | M5 | all | Melody over Dominants / Chromatic Leaps / Blue Notes, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 248 | Chromatic Lines #1 | B8 | near | four chords with two low notes each, at least one of them outside the key, clear | eight bass attacks through four changes | Sustain the bass through a turnaround |
| 249 | Eight Notes #1 | M8 | near | two four-note figures, independent endings, one leap per figure, clear | two full groups of four | Join two short phrases |
| 250 | Passing Chords #1 | H3/4 | near | a passing diminished seventh on #1, #4 or #5 against half-diminished and m7 on the same root, between two changing chords, clear | a chromatic connector with a diminished seventh | Identify an altered link under motion |
| 251 | Melody and Sevenths #1 | M4+H2/4 | near | four-note tune and two four-note chords, sevenths or sixths, with a changed inner voice, clear | distinguish a seventh from a sixth on the second pass | Keep the fifth under the lead |
| 252 | Melody Review #7 | M5 | all | Melody over ii-V–I / Five-Note Leaps / Minor Phrases, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 253 | Chord Review #10 | H2/4/H3/4/H1/4 | all | Seventh Inversions / Minor ii-V–i / Sixth Chords, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 254 | Bass Review #5 | B4 | all | Bass Progressions / Minor Bass / Bass Inversions, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 255 | Chord Review #11 | H1/2/H1/3 | major | Two-Part Harmony / Triads / Inversions, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 256 | Melody and Bass Line #1 | M4+W2/3 | near | four notes, then two chords with a moving bass after each chord, clear | the walking part of the left hand after the tune | Tell a changing bass from a changing chord |
| 257 | Seven Notes #2 | M7 | all | 3+4 or 4+3 with a varied repeat, chromatic approach or wide leap, all twelve keys | all twelve keys | Away from the first keys: maintain the unequal join |
| 258 | Dictation Review #2 | M4+B3/M4+H1/3 | all | Melody and Bass / Melody and Triad, 6 of each | mixed, one hearing | Tell them apart without being told which comes |
| 259 | Borrowed Chords #2 | H3/4 | major | bIIImaj7, bVImaj7, bVIImaj7 or iv in loops of three chords, each drawn from three chords on its root, all twelve keys | all twelve keys | Away from the first keys: distinguish mixture from a move of home |
| 260 | Bass and Chords #4 | W2/3 | all | two triads or shells with two independent moving bass links, all twelve keys | all twelve keys | Away from the first keys: play a bass line through a change |
| 261 | Sequences #2 | M6 | all | two related figures, vary the interval of transposition and one inside pitch, all twelve keys | all twelve keys | Away from the first keys: hear the change in a sequence |
| 262 | Ninths #2 | H1/4 | all | bass, third and seventh with 5, 9 or 13, all twelve keys | all twelve keys | Away from the first keys: locate the color within a voicing |
| 263 | Guide Tones #2 | M6 | all | four landings and two notes between them, thirds that lead to sevenths and back, one landing on the third, seventh or fifth, all twelve keys | all twelve keys | Away from the first keys: hear the harmony as a melody |
| 264 | Chord Review #12 | H2/3/H2/4/H4/3 | all | Secondary Dominants #1–2 / Suspended Sevenths / Seventh Progressions, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 265 | Chromatic Lines #2 | B8 | all | four chords with two low notes each, at least one of them outside the key, all twelve keys | all twelve keys | Away from the first keys: sustain the bass through a turnaround |
| 266 | Eight Notes #2 | M8 | all | two four-note figures, independent endings, one leap per figure, all twelve keys | all twelve keys | Away from the first keys: join two short phrases |
| 267 | Passing Chords #2 | H3/4 | all | a passing diminished seventh on #1, #4 or #5 against half-diminished and m7 on the same root, between two changing chords, all twelve keys | all twelve keys | Away from the first keys: identify an altered link under motion |
| 268 | Melody and Sevenths #2 | M4+H2/4 | all | four-note tune and two four-note chords, sevenths or sixths, with a changed inner voice, all twelve keys | all twelve keys | Away from the first keys: keep the fifth under the lead |
| 269 | Melody and Bass Line #2 | M4+W2/3 | all | four notes, then two chords with a moving bass after each chord, all twelve keys | all twelve keys | Away from the first keys: tell a changing bass from a changing chord |
| 270 | Song Melody #10 | M7/M6/M8 | one signature | a new song in twelve linked phrases: Seven Notes, Sequences, Guide Tones, Eight Notes, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |
| 271 | Song Bass and Chords #3 | B8/W2/3 | one signature | a new song in twelve linked phrases: Chromatic Lines and two shells with independent bass links, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |

### 11. Altered chords and substitutes

| No. | Title | Part | Keys | Material | New | Why |
| --- | --- | --- | --- | --- | --- | --- |
| 272 | Melody over Chords #1 | M8 | near | four pairs, one over each chord of a borrowed or applied loop with chromatic landings, clear | four pairs over chromatic harmony | Follow the tune through reharmonization |
| 273 | Added Notes #1 | H2/4 | near | two chords of bass, third, seventh and one more: 5, 9 or 11 on minor, 5, 9 or 13 on major and dominant, clear | an eleventh on a minor chord in a two-chord progression | Hear the extension in motion |
| 274 | Melodic Extensions #1 | M8 | near | eight notes that go to the ninth, eleventh or thirteenth of the chord, or to a chord tone beside it, clear | resting places outside the chord | Hear the color of a chord in the tune |
| 275 | Chord Review #13 | H3/4/W2/3 | all | Secondary ii-V / Borrowed Chords / Bass and Chords #3–4, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 276 | Nine Notes #1 | M9 | near | three related groups of three with two changed links over a turnaround, clear | three independent groups in memory | Retain a third figure |
| 277 | Altered Ninths #1 | H2/4 | near | dominant shell plus b9 9 or #9 with varied resolution to major or minor, clear | lowered and raised ninth in context | Hear an altered extension before it resolves |
| 278 | Melody Review #8 | M6 | all | Borrowed Notes / Six-Note Turns / Sequences, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 279 | Melody and Harmony #1 | M6+H2/4 | near | six chromatic and diatonic notes with two colored chords, clear | six-note melody before two extended chords | Keep color after a longer tune |
| 280 | Tritone Substitution #1 | H3/4 | near | six home, six to ii, iii, IV, V or vi, in minor to III, iv or VI, the dominant or its substitute, each with b9, 9 or #9, clear | a substitute root under shared guide tones | Hear substitution beyond shared guide tones |
| 281 | Key Review #3 | K1 | all | Finding the Tonic #1–3 / Finding the Tonic #4–5, 6 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 282 | Dictation Review #3 | M4+H2/3/M4+W2/3 | all | Melody and Chords / Melody and Bass Line #1–2, 6 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 283 | Chord Review #14 | H1/3/H1/4 | all | Diminished Triads / Seventh Chords / Full Seventh Chords, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 284 | Altered Scale #1 | M8 | near | seven notes of the altered scale over V7, one of them #9, b5 or a note beside it, the eighth resolves by step, clear | altered notes in a line | Hear the altered chord from the side of the tune |
| 285 | Altered Dominants #1 | H2/4 | near | dominant shell plus #11 b13 or 13 with changing goal, clear | raised eleventh and lowered thirteenth | Separate nearby upper colors |
| 286 | Melody over Chords #2 | M8 | all | four pairs, one over each chord of a borrowed or applied loop with chromatic landings, all twelve keys | all twelve keys | Away from the first keys: follow the tune through reharmonization |
| 287 | Added Notes #2 | H2/4 | all | two chords of bass, third, seventh and one more: 5, 9 or 11 on minor, 5, 9 or 13 on major and dominant, all twelve keys | all twelve keys | Away from the first keys: hear the extension in motion |
| 288 | Melodic Extensions #2 | M8 | all | eight notes that go to the ninth, eleventh or thirteenth of the chord, or to a chord tone beside it, all twelve keys | all twelve keys | Away from the first keys: hear the color of a chord in the tune |
| 289 | Chord Review #15 | H2/3/H2/4 | all | Secondary Dominants #3–4 / Modal Mixture / Slash Chords, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 290 | Nine Notes #2 | M9 | all | three related groups of three with two changed links over a turnaround, all twelve keys | all twelve keys | Away from the first keys: retain a third figure |
| 291 | Altered Ninths #2 | H2/4 | all | dominant shell plus b9 9 or #9 with varied resolution to major or minor, all twelve keys | all twelve keys | Away from the first keys: hear an altered extension before it resolves |
| 292 | Melody Review #9 | M5 | all | Melody over Dominants / Chromatic Leaps / Blue Notes, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 293 | Melody and Harmony #2 | M6+H2/4 | all | six chromatic and diatonic notes with two colored chords, all twelve keys | all twelve keys | Away from the first keys: keep color after a longer tune |
| 294 | Melody Review #10 | M4/M2 | all | Pentatonic Melody / Chromatic Pairs / Suspensions, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 295 | Tritone Substitution #2 | H3/4 | all | six home, six to ii, iii, IV, V or vi, in minor to III, iv or VI, the dominant or its substitute, each with b9, 9 or #9, all twelve keys | all twelve keys | Away from the first keys: hear substitution beyond shared guide tones |
| 296 | Altered Scale #2 | M8 | all | seven notes of the altered scale over V7, one of them #9, b5 or a note beside it, the eighth resolves by step, all twelve keys | all twelve keys | Away from the first keys: hear the altered chord from the side of the tune |
| 297 | Altered Dominants #2 | H2/4 | all | dominant shell plus #11 b13 or 13 with changing goal, all twelve keys | all twelve keys | Away from the first keys: separate nearby upper colors |
| 298 | Song Melody #11 | M8/M9 | one signature | a new song in twelve linked phrases: Melody over Chords, Melodic Extensions, Nine Notes, Altered Scale, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |
| 299 | Song Chords #4 | H3/4/W2/4 | one signature | a new song in twelve linked phrases: Added Notes, Altered Ninths, Tritone Substitution and Altered Dominants, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |

### 12. Long lines and full voicings

| No. | Title | Part | Keys | Material | New | Why |
| --- | --- | --- | --- | --- | --- | --- |
| 300 | Ten Notes #1 | M10 | near | two fives crossing a chord boundary with leap and inflection, clear | two linked five-note groups | Hold a longer answer |
| 301 | Chord Review #16 | H1/4/H3/4/H2/4 | all | Ninths / Passing Chords / Added Notes, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 302 | Melody Review #11 | M6/M8 | all | Guide Tones / Eight Notes / Melody over Chords, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 303 | Bass Counterpoint #1 | B8 | near | four changing grips with walking bass, repeats and octave rivals under a moving lead, clear | independent bass under dense attacks | Recover the low line in a dense mix |
| 304 | Wide-Range Melody #1 | M10 | near | ten notes with two leaps of a sixth to an octave, a chromatic note or one of its two neighbors before the end, clear | a phrase that changes its register | Keep the key through both registers |
| 305 | Bass Review #6 | B4 | all | Bass Under a Melody / Bass by Step / Chromatic Bass, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 306 | Melody Review #12 | M4 | all | Broken Chords / Seventh Arpeggios / Chromatic Melody, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 307 | Extended Chords #1 | H1/5 | near | extended major, minor, dominant, altered, half-diminished and suspended sevenths, including three ninths under the same 13, clear | five distinct chord classes | Retain two inner decisions |
| 308 | Twelve Notes #1 | M12 | near | three fours with changed link and closing chromatic approach, clear | a third group of four | Sustain a complete long line |
| 309 | Chord Review #17 | H1/4/H4/3/H3/3 | all | Seventh Qualities / Four Triads / Major ii-V–I, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 310 | Tonal Center #1 | K1 | C G F D Bb Am Em Dm Bm Gm | a named reference independent of the key, two closes over changing basses, then a single note that belongs to every key alike, clear | a pitch reference without a key cue | Locate home without a tonic lamp |
| 311 | Walking Bass Lines #1 | W3/3 | near | three chords, bass with third and seventh, with six bass attacks, at least one of them passing by steps, clear | a third walking cell | Carry a walking figure beyond two spans |
| 312 | Melody and Harmony #3 | M8+H2/4 | near | eight notes above two extended chords, change both parts independently, clear | eight notes before switching attention | Switch after two linked figures |
| 313 | Chord Review #18 | H2/4/H3/4 | all | Altered Ninths / Tritone Substitution / Altered Dominants, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 314 | Melody and Cadence #1 | M4+H3/4 | near | four notes, then three full sevenths, half major and half minor ii-V, that arrive, deceive or turn back to IV or iv, clear | three full chords after a tune | Keep a whole cadence for the second hearing |
| 315 | Chord Voicings #1 | H2/5 | near | two five-note chords, with changing preparations and dominants or a common thirteenth, clear | two five-class sonorities | Listen inside moving voicings |
| 316 | Ten Notes #2 | M10 | all | two fives crossing a chord boundary with leap and inflection, all twelve keys | all twelve keys | Away from the first keys: hold a longer answer |
| 317 | Chord Review #19 | H3/4/W2/3 | all | Secondary ii-V / Borrowed Chords / Bass and Chords #3–4, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 318 | Bass Counterpoint #2 | B8 | all | four changing grips with walking bass, repeats and octave rivals under a moving lead, all twelve keys | all twelve keys | Away from the first keys: recover the low line in a dense mix |
| 319 | Wide-Range Melody #2 | M10 | all | ten notes with two leaps of a sixth to an octave, a chromatic note or one of its two neighbors before the end, all twelve keys | all twelve keys | Away from the first keys: keep the key through both registers |
| 320 | Extended Chords #2 | H1/5 | all | extended major, minor, dominant, altered, half-diminished and suspended sevenths, including three ninths under the same 13, all twelve keys | all twelve keys | Away from the first keys: retain two inner decisions |
| 321 | Twelve Notes #2 | M12 | all | three fours with changed link and closing chromatic approach, all twelve keys | all twelve keys | Away from the first keys: sustain a complete long line |
| 322 | Tonal Center #2 | K1 | all | a named reference independent of the key, two closes over changing basses, then a single note that belongs to every key alike, all twelve keys | all twelve keys | Away from the first keys: locate home without a tonic lamp |
| 323 | Dictation Review #4 | M4+H2/3/M4+W2/3 | all | Melody and Chords / Melody and Bass Line #1–2, 6 of each | mixed, one hearing | Tell them apart without being told which comes |
| 324 | Melody Review #13 | M6 | all | Borrowed Notes / Six-Note Turns / Sequences, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 325 | Walking Bass Lines #2 | W3/3 | all | three chords, bass with third and seventh, with six bass attacks, at least one of them passing by steps, all twelve keys | all twelve keys | Away from the first keys: carry a walking figure beyond two spans |
| 326 | Melody and Harmony #4 | M8+H2/4 | all | eight notes above two extended chords, change both parts independently, all twelve keys | all twelve keys | Away from the first keys: switch after two linked figures |
| 327 | Melody and Cadence #2 | M4+H3/4 | all | four notes, then three full sevenths, half major and half minor ii-V, that arrive, deceive or turn back to IV or iv, all twelve keys | all twelve keys | Away from the first keys: keep a whole cadence for the second hearing |
| 328 | Chord Voicings #2 | H2/5 | all | two five-note chords, with changing preparations and dominants or a common thirteenth, all twelve keys | all twelve keys | Away from the first keys: listen inside moving voicings |
| 329 | Song Melody #12 | M10/M12 | one signature | a new song in twelve linked phrases: Ten Notes, Wide-Range Melody, Twelve Notes, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |
| 330 | Song Bass and Chords #4 | B8/H2/5 | one signature | a new song in twelve linked phrases: Bass Counterpoint and two full voicings under a common top, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |

### 13. Related keys and shifts by a third

| No. | Title | Part | Keys | Material | New | Why |
| --- | --- | --- | --- | --- | --- | --- |
| 331 | Related Keys #1 | K1 | near | stay, relative or fifth-related shift, a close that confirms it, then a single note, clear | confirmation of a new relative or nearby tonic | Separate a local dominant from a new center |
| 332 | Bass Review #7 | B6/B8 | all | Walking Bass / Chromatic Lines / Bass Counterpoint, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 333 | Melody in New Keys #1 | M4 | near | 2+2 through a related shift, vary the first landing, clear | a pair on each side of a shift | Cross a boundary without a new cue |
| 334 | Chord Review #20 | H2/4/H3/4/H1/4 | all | Seventh Inversions / Minor ii-V–i / Sixth Chords, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 335 | Melody Review #14 | M8/M10 | all | Melodic Extensions / Altered Scale / Wide-Range Melody, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 336 | Bass in New Keys #1 | B4 | near | two plus two basses through a related shift, vary inversion or approach, clear | two basses on each side of a shift | Track the bottom across the boundary |
| 337 | Melody Review #15 | M5 | all | Melody over ii-V–I / Five-Note Leaps / Minor Phrases, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 338 | Pivot Chords #1 | H2/4 | near | last pivot and first changed harmony of a related shift with moving inner pitches, clear | a shared chord entering a different key | Keep common tones while other notes move |
| 339 | Dictation Review #5 | M6+H2/4/M8+H2/4 | all | Melody and Harmony #1–2 / Melody and Harmony #3–4, 6 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 340 | Direct Modulation #1 | K1 | C G F | stay or direct shift by +3 or −3, then a close over a changing bass and a single note, clear | direct movement by a minor third | Hear a third change without a pivot |
| 341 | Dictation Review #6 | M4+B3/M4+H1/3 | all | Melody and Bass / Melody and Triad, 6 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 342 | Chord Review #21 | H1/4/H3/4/H2/4 | all | Ninths / Passing Chords / Added Notes, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 343 | Keys a Third Apart #1 | M6 | C G F | 3+3 across a stay or direct ±3 shift, lead crosses on a common tone or leap, clear | a longer line through a third shift | Hold the tune when the map jumps |
| 344 | Dominant Preparation #1 | H3/4 | C G F | one old chord then dominant and arrival at 0 or ±3 with altered color, clear | a new dominant before a third-related tonic | Hear the preparation for a new third-related key |
| 345 | Relative Keys #1 | M6 | near | 3+3 across a relative change, parallel change or stay, clear | relative versus parallel change | Distinguish a new center from a new collection |
| 346 | Chord Review #22 | H2/3/H2/4/H4/3 | all | Secondary Dominants #1–2 / Suspended Sevenths / Seventh Progressions, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 347 | Melody Review #16 | M6/M8 | all | Guide Tones / Eight Notes / Melody over Chords, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 348 | Changing Key #1 | M4+H2/4 | near | one pair and one chord on each side of a related shift, clear | a second pass across the same change | Carry a common reference through both parts |
| 349 | Melody and Bass Line #3 | M6+W2/4 | near | six notes, then two four-note chords, sevenths or sixths, with a moving bass after each chord, clear | a longer tune and full chords | The accompaniment of the last songs in one key |
| 350 | Relative Cadences #1 | H4/3 | near | two pairs of ii and V7 across relative, parallel or unchanged home, the first of each drawn from three, clear | two full cadential pairs in different modes | Retain what moves when keys share notes |
| 351 | Related Keys #2 | K1 | all | stay, relative or fifth-related shift, a close that confirms it, then a single note, all twelve keys | all twelve keys | Away from the first keys: separate a local dominant from a new center |
| 352 | Melody in New Keys #2 | M4 | all | 2+2 through a related shift, vary the first landing, all twelve keys | all twelve keys | Away from the first keys: cross a boundary without a new cue |
| 353 | Bass in New Keys #2 | B4 | all | two plus two basses through a related shift, vary inversion or approach, all twelve keys | all twelve keys | Away from the first keys: track the bottom across the boundary |
| 354 | Pivot Chords #2 | H2/4 | all | last pivot and first changed harmony of a related shift with moving inner pitches, all twelve keys | all twelve keys | Away from the first keys: keep common tones while other notes move |
| 355 | Direct Modulation #2 | K1 | major | stay or direct shift by +3 or −3, then a close over a changing bass and a single note, all twelve keys | all twelve keys | Away from the first keys: hear a third change without a pivot |
| 356 | Chord Review #23 | H2/4/H3/4 | all | Altered Ninths / Tritone Substitution / Altered Dominants, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 357 | Keys a Third Apart #2 | M6 | major | 3+3 across a stay or direct ±3 shift, lead crosses on a common tone or leap, all twelve keys | all twelve keys | Away from the first keys: hold the tune when the map jumps |
| 358 | Dominant Preparation #2 | H3/4 | major | one old chord then dominant and arrival at 0 or ±3 with altered color, all twelve keys | all twelve keys | Away from the first keys: hear the preparation for a new third-related key |
| 359 | Relative Keys #2 | M6 | all | 3+3 across a relative change, parallel change or stay, all twelve keys | all twelve keys | Away from the first keys: distinguish a new center from a new collection |
| 360 | Changing Key #2 | M4+H2/4 | all | one pair and one chord on each side of a related shift, all twelve keys | all twelve keys | Away from the first keys: carry a common reference through both parts |
| 361 | Melody and Bass Line #4 | M6+W2/4 | all | six notes, then two four-note chords, sevenths or sixths, with a moving bass after each chord, all twelve keys | all twelve keys | Away from the first keys: the accompaniment of the last songs in one key |
| 362 | Relative Cadences #2 | H4/3 | all | two pairs of ii and V7 across relative, parallel or unchanged home, the first of each drawn from three, all twelve keys | all twelve keys | Away from the first keys: retain what moves when keys share notes |
| 363 | Song Melody #13 | M4/M6 | its keys | a new song in twelve linked phrases: Melody in New Keys, Keys a Third Apart, Relative Keys, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |
| 364 | Song Dictation #1 | H2/4/H4/3/M4+H3/4 | its keys | a new song in twelve linked phrases: Pivot Chords, Relative Cadences, and Dominant Preparation after four notes of melody, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |

### 14. Changes to any key

| No. | Title | Part | Keys | Material | New | Why |
| --- | --- | --- | --- | --- | --- | --- |
| 365 | Chorus Key Change #1 | K1 | C G F | stay or +1 +2, then a close over a changing bass and a single note, clear | a semitone or tone lift beside a stay | Separate two nearby upward shifts |
| 366 | Chorus Melody #1 | M6 | C G F | three notes each side of 0 +1 +2 with independent changed motif, clear | a changed figure across a chorus lift | Hear the lift and the rewritten line |
| 367 | Key Review #4 | K1 | all | Tonal Center / Related Keys, 6 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 368 | Chorus Chords #1 | H3/4 | C G F | one old plus two new changes at 0 +1 +2, new section may start off tonic, clear | the new section starting away from I | Copy a lifted chorus without a root cue |
| 369 | Distant Keys #1 | K1 | near | 0 ±1 ±2 ±3 ±4 ±5 or 6 with a close that confirms it, then a single note, clear | all twelve destination classes | Locate home across all distances |
| 370 | Chord Review #24 | W3/3/H2/5/H2/4 | all | Walking Bass Lines / Chord Voicings / Pivot Chords, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 371 | Changing Bass #1 | B6 | near | three plus three basses across a change of key, half of them to related keys, the new bass may enter off tonic, clear | a longer moving bass through a shift | Keep low motion through a distant shift |
| 372 | Chord Review #25 | H2/3/H2/4 | all | Secondary Dominants #3–4 / Modal Mixture / Slash Chords, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 373 | Bass Review #8 | B6/B8 | all | Walking Bass / Chromatic Lines / Bass Counterpoint, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 374 | Dictation Review #7 | M4+H3/4/M6+W2/4 | all | Melody and Cadence / Melody and Bass Line #3–4, 6 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 375 | ii-V Melodies #1 | M8 | near | eight notes over two ii-V pairs with moving goals, chromatic approach, clear | a line through local keys | Hear the chain from the side of the tune |
| 376 | Modulating Melody #1 | M8 | near | four plus four notes across a change of key, half of them to related keys, chromatic entry and leap, clear | four notes each side of an unpredictable move | Track both halves of a changed motif |
| 377 | Modulating Chords #1 | H4/3 | near | two plus two chords, bass with third and seventh, through any change, direct or prepared, substitute or ordinary dominant, clear | four grips through a distant change | Recover inner motion after a distant move |
| 378 | Tonicization #1 | M8 | near | four pairs over tonicization, return or confirmed move with same opening, clear | similar openings with different continuations | Hold the line across an ambiguous boundary |
| 379 | Modulation #1 | M6+H2/4 | near | three notes and one chord on each side of a change of key, half of them to related keys, clear | both parts through a distant change | Switch at a distant boundary |
| 380 | Melody Review #17 | M12/M6 | all | Twelve Notes / Keys a Third Apart / Relative Keys, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 381 | Dictation Review #8 | M6+H2/4/M8+H2/4 | all | Melody and Harmony #1–2 / Melody and Harmony #3–4, 6 of each | mixed, one hearing | Tell them apart without being told which comes |
| 382 | Melody Review #18 | M8/M10 | all | Melodic Extensions / Altered Scale / Wide-Range Melody, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 383 | Consecutive ii-V #1 | H4/3 | near | two ii-V pairs, bass with third and seventh, with goals separated by 0 ±2 or ±5, second may resolve later, clear | two pairs without intermediate resolution | Hear two goals without two explicit tonics |
| 384 | Melody Review #19 | M5 | all | Melody over Dominants / Chromatic Leaps / Blue Notes, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 385 | Chorus Key Change #2 | K1 | major | stay or +1 +2, then a close over a changing bass and a single note, all twelve keys | all twelve keys | Away from the first keys: separate two nearby upward shifts |
| 386 | Chorus Melody #2 | M6 | major | three notes each side of 0 +1 +2 with independent changed motif, all twelve keys | all twelve keys | Away from the first keys: hear the lift and the rewritten line |
| 387 | Chorus Chords #2 | H3/4 | major | one old plus two new changes at 0 +1 +2, new section may start off tonic, all twelve keys | all twelve keys | Away from the first keys: copy a lifted chorus without a root cue |
| 388 | Distant Keys #2 | K1 | all | 0 ±1 ±2 ±3 ±4 ±5 or 6 with a close that confirms it, then a single note, all twelve keys | all twelve keys | Away from the first keys: locate home across all distances |
| 389 | Changing Bass #2 | B6 | all | three plus three basses across a change of key, half of them to related keys, the new bass may enter off tonic, all twelve keys | all twelve keys | Away from the first keys: keep low motion through a distant shift |
| 390 | ii-V Melodies #2 | M8 | all | eight notes over two ii-V pairs with moving goals, chromatic approach, all twelve keys | all twelve keys | Away from the first keys: hear the chain from the side of the tune |
| 391 | Modulating Melody #2 | M8 | all | four plus four notes across a change of key, half of them to related keys, chromatic entry and leap, all twelve keys | all twelve keys | Away from the first keys: track both halves of a changed motif |
| 392 | Modulating Chords #2 | H4/3 | all | two plus two chords, bass with third and seventh, through any change, direct or prepared, substitute or ordinary dominant, all twelve keys | all twelve keys | Away from the first keys: recover inner motion after a distant move |
| 393 | Tonicization #2 | M8 | all | four pairs over tonicization, return or confirmed move with same opening, all twelve keys | all twelve keys | Away from the first keys: hold the line across an ambiguous boundary |
| 394 | Modulation #2 | M6+H2/4 | all | three notes and one chord on each side of a change of key, half of them to related keys, all twelve keys | all twelve keys | Away from the first keys: switch at a distant boundary |
| 395 | Consecutive ii-V #2 | H4/3 | all | two ii-V pairs, bass with third and seventh, with goals separated by 0 ±2 or ±5, second may resolve later, all twelve keys | all twelve keys | Away from the first keys: hear two goals without two explicit tonics |
| 396 | Song Melody #14 | M6/M8 | its keys | a new song in twelve linked phrases: Chorus Melody, ii-V Melodies, Modulating Melody, Tonicization, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |
| 397 | Song Dictation #2 | B6/M6+W2/4 | its keys | a new song in twelve linked phrases: Changing Bass, and Melody and Bass Line #3–4 across a key change, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |

### 15. One change after another

| No. | Title | Part | Keys | Material | New | Why |
| --- | --- | --- | --- | --- | --- | --- |
| 398 | Changing Tonics #1 | K1 | near | two shifts from all distances including return and stay controls, play last home, clear | a final tonic after two boundaries | Retain the final reference |
| 399 | Chord Review #26 | H3/4/W2/3 | all | Secondary ii-V / Borrowed Chords / Bass and Chords #3–4, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 400 | Key Review #5 | K1 | major | Direct Modulation / Chorus Key Change, 6 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 401 | Chord Review #27 | H3/4/H4/3 | all | Dominant Preparation / Relative Cadences / Chorus Chords, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 402 | Two Key Changes #1 | M9 | near | 3+3+3 over two changes to any other key, both joins drawn, clear | two joins inside nine attacks | Move the map twice |
| 403 | Bass Through Changes #1 | B6 | near | two attacks in each of three regions with inversion or chromatic link, clear | low line through three regions | Retain two changes below the melody |
| 404 | Melody Review #20 | M6/M8 | all | Chorus Melody / ii-V Melodies / Modulating Melody, 4 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 405 | Dictation Review #9 | M4+H2/3/M4+W2/3 | all | Melody and Chords / Melody and Bass Line #1–2, 6 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 406 | Melody Review #21 | M6 | all | Borrowed Notes / Six-Note Turns / Sequences, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 407 | Chromatic ii-V #1 | H4/3 | near | two ii-V pairs, bass with third and seventh, moving by ±1 ±3 or ±4 with independent substitute basses, clear | two chromatic dominant pairs with substitutions | Track descending and ascending chains |
| 408 | Key Review #6 | K1 | all | Tonal Center / Related Keys, 6 of each | mixed, one hearing | Tell them apart without being told which comes |
| 409 | Longer Key Changes #1 | M10 | near | 3+4+3 across two changes to any other key, one prepared and one direct, clear | a direct and a prepared boundary together | Hear the second move without an exact sequence |
| 410 | Three Keys #1 | H4/3 | near | one chord, two chords, one chord in three different keys, borrowed roots in the middle, each as maj7, 7 or 6, clear | compressed harmony through three regions | Recover fast key changes through inner motion |
| 411 | Modulating Phrases #1 | M12 | near | 4+4+4 across two changes to any other key, one prepared and one direct, two chromatic notes or their diatonic neighbors and one wide leap, clear | a full line across two changes | Hear chromatic line and moving center together |
| 412 | Walking Modulations #1 | W3/3 | near | one chord with two low notes in each of three keys, one of them V7 or its substitute, clear | passing basses between moving centers | Carry moving bass through two shifts |
| 413 | Combined Dictation #1 | M6+H3/3 | near | two notes and one shell in each of three regions, opening on I, IV or VI, with a chord from the parallel key and a possible return to the opening key, clear | two changes on both passes | Track both changes even when the last one returns home |
| 414 | Chord Review #28 | W3/3/H2/5/H2/4 | all | Walking Bass Lines / Chord Voicings / Pivot Chords, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 415 | Dictation Review #10 | M4+H3/4/M6+W2/4 | all | Melody and Cadence / Melody and Bass Line #3–4, 6 of each | mixed, one hearing | Tell them apart without being told which comes |
| 416 | Changing Tonics #2 | K1 | all | two shifts from all distances including return and stay controls, play last home, all twelve keys | all twelve keys | Away from the first keys: retain the final reference |
| 417 | Two Key Changes #2 | M9 | all | 3+3+3 over two changes to any other key, both joins drawn, all twelve keys | all twelve keys | Away from the first keys: move the map twice |
| 418 | Bass Through Changes #2 | B6 | all | two attacks in each of three regions with inversion or chromatic link, all twelve keys | all twelve keys | Away from the first keys: retain two changes below the melody |
| 419 | Chromatic ii-V #2 | H4/3 | all | two ii-V pairs, bass with third and seventh, moving by ±1 ±3 or ±4 with independent substitute basses, all twelve keys | all twelve keys | Away from the first keys: track descending and ascending chains |
| 420 | Longer Key Changes #2 | M10 | all | 3+4+3 across two changes to any other key, one prepared and one direct, all twelve keys | all twelve keys | Away from the first keys: hear the second move without an exact sequence |
| 421 | Three Keys #2 | H4/3 | all | one chord, two chords, one chord in three different keys, borrowed roots in the middle, each as maj7, 7 or 6, all twelve keys | all twelve keys | Away from the first keys: recover fast key changes through inner motion |
| 422 | Modulating Phrases #2 | M12 | all | 4+4+4 across two changes to any other key, one prepared and one direct, two chromatic notes or their diatonic neighbors and one wide leap, all twelve keys | all twelve keys | Away from the first keys: hear chromatic line and moving center together |
| 423 | Walking Modulations #2 | W3/3 | all | one chord with two low notes in each of three keys, one of them V7 or its substitute, all twelve keys | all twelve keys | Away from the first keys: carry moving bass through two shifts |
| 424 | Melody Review #22 | M12/M6 | all | Twelve Notes / Keys a Third Apart / Relative Keys, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 425 | Chord Review #29 | H1/4/H3/4/H2/4 | all | Ninths / Passing Chords / Added Notes, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 426 | Combined Dictation #2 | M6+H3/3 | all | two notes and one shell in each of three regions, opening on I, IV or VI, with a chord from the parallel key and a possible return to the opening key, all twelve keys | all twelve keys | Away from the first keys: track both changes even when the last one returns home |
| 427 | Song Melody #15 | M9/M10/M12 | its keys | a new song in twelve linked phrases: Two Key Changes, Longer Key Changes, Modulating Phrases, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |
| 428 | Song Dictation #3 | H4/3/W3/3/M6+H3/3 | its keys | a new song in twelve linked phrases: Chromatic ii-V, Three Keys, Walking Modulations and Combined Dictation, in turn | the material of this stage in a piece, heard once | Use it where it belongs, in a piece |

### 16. Songs at first hearing

| No. | Title | Part | Keys | Material | New | Why |
| --- | --- | --- | --- | --- | --- | --- |
| 429 | Key Review #7 | K1 | all | Distant Keys / Changing Tonics, 6 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 430 | J-pop Melody #1 | M10 | its keys | a new song, verse, build and chorus, direct key changes, borrowed chords | one hearing | The goal itself |
| 431 | Bass Review #9 | B6 | all | Changing Bass / Bass Through Changes, 6 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 432 | Jazz Chords #1 | H4/3 | its keys | a new song, A A B A, moving ii-V, substitutes | one hearing | The goal itself |
| 433 | Melody Review #23 | M8/M6 | all | Eight Notes / Guide Tones / Melody over Chords, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 434 | J-pop Dictation #1 | M8+H2/4 | its keys | a new song, verse, build and chorus, direct key changes, borrowed chords | one hearing | The goal itself |
| 435 | Chord Review #30 | H4/3 | all | Modulating Chords / Consecutive ii-V / Chromatic ii-V / Three Keys, 3 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 436 | Jazz Melody #1 | M12 | its keys | a new song, A A B A, moving ii-V, substitutes | one hearing | The goal itself |
| 437 | Chord Review #31 | H2/4/H3/4 | all | Altered Dominants / Altered Ninths / Tritone Substitution, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 438 | J-pop Bass #1 | B8 | its keys | a new song, verse, build and chorus, direct key changes, borrowed chords | one hearing | The goal itself |
| 439 | Melody Review #24 | M8/M12 | all | Tonicization / Modulating Phrases, 6 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 440 | Jazz Moving Bass #1 | M6+W2/4 | its keys | a new song, A A B A, moving ii-V, substitutes | one hearing | The goal itself |
| 441 | Key Review #8 | K1 | major | Chorus Key Change / Direct Modulation, 6 of each | mixed, one hearing | Tell them apart without being told which comes |
| 442 | J-pop Melody #2 | M10 | minor | a new minor song, verse, build and chorus, direct key changes, borrowed chords | minor home, one hearing | Follow the raised leading tone into a minor tonic |
| 443 | Dictation Review #11 | M6+H2/4/M6+H3/3 | all | Modulation / Combined Dictation, 6 of each | mixed, a second tune competes, one more hearing | Tell them apart without being told which comes |
| 444 | Jazz Voicings #1 | H2/5 | its keys | a new song, A A B A, moving ii-V, substitutes | one hearing | The goal itself |
| 445 | Melody Review #25 | M6/M8 | all | Chorus Melody / Modulating Melody / ii-V Melodies, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 446 | J-pop Key Changes #1 | M6+H3/3 | its keys | a new song, verse, build and chorus, direct key changes, borrowed chords | one hearing | The goal itself |
| 447 | Chord Review #32 | H3/4/H4/3 | all | Chorus Chords / Dominant Preparation / Relative Cadences, 4 of each | mixed, one hearing | Tell them apart without being told which comes |
| 448 | Jazz Melody #2 | M12 | minor | a new minor song, A A B A, moving ii-V, substitutes | minor home, one hearing | Follow the raised leading tone into a minor tonic |
| 449 | J-pop Chords #1 | H3/4 | its keys | a new song, verse, build and chorus, direct key changes, borrowed chords | one hearing | The goal itself |
| 450 | Jazz Chord Colors #1 | M4+H3/4 | its keys | a new song, A A B A, moving ii-V, substitutes | one hearing | The goal itself |
| 451 | Jazz Melody #3 | M10 | its keys | a new song, A A B A, one key change after another, borrowed chords, notes outside the key in every phrase | changes without mercy | The goal itself |
| 452 | J-pop Chords #2 | H4/3 | its keys | a new song, verse, build and chorus, one key change after another, borrowed chords, notes outside the key in every phrase | changes without mercy | The goal itself |
| 453 | Jazz Dictation #1 | M8+H2/4 | its keys | a new song, A A B A, one key change after another, borrowed chords, notes outside the key in every phrase | changes without mercy | The goal itself |
| 454 | Bass Review #10 | B8/B6 | all | Bass Counterpoint / Chromatic Lines / Walking Bass, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 455 | J-pop Melody #3 | M12 | its keys | a new song, verse, build and chorus, one key change after another, borrowed chords, notes outside the key in every phrase | changes without mercy | The goal itself |
| 456 | Jazz Bass #1 | B8 | its keys | a new song, A A B A, one key change after another, borrowed chords, notes outside the key in every phrase | changes without mercy | The goal itself |
| 457 | J-pop Moving Bass #1 | M6+W2/4 | its keys | a new song, verse, build and chorus, one key change after another, borrowed chords, notes outside the key in every phrase | changes without mercy | The goal itself |
| 458 | Jazz Melody #4 | M10 | minor | a new minor song, A A B A, one key change after another, borrowed chords, notes outside the key in every phrase | successive changes in minor | Keep the minor center through successive modulations |
| 459 | J-pop Voicings #1 | H2/5 | its keys | a new song, verse, build and chorus, one key change after another, borrowed chords, notes outside the key in every phrase | changes without mercy | The goal itself |
| 460 | Jazz Key Changes #1 | M6+H3/3 | its keys | a new song, A A B A, one key change after another, borrowed chords, notes outside the key in every phrase | changes without mercy | The goal itself |
| 461 | J-pop Melody #4 | M12 | minor | a new minor song, verse, build and chorus, one key change after another, borrowed chords, notes outside the key in every phrase | successive changes in minor | Keep the minor center through successive modulations |
| 462 | Dictation Review #12 | M6+H2/4/M8+H2/4 | all | Melody and Harmony #1–2 / Melody and Harmony #3–4, 6 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 463 | Jazz Chords #2 | H3/4 | its keys | a new song, A A B A, one key change after another, borrowed chords, notes outside the key in every phrase | changes without mercy | The goal itself |
| 464 | Melody Review #26 | M8/M10 | all | Altered Scale / Melodic Extensions / Wide-Range Melody, 4 of each | mixed, one hearing, quicker music | Tell them apart without being told which comes |
| 465 | J-pop Chord Colors #1 | M4+H3/4 | its keys | a new song, verse, build and chorus, one key change after another, borrowed chords, notes outside the key in every phrase | changes without mercy | The goal itself |
