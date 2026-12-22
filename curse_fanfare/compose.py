#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-only
"""The Curse fanfare, "Five Sigils": the piece's source, and what turns it
into a list of writes to the Tandy 1000's sound chip.

    python3 compose.py            # writes score-tandy.txt and listing.txt here
    python3 compose.py --check    # also prints the tuning and harmony checks

The piece is this project's own, written for it. Nothing in it comes from
any game or from any other piece of music.

The music is the three strings LEAD, HORN and BASS and the list DRUMS
below; everything under them is the instrument that plays it.  Edit the
strings and run this again.

Notation, one voice a string, bars closed by `|` (checked: a bar that
does not add up is an error, not a surprise):

    A4:.75      a note and its length in beats
    r:2         a rest
    A4:1~       slurred into the next note: no new attack, the pitch moves
    A4:2v       with vibrato once it has rung a moment
    @3          the level from here on, the chip's own attenuation number:
                0 is full, each step is 2 dB down, 14 is the quietest
    @9>4        the next note swells (or fades) from 9 to 4 over its length
    C6*         the starred spelling of a pitch (TUNING below says why)
"""

import math
import os
import sys

PIT_HZ = 1193182                 # the PIT's input, the score's unit of time
CHIP_HZ = 3579545                # the chip's clock, three times it
HERE = os.path.dirname(os.path.abspath(__file__))

# --------------------------------------------------------------------------
# Tuning.
#
# A tone of period N sounds at CHIP_HZ / (32 N), and N is a ten-bit whole
# number, so pitch is quantised, coarsely at the top: around D6 one step of
# N is 18 cents.  Rounding equal temperament onto that grid leaves every
# interval a few cents out, each in its own direction.  This piece instead
# hangs the whole scale from one period, D3 = 768 = 2^8 * 3, and uses just
# ratios of it, so that the chords it leans on are whole-number periods and
# exactly in tune with each other:
#
#     D minor    D : F : A      = 768 : 640 : 512     (10 : 12 : 15)
#     G minor    G : Bb : D     = 576 : 480 : 384
#     Bb major   Bb : D : F     = 960 : 768 : 640
#     Eb major   Eb : G : Bb    = 720 : 576 : 480
#     every octave of each is an exact halving
#
# The price is that the piece stands 14 cents under A = 440 (D3 is
# 145.65 Hz), which nothing else is sounding to show.  The notes that are
# not whole numbers on this ladder are rounded and listed by --check; the
# worst one the piece uses is 7 cents.
#
# C is the one pitch with two spellings, a comma apart, as it has in any
# just scale: plain C (16/9 of D) is a pure fifth under G, for the C major
# bar; C* (9/5 of D) is a pure fifth over F, for the F major bar.
# G# and C# are leading notes and are rounded sharp, towards where they are
# going.  B is a pure fifth over E (27/16 of D), which is how the piece
# meets it: in the diminished chord and the E chord that lean on A.
TUNING = {
    "A2": 1023, "Bb2": 960, "B2": 912,
    "C3": 864, "C#3": 819, "D3": 768, "Eb3": 720, "E3": 683, "F3": 640,
    "F#3": 614, "G3": 576, "G#3": 544, "A3": 512, "Bb3": 480, "B3": 456,
    "C4": 432, "C#4": 410, "D4": 384, "Eb4": 360, "E4": 341, "F4": 320,
    "F#4": 307, "G4": 288, "G#4": 272, "A4": 256, "Bb4": 240, "B4": 228,
    "C5": 216, "C#5": 205, "D5": 192, "Eb5": 180, "E5": 171, "F5": 160,
    "F#5": 153, "G5": 144, "G#5": 136, "A5": 128, "Bb5": 120, "B5": 114,
    "C6": 108, "C#6": 102, "D6": 96,
    "C5*": 213, "C6*": 107,
}

