# Five Sigils

A fanfare for the boot of Curse of the Azure Bonds, for the Tandy 1000's
sound chip: about 39 seconds, in D minor. It is this project's own piece, written from nothing for this purpose:
no melody, harmony or rhythm in it is taken from any game or from any
other music. The one thing it shares with the first fanfare is its
tonic, on purpose: that piece is in D major, this is the same D gone
dark.

| file | what it is |
| --- | --- |
| `compose.py` | the source: the three voices and the drums as text, and the instrument that turns them into writes. `python3 compose.py` rewrites the two files below; `--check` prints the tuning table and every sonority |
| `score-tandy.txt` | the score, `TICK BYTE` lines and an `end` line, the format `scripts/fanfare-score.py` reads. 2,083 writes |
| `listing.txt` | every note by bar: beat, second, period, frequency, level |
| `fanfare.wav` | not committed; the score through the emulator's own chip (`por_fanfare/psg_play.cpp` built against `core/src/machine/psg.cpp`, unchanged), mono 48 kHz |

## The motif

Five notes, one for each sigil: three rising through the minor triad, a
reach up to the flat sixth, and the semitone that pulls it back down.

    A . D  F | Bb ---- A ----
    (dotted pickup)  (leans, then gives)

The rise is the call; the Bb that cannot hold and falls to A is the
bond. Everything else is made of its two halves: the dotted three-note
pickup, turned upside down for the answers, and the falling semitone,
which is the first pitched thing heard and the last.

## Form

| bars | seconds | tempo | what happens |
| --- | --- | --- | --- |
| I1-I2, the sigils | 0 - 5.7 | 84 | A sub-bass D swelling out of nothing, a faint high Bb-A. The horn states the motif low and quiet; its last note becomes the first note of the lead's echo an octave up |
| R1-R2, the rise | 5.7 - 10.5 | 84 to 112 | The bass enters on the dominant, pulsing, then galloping. The echo's Bb lands on it as a flat ninth. The horn gives the motif on the dominant, where its triad is augmented (E A C# \| F-E). The bass drops out and the lead takes the pickup alone over a drum roll |
| C1-C4, the call | 10.5 - 19.1 | 112 | The motif at full voice in D minor over a galloping bass, an answer, then the same two bars a third higher in F major, the proud one, up to D6. Its answer falls on Eb, the flattened second: the shadow across the major |
| C5-C6 | 19.1 - 23.3 | 112 | The pickup broken up and passed between lead and horn, one beat apart, over a bass climbing G, G#, A; high D over the six-four, a turn on the leading note, a roll |
| C7-C8 | 23.3 - 27.7 | 112, broadening | The cadence is refused: Bb in the bass under the expected D. The lead starts the motif again and the horn enters two beats behind with the dominant form, so the two Bb-A and F-E sighs overlap over the bass's own Bb-A |
| K1-K3, the coda | 27.7 - 39.0 | 92 to 56 | D major, at last, for two beats. The horn's motif brings the F natural back under the held D6; the motif again, quieter; the lead's last echo, back in the register the piece began in, over the sub-bass. Bb falls to A onto a bare fifth, D and A, no third. The tones fade and the hum is left for a beat on its own |

So it resolves: the last cadence is real and the last interval is a
perfect fifth. But the major third lasts little more than a second, and
what answers the question of major or minor at the end is nothing.

## The voices

- **Lead** (voice 0): the call. A quick three-step attack, a step of
  settling on held notes, vibrato on the long ones after a quarter of a
  second (a period step either side; near the top, where a step is 18
  cents, one brief dip a cycle). Slurs are real: Bb to A moves the
  period without a new attack.
- **Horn** (voice 1): a softer attack, no vibrato. It states the motif
  first, answers the lead's long notes with the pickup turned downward
  (which the lead then takes up a bar later), moves against the lead's
  pickups in contrary motion, trades the pickup with it in C5, and
  carries the second entry of the stretto in C8.
- **Bass** (voice 2): struck, not blown: full at once and falling. A
  gallop (an eighth and two sixteenths) on the first beats of a bar and
  a walking line on the last ones that steps into the next root. Its
  line across the call is D C F Eb, then G G# A up to the six-four, then
  Bb-A, the motif's semitone at a bar a note.
- **Noise**: drums at the joins and nowhere else. A crash on the three
  arrivals and the refused cadence, single low strokes where the harmony
  turns, three rolls (into the call, into the refused cadence, into the
  real one), three taps into the F major, soft taps under the bass's
  first pulses. No kit pattern.