# The just ratio each pitch class stands for, above D, for --check.
JUST = {
    "D": 1 / 1, "Eb": 16 / 15, "E": 9 / 8, "F": 6 / 5, "F#": 5 / 4,
    "G": 4 / 3, "G#": 45 / 32, "A": 3 / 2, "Bb": 8 / 5, "B": 27 / 16,
    "C": 16 / 9, "C*": 9 / 5, "C#": 15 / 8,
}

# The sub-bass drone is not a tone voice.  With the noise voice set to
# "periodic, at tone voice 2's rate" the chip's shift register goes round
# once every fifteen shifts, a thin pulse a fifteenth of voice 2's pitch:
# almost four octaves under it, and so an octave and more under the lowest
# note a tone voice can play (A2).  Voice 2 itself stays silent and only
# lends its period.  102 gives 73.1 Hz, a D2 seven cents over this piece's
# D, which against the D3 above it is a beat every two seconds.
DRONE_PERIOD = 102

# --------------------------------------------------------------------------
# Tempo, in beats a minute at a beat, straight lines between.
TEMPO = [
    (0, 84),      # the sigils: slow
    (8, 84),
    (14, 112),    # the rise gathers speed for six beats
    (46, 112),    # the call
    (48, 92),     # broadening into the last cadence
    (52, 86),
    (56, 74),     # the coda winds down
    (62, 56),
]

BARS = [  # name, beats
    ("I1", 4), ("I2", 4), ("R1", 4), ("R2", 4),
    ("C1", 4), ("C2", 4), ("C3", 4), ("C4", 4),
    ("C5", 4), ("C6", 4), ("C7", 4), ("C8", 4),
    ("K1", 4), ("K2", 4), ("K3", 6),
]


def g(p):
    """The bass's gallop: an eighth and two sixteenths on one note."""
    return f"{p}:.5 {p}:.25 {p}:.25"


# --------------------------------------------------------------------------
# The music.
#
# The motif is five notes, one for each sigil: three rising through the
# minor triad, a reach up to the flat sixth, and the semitone that pulls it
# back down.   A . D F | Bb -- A --
#
# Bars: I the sigils, R the rise, C the call, K the coda.
LEAD = f"""
    r:.75 @9 Bb5:1.25~ @9>12 A5:1 r:1           |
    r:2.75 @8 D5:.25 F5:1                       |
    @7 Bb5:1.5~ @7>10 A5:1.5 r:1                |
    @10>4 A4:2 @2 A4:.75 D5:.25 @1 F5:1         |
    @1 Bb5:1.5~ A5:2.5v                         |
    G5:.75 F5:.25 E5:1 C5:.75 F5:.25 @0 A5:1    |
    @0 D6:1.5~ C6*:2.5v                         |
    Bb5:.75 A5:.25 @0>3 G5:3v                   |
    @2 D5:.75 G5:.25 Bb5:1 @1 F5:.75 G#5:.25 B5:1 |
    @0 D6:2v C#6:1.5v B5:.25 C#6:.25            |
    D6:2 @1 A4:.75 D5:.25 @0 F5:1               |
    Bb5:1.5~ A5:1.5 C#6:1                       |
    @0>10 D6:4v                                 |
    r:2 @8 A3:.75 D4:.25 F4:1                   |
    @7 Bb4:1.5~ @8>14 A4:3.25 r:1.25            |
"""

HORN = f"""
    r:2 @5 A3:.75 D4:.25 F4:1                   |
    Bb4:1.5~ @5>9 A4:2.5                        |
    r:2 @4 E4:.75 A4:.25 C#5:1                  |
    @3 F5:1.5~ E5:.5 r:2                        |
    @4 F5:2 F5:.75 E5:.25 D5:1                  |
    C5:.5 D5:.5 C5:1 A4:.5 G4:.5 F4:.5 G4:.5    |
    @3 A5:2 A5:.75 G5:.25 F5:1                  |
    Eb5:.5 F5:.5 Eb5:1 Eb5:.75 D5:.25 C5:1      |
    @3 Bb4:1 G4:.75 Bb4:.25 B4:1 D5:.75 E5:.25  |
    @2 F5:1 G5:.5 F5:.5 E5:1 G5:1               |
    @2 F5:2 F4:1 G4:1                           |
    @1 E4:.75 A4:.25 C#5:1 F5:1.5~ E5:.5        |
    @2>4 F#5:2 @5 A4:.75 D5:.25 F5:1            |
    @5 Bb5:1.5~ @6>11 A5:2.5                    |
    r:1.5 @8>14 D4:3.25 r:1.25                  |
"""

BASS = f"""
    r:4                                         |
    r:4                                         |
    @7 A2:1 A2:1 @6 A2:1 A2:1                   |
    @5 {g('A2')} @4 {g('A2')} r:2               |
    @3 {g('D3')} {g('D3')} D3:.5 F3:.5 E3:.5 D3:.5 |
    {g('C3')} {g('G3')} {g('C3')} C3:.5 D3:.25 E3:.25 |
    {g('F3')} {g('F3')} F3:.5 A3:.5 G3:.5 F3:.5 |
    {g('Eb3')} {g('Eb3')} {g('Eb3')} Eb3:.5 F3:.5 |
    @4 {g('G3')} {g('G3')} @3 {g('G#3')} {g('G#3')} |
    @2 {g('A3')} {g('A3')} {g('A2')} {g('A2')}  |
    @1 {g('Bb2')} {g('Bb2')} {g('Bb2')} {g('Bb2')} |
    @2 {g('A2')} {g('A2')} A2:.5 A2:.5 A2:.5 A2:.25 A2:.25 |
    @2 D3:2 @5 D3:2                             |
    @7 D3:2 @10 D3:2                            |
    r:6                                         |
"""

# The noise voice: (beat, what, level).  A "timp" is a low thud that dies
# away, a "tap" a short one, a "crash" a thud with a tail of hiss (a "great
# crash" has a longer one), and a
# "roll" (beat, "roll", from-level, to-beat, to-level) is taps on every
# thirty-second note, swelling.  The drone is (beat, "drone", [(beat,
# level), ...]): the sub-bass above, its level drawn in straight lines.
DRUMS = [
    (0.6, "drone", [(0.6, 13), (3.0, 5), (6.75, 5), (7.9, 15)]),
    (8, "tap", 9), (9, "tap", 9), (10, "tap", 8), (11, "tap", 8),
    (12, "tap", 7), (13, "tap", 6),
    (14, "roll", 11, 16, 2),
    (16, "crash", 0),
    (23, "tap", 5), (23.5, "tap", 4), (23.75, "tap", 3),
    (24, "crash", 0),
    (28, "timp", 2),
    (32, "timp", 3), (34, "timp", 3),
    (36, "timp", 2),
    (38, "roll", 10, 40, 1),
    (40, "great crash", 0),
    (44, "timp", 1),
    (46, "roll", 9, 48, 0),
    (48, "great crash", 0),
    (52, "timp", 8),
    (56, "drone", [(56.0, 13), (57.5, 6), (60.5, 7), (61.85, 15)]),
]

# --------------------------------------------------------------------------
# Time.

_STEP = 1 / 960
_table = None


def bpm_at(beat):
    for (b0, t0), (b1, t1) in zip(TEMPO, TEMPO[1:]):
        if b0 <= beat <= b1:
            return t0 if b1 == b0 else t0 + (t1 - t0) * (beat - b0) / (b1 - b0)
    return TEMPO[-1][1]


def seconds(beat):
    """Seconds from the piece's start to a beat: the tempo line, summed."""
    global _table
    if _table is None:
        total = TEMPO[-1][0]
        _table = [0.0]
        for i in range(int(round(total / _STEP)) + 1):
            mid = (i + 0.5) * _STEP
            _table.append(_table[-1] + 60.0 / bpm_at(mid) * _STEP)
    x = beat / _STEP
    i = int(math.floor(x))
    i = max(0, min(i, len(_table) - 2))
    return _table[i] + (_table[i + 1] - _table[i]) * (x - i)


def tick(sec):
    return int(round(sec * PIT_HZ))