- **The sub-bass** is the noise voice too. Set to "periodic, at voice 2's
  rate", the chip's shift register is a thin pulse a fifteenth of voice
  2's pitch, so a period of 102 on a silent voice 2 gives 73.1 Hz: a D2,
  over an octave under the lowest note a tone voice can reach (A2). The
  intro and the last bars are two tone voices over it, which is why the
  bass is silent there.

Dynamics are written, not incidental: the drone's swell, the lead's
swell on A before the pickup, each echo three steps (6 dB) under its
statement, a step down and a rebuild at C5, the long fade of the coda.
Loud bars sit at attenuation 0-4, the quiet ones at 5-14.

## Tuning

A tone of period N sounds at 3,579,545 / (32 N) Hz, and N is a whole
number, so at the top of the range one step is a fifth of a semitone.
Rather than round equal temperament onto that grid, the piece hangs its
scale from D3 = 768 (2^8 x 3) and uses just ratios, so its main chords
are whole-number periods, exactly in tune with themselves at every
octave:

    D minor  768 : 640 : 512     G minor  576 : 480 : 384
    Bb major 960 : 768 : 640     Eb major 720 : 576 : 480

The cost is a piece 14 cents under A = 440 (D3 is 145.65 Hz), with
nothing beside it to show that. Of the 32 pitches used, 19 are exact;
the rest are rounded by at most 6.8 cents, and the ones rounded furthest
(G#, C#, the F# of the last chord) are rounded sharp, the way they lean.
C has two spellings a comma apart, 108 under G and 107 over F, as it
must. `compose.py --check` prints the table. No two voices ever share a
period, so no unison can cancel.

The drone's 73.1 Hz is 7 cents over the piece's D2, the nearest the
divide-by-fifteen allows. Against the tones it is a slow beat, about one
a second, which suits it.

## Against the first fanfare

| | the first fanfare | this one |
| --- | --- | --- |
| length | 31.5 s | 39.4 s |
| key | D major, with B minor | D minor; F major at its height; one bar of Eb; two beats of D major |
| tempo | 120 throughout | 84, quickening to 112, broadening to 56 |
| texture | a melody, a sixteenth-note arpeggio of the bar's chord, a bass bouncing in octaves | three lines: the horn imitates, answers and moves against the lead, the bass walks |
| harmony | one chord a two-second bar, four chords | appoggiaturas on the strong beats, an augmented dominant, a flat ninth, a Neapolitan, a diminished seventh, a deceptive cadence |
| noise | a kick, hat and snare pattern from the fifth second on | strokes, rolls and crashes at the joins; the sub-bass |
| lowest note | A2 | D2, through the noise voice |
| dynamics | mostly one level a voice, each note its own decay | swells, echoes, a long fade |
| ending | a flourish up to a held major chord | a bare fifth over the hum |
| tuning | equal temperament rounded to periods: within 4 cents in the body, 10 to 12 at the very top | just ratios of one period: 19 of 32 pitches exact, the rest within 7 |
| writes | 5,950 | 2,083 |

The first piece is driven by its arpeggio, which is a fine engine and
the thing a square-wave chip does most easily. It is also why its three
voices are one chord. This one gives up that engine for lines, and gets
its drive from the bass's gallop, the dotted pickup and the quickening
into the call instead. Whether that trade pleases is for an ear to say;
it was checked by measurement, not by listening.

## Checked

- `scripts/fanfare-score.py score-tandy.txt` accepts the score as it is.
- Every one of the 207 notes was looked for in `fanfare.wav` at the
  second and the frequency the source gives it, and found. All but 19
  read within 2 cents; the 19 are the shortest low notes, 18 of them
  the bass's sixteenths, too few cycles long to measure closer.
- The sound stops at 38.9 s; the `end` line is at 39.4 s.
- Peak 0.41 of full scale, the first fanfare's 0.375.

## The end of the score

The score ends with the eleven writes the fanfare seam hands the chip
back with (periods and noise control zero, every voice silent, the noise
attenuation named last), at beat 62, then 0.38 s to the `end` line as
the first score has. The first score does not carry those eleven itself,
the seam makes them; here they are in the score as well, so the list
leaves the chip as it found it whatever plays it. Played through a seam
that also hands back, they are written twice, which changes nothing.
Drop the last eleven lines before `end` for a score that stops where the
first one does.