# --------------------------------------------------------------------------
# Reading a voice.

class Note:
    __slots__ = ("pitch", "start", "length", "level", "to_level", "slur",
                 "vibrato", "slurred_into")

    def __init__(self, pitch, start, length, level, to_level, slur, vibrato):
        self.pitch = pitch
        self.start = start
        self.length = length
        self.level = level
        self.to_level = to_level
        self.slur = slur
        self.vibrato = vibrato
        self.slurred_into = False


def read_voice(name, text):
    notes = []
    beat = 0.0
    level = 5
    ramp = None
    bar = 0
    bar_start = 0.0
    for token in text.split():
        if token == "|":
            want = BARS[bar][1]
            if abs(beat - bar_start - want) > 1e-9:
                sys.exit(f"{name}: bar {BARS[bar][0]} is {beat - bar_start} "
                         f"beats, not {want}")
            bar += 1
            bar_start = beat
            continue
        if token.startswith("@"):
            if ">" in token:
                a, b = token[1:].split(">")
                ramp = (int(a), int(b))
            else:
                level = int(token[1:])
            continue
        head, tail = token.split(":")
        slur = tail.endswith("~")
        tail = tail.rstrip("~")
        vib = tail.endswith("v")
        tail = tail.rstrip("v")
        length = float(tail)
        if head != "r":
            if head not in TUNING:
                sys.exit(f"{name}: no pitch {head}")
            if ramp:
                notes.append(Note(head, beat, length, ramp[0], ramp[1], slur,
                                  vib))
                level = ramp[1]
                ramp = None
            else:
                notes.append(Note(head, beat, length, level, None, slur, vib))
        beat += length
    if bar != len(BARS):
        sys.exit(f"{name}: {bar} bars, not {len(BARS)}")
    for a, b in zip(notes, notes[1:]):
        if a.slur:
            if abs(a.start + a.length - b.start) > 1e-9:
                sys.exit(f"{name}: a slur into a rest at beat {a.start}")
            b.slurred_into = True
    return notes


# --------------------------------------------------------------------------
# The instruments: what a note is as writes.
#
# A level is the chip's attenuation, so "louder" is a smaller number.

def clamp(a):
    return max(0, min(14, int(a)))


class Writer:
    def __init__(self):
        self.events = []
        self.seq = 0

    def put(self, sec, byte):
        self.events.append((tick(sec), self.seq, byte))
        self.seq += 1

    def period(self, sec, voice, n):
        self.put(sec, 0x80 | (voice << 5) | (n & 0x0F))
        self.put(sec, (n >> 4) & 0x3F)

    def level(self, sec, voice, a):
        self.put(sec, 0x90 | (voice << 5) | (a & 0x0F))

    def noise(self, sec, control):
        self.put(sec, 0xE0 | (control & 0x07))


# How each tone voice speaks.  attack: (seconds, steps quieter than the
# note's level) until it is at its level.  settle: after this long a held
# note drops a step, as a blown note does.  fall: the bass is struck, not
# blown, and keeps falling: a step every `fall` seconds for `fall_steps`,
# then every `tail` seconds.  gap: the silence that separates a note from
# the next, at most a quarter of the note.
VOICES = {
    0: dict(attack=[(0.000, 2), (0.008, 1), (0.016, 0)], settle=0.36,
            gap=0.034),
    1: dict(attack=[(0.000, 3), (0.010, 2), (0.020, 1), (0.030, 0)],
            settle=None, gap=0.030),
    2: dict(attack=[(0.000, 0)], settle=None, gap=0.034, fall=0.072,
            fall_steps=3, tail=0.20),
}

VIBRATO_AFTER = 0.28     # seconds a note rings before it starts
VIBRATO_CYCLE = 0.165    # about six a second


def play_tone(w, voice, notes):
    how = VOICES[voice]
    for note in notes:
        n = TUNING[note.pitch]
        t0 = seconds(note.start)
        t1 = seconds(note.start + note.length)
        gap = 0.0 if note.slur else min(how["gap"], 0.25 * (t1 - t0))
        off = t1 - gap
        w.period(t0, voice, n)

        # The level through the note, as (seconds, attenuation) steps.
        steps = []
        if note.to_level is not None:
            a, b = note.level, note.to_level
            count = abs(b - a)
            steps.append((t0, clamp(a)))
            for i in range(1, count + 1):
                at = t0 + (off - t0) * i / (count + 1)
                steps.append((at, clamp(a + (i if b > a else -i))))
            last = clamp(b)
        else:
            a = note.level
            if note.slurred_into:
                steps.append((t0, clamp(a)))
            else:
                for at, down in how["attack"]:
                    if t0 + at < off:
                        steps.append((t0 + at, clamp(a + down)))
            last = clamp(a)
            if how["settle"] and off - t0 > how["settle"] + 0.08:
                steps.append((t0 + how["settle"], clamp(a + 1)))
                last = clamp(a + 1)
            if "fall" in how:
                at = t0
                for i in range(1, 8):
                    at += how["fall"] if i <= how["fall_steps"] else how["tail"]
                    if at >= off - 0.01:
                        break
                    steps.append((at, clamp(a + i)))
                    last = clamp(a + i)
        for at, a in steps:
            w.level(at, voice, a)
        if not note.slur:
            if "fall" not in how and off - t0 > 0.09:
                w.level(off - 0.012, voice, clamp(last + 2))
            w.level(off, voice, 15)

        # Vibrato: the period a step either side, or at the top of the
        # range, where a step is nearly a fifth of a semitone, one brief
        # dip a cycle.
        if note.vibrato:
            at = t0 + VIBRATO_AFTER
            q = VIBRATO_CYCLE / 4
            while at + VIBRATO_CYCLE < off - 0.02:
                if n >= 110:
                    w.period(at, voice, n + 1)
                    w.period(at + q, voice, n)
                    w.period(at + 2 * q, voice, n - 1)
                    w.period(at + 3 * q, voice, n)
                else:
                    w.period(at, voice, n + 1)
                    w.period(at + 0.030, voice, n)
                at += VIBRATO_CYCLE


WHITE_LOW, WHITE_MID, WHITE_HIGH = 6, 5, 4   # noise controls: white, by rate
PERIODIC_FROM_VOICE_2 = 3


def play_drums(w):
    for event in DRUMS:
        beat, what = event[0], event[1]
        t = seconds(beat)
        if what == "timp":
            level = event[2]
            w.noise(t, WHITE_LOW)
            w.level(t, 3, level)
            at = t + 0.030
            for a in range(level + 1, 16):
                w.level(at, 3, a)
                at += 0.020
        elif what == "tap":
            level = event[2]
            w.noise(t, WHITE_LOW)
            w.level(t, 3, level)
            at = t + 0.012
            for a in range(level + 1, 16):
                w.level(at, 3, a)
                at += 0.008
        elif what in ("crash", "great crash"):
            level = event[2]
            tail, pace = (3, 0.060) if what == "great crash" else (5, 0.045)
            w.noise(t, WHITE_LOW)
            w.level(t, 3, level)
            w.level(t + 0.030, 3, clamp(level + 1))
            w.noise(t + 0.055, WHITE_MID)
            w.level(t + 0.055, 3, clamp(level + tail))
            at = t + 0.055
            for a in range(level + tail + 1, 16):
                at += pace
                w.level(at, 3, a)
        elif what == "roll":
            level, to_beat, to_level = event[2], event[3], event[4]
            count = int(round((to_beat - beat) * 8))
            for i in range(count):
                b = beat + i / 8
                ts = seconds(b)
                room = seconds(b + 1 / 8) - ts
                a0 = int(round(level + (to_level - level) * i / (count - 1)))
                w.noise(ts, WHITE_LOW)
                w.level(ts, 3, a0)
                at = ts + 0.014
                for a in range(a0 + 1, 16):
                    if at >= ts + room - 0.004:
                        break
                    w.level(at, 3, a)
                    at += 0.009
        elif what == "drone":
            points = event[2]
            # Voice 2 lends its period and stays silent.
            w.level(t, 2, 15)
            w.period(t, 2, DRONE_PERIOD)
            w.level(t, 3, 15)
            w.noise(t, PERIODIC_FROM_VOICE_2)
            for (b0, a0), (b1, a1) in zip(points, points[1:]):
                s0, s1 = seconds(b0), seconds(b1)
                count = abs(a1 - a0)
                if count == 0:
                    w.level(s0, 3, a0)
                    continue
                for i in range(count + 1):
                    a = a0 + (i if a1 > a0 else -i)
                    w.level(s0 + (s1 - s0) * i / count, 3, a)
        else:
            sys.exit(f"no drum {what}")


# What puts the chip back as the game's start-up leaves it, the fanfare
# seam's own eleven writes (docs/seams.md, "The fanfare"): every period and
# the noise control zero, every voice silent, the noise voice's attenuation
# named last.
HAND_BACK = [0x80, 0x00, 0xA0, 0x00, 0xC0, 0x00, 0xE0, 0x9F, 0xBF, 0xDF, 0xFF]
SILENCE = [0x9F, 0xBF, 0xDF, 0xFF]
TAIL_SECONDS = 0.38      # silence after the last write, as the first piece has


def build():
    voices = {0: read_voice("LEAD", LEAD), 1: read_voice("HORN", HORN),
              2: read_voice("BASS", BASS)}
    w = Writer()
    for voice, notes in voices.items():
        play_tone(w, voice, notes)
    play_drums(w)
    w.events.sort()

    # Drop the writes that change nothing: a level or a period the chip
    # already holds.  (A period written again does not restart the voice.)
    out = [(0, b) for b in SILENCE]
    period = [0, 0, 0]
    level = [15, 15, 15, 15]
    control = None
    i = 0
    events = w.events
    while i < len(events):
        at, _, byte = events[i]
        voice = (byte >> 5) & 3
        if byte & 0x10:                                  # an attenuation
            if level[voice] != byte & 0x0F:
                level[voice] = byte & 0x0F
                out.append((at, byte))
        elif voice == 3:                                 # the noise control
            if control != byte & 0x07:
                control = byte & 0x07
                out.append((at, byte))
        else:                                            # a period, two bytes
            high = events[i + 1][2]
            n = (byte & 0x0F) | ((high & 0x3F) << 4)
            if period[voice] != n:
                period[voice] = n
                out.append((at, byte))
                out.append((at, high))
            i += 1
        i += 1
    last = max(out[-1][0], tick(seconds(TEMPO[-1][0])))
    out += [(last, b) for b in HAND_BACK]
    end = last + tick(TAIL_SECONDS)
    return voices, out, end


# --------------------------------------------------------------------------
# What it writes.

def write_score(path, out, end):
    with open(path, "w", encoding="ascii", newline="\n") as f:
        for at, byte in out:
            f.write(f"{at} {byte}\n")
        f.write(f"end {end}\n")


def hz(n):
    return CHIP_HZ / (32 * n)


def write_listing(path, voices, out, end):
    names = {0: "lead", 1: "horn", 2: "bass"}
    rows = []
    for voice, notes in voices.items():
        for note in notes:
            rows.append((note.start, voice, note))
    for event in DRUMS:
        rows.append((event[0], 3, event))
    rows.sort(key=lambda r: (r[0], r[1]))
    bar_starts = []
    b = 0
    for name, length in BARS:
        bar_starts.append((b, name))
        b += length
    with open(path, "w", encoding="ascii", newline="\n") as f:
        f.write("Five Sigils: every note, by bar.\n")
        f.write(f"{len(out)} writes, {end / PIT_HZ:.2f} s to the end line.\n")
        f.write("beat = beats from the start; s = seconds; N = the chip's "
                "period;\nlevel = attenuation (0 full, 2 dB a step).\n")
        next_bar = 0
        for beat, voice, item in rows:
            while next_bar < len(bar_starts) and \
                    bar_starts[next_bar][0] <= beat + 1e-9:
                b0, name = bar_starts[next_bar]
                f.write(f"\n-- {name}  beat {b0:g}  {seconds(b0):6.3f} s  "
                        f"{bpm_at(b0):.0f} bpm\n")
                next_bar += 1
            if voice == 3:
                what = item[1]
                rest = " ".join(str(x) for x in item[2:])
                f.write(f"  {beat:6.2f} {seconds(beat):7.3f}  drum  {what} "
                        f"{rest}\n")
                continue
            note = item
            n = TUNING[note.pitch]
            level = (f"{note.level}>{note.to_level}"
                     if note.to_level is not None else f"{note.level}")
            marks = ("  slur" if note.slur else "") + \
                    ("  vibrato" if note.vibrato else "")
            f.write(f"  {beat:6.2f} {seconds(beat):7.3f}  {names[voice]}  "
                    f"{note.pitch:4s} {note.length:5.2f}  N={n:4d} "
                    f"{hz(n):7.2f} Hz  level {level}{marks}\n")


# --------------------------------------------------------------------------
# --check: the tuning, and every pair of notes that sound together.

def cents(ratio):
    return 1200 * math.log2(ratio)


def ideal_period(pitch):
    """The period a pitch would have if periods were not whole numbers."""
    star = pitch.endswith("*")
    name = pitch.rstrip("*")
    letter = name[:-1]
    octave = int(name[-1])
    # Octave numbers turn over at C, this ladder at D.
    if letter in ("C", "C#"):
        octave -= 1
    return 768 / JUST[letter + ("*" if star else "")] / 2 ** (octave - 3)


def check(voices):
    print("Tuning: each pitch used, its period, and how far the period's")
    print("pitch is from the just ratio it stands for (D3 = 768).")
    used = sorted({n.pitch for v in voices.values() for n in v},
                  key=lambda p: -TUNING[p])
    worst = 0.0
    for p in used:
        ideal = ideal_period(p)
        err = cents(ideal / TUNING[p])
        worst = max(worst, abs(err))
        print(f"  {p:4s} N={TUNING[p]:4d}  {hz(TUNING[p]):8.2f} Hz  "
              f"ideal N={ideal:8.2f}  {err:+5.1f} cents")
    print(f"  worst: {worst:.1f} cents")

    print()
    print("Unisons between voices (two squares on one period can cancel):")
    spans = []
    for voice, notes in voices.items():
        for note in notes:
            spans.append((note.start, note.start + note.length, voice, note))
    found = False
    for i, (s0, e0, v0, n0) in enumerate(spans):
        for s1, e1, v1, n1 in spans[i + 1:]:
            if v0 != v1 and s0 < e1 - 1e-9 and s1 < e0 - 1e-9 and \
                    TUNING[n0.pitch] == TUNING[n1.pitch]:
                found = True
                print(f"  beat {max(s0, s1):g}: {n0.pitch} in voices {v0} "
                      f"and {v1}")
    if not found:
        print("  none")

    print()
    print("Every sonority on a quarter-beat, bass upward:")
    b = 0.0
    total = sum(length for _, length in BARS)
    last = None
    while b < total:
        sounding = []
        for s, e, voice, note in spans:
            if s <= b + 1e-9 < e - 1e-9:
                sounding.append((TUNING[note.pitch], note.pitch))
        sounding.sort(reverse=True)
        line = " ".join(p for _, p in sounding)
        if line != last:
            print(f"  {b:6.2f}  {line}")
            last = line
        b += 0.25


def main():
    voices, out, end = build()
    write_score(os.path.join(HERE, "score-tandy.txt"), out, end)
    write_listing(os.path.join(HERE, "listing.txt"), voices, out, end)
    print(f"{len(out)} writes, last at {out[-1][0] / PIT_HZ:.3f} s, "
          f"end {end / PIT_HZ:.3f} s")
    if "--check" in sys.argv:
        check(voices)


if __name__ == "__main__":
    main()
