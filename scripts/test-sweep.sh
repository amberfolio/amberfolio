#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-only
#
# Self-test for scripts/sweep.py's session bookkeeping (M4-R2, #101):
# builds throwaway session libraries and asserts what the runner decides
# about each one *before* a machine is asked to run anything.
#
# Why this exists at all. A session whose disk cannot be committed has a
# third outcome beside pass and fail — skipped, because the disk this
# machine has is not the disk the recording was made over — and the
# decision on #101 is explicit that the third must never read as the
# first. That is a property of an output, and an output nobody asserts is
# an output that drifts. So every case here checks the words as well as
# the exit status: a run that verified nothing has to say so, in capitals,
# and exit non-zero.
#
# The green path — a target actually reproducing a recording — is not
# here, because it needs a built host and a disk. `python3 scripts/
# sweep.py` over the committed library is that check, and CI runs the
# same sessions through the suites on every push.
#
# The sessions built below are inventions: a made-up recording of a
# made-up program over a made-up disk. Nothing here is, or resembles, any
# game artefact.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
fail=0
python=${PYTHON:-python3}

# Every case runs sweep and keeps both halves of its answer: the exit
# status and what it said. A skip that exits zero and a skip that says
# nothing are each the bug this file exists to catch, and neither shows
# up in the other's assertion.
out=""
code=0
sweep() { # sweep <repo> [args...]
  local repo="$1"; shift
  code=0
  out=$("$python" "$repo/scripts/sweep.py" --targets sdl "$@" 2>&1) || code=$?
}

expect_code() { # expect_code <description> <wanted>
  if [ "$code" -eq "$2" ]; then
    echo "ok: $1"
  else
    echo "FAIL: $1 (wanted exit $2, got $code)"
    printf '%s\n' "$out" | sed 's/^/    /'
    fail=1
  fi
}

expect_says() { # expect_says <description> <text>
  if printf '%s' "$out" | grep -qF -- "$2"; then
    echo "ok: $1"
  else
    echo "FAIL: $1 (nothing said '$2')"
    printf '%s\n' "$out" | sed 's/^/    /'
    fail=1
  fi
}

expect_silent() { # expect_silent <description> <text>
  if printf '%s' "$out" | grep -qF -- "$2"; then
    echo "FAIL: $1 (it said '$2')"
    printf '%s\n' "$out" | sed 's/^/    /'
    fail=1
  else
    echo "ok: $1"
  fi
}

mkrepo() { # mkrepo <name> -> prints repo path
  local d="$tmp/$1"
  mkdir -p "$d/scripts" "$d/tests/sessions"
  cp "$here/sweep.py" "$d/scripts/"
  echo "$d"
}

# A recording of nothing, in the grammar sweep reads: the runner only
# looks for the program and the manifest, and never gets as far as
# running one in this file.
mkrec() { # mkrec <repo> <name>
  {
    echo "amberfolio-recording 1 state=3"
    echo "program MADEUP.EXE 00"
    echo "file MADEUP.EXE 4 00"
    echo "end 1 1"
  } > "$1/tests/sessions/$2.rec"
}

mkdisk() { # mkdisk <path>
  mkdir -p "$1/SAVE"
  printf 'made' > "$1/MADEUP.EXE"
  printf 'slot' > "$1/SAVE/SLOT.DAT"
}

# --- A recording nobody said anything about ----------------------------
#
# Not a skip. A `.rec` with no descriptor is a session that does not say
# which disk it wants, and the runner cannot tell "the maintainer's copy"
# from "a directory somebody forgot to commit" by looking. Guessing from
# whether a directory happens to exist is what would turn a missing
# commit into a quiet skip, which is the failure this whole shape is
# arranged against.
r=$(mkrepo orphan)
mkrec "$r" lonely
sweep "$r"
expect_code "a recording with no descriptor fails" 1
expect_says "and says what is missing" "no descriptor at"

# --- A descriptor that does not say which disk -------------------------
r=$(mkrepo nodisk)
mkrec "$r" quiet
echo "about a session that forgot the one line that matters" \
  > "$r/tests/sessions/quiet.session"
sweep "$r"
expect_code "a descriptor with no disk line fails" 1
expect_says "and says which line" "no disk line"

# --- Two pins that could disagree --------------------------------------
r=$(mkrepo doublepin)
mkrec "$r" both
mkdisk "$r/tests/sessions/both"
{
  echo "disk both"
  echo "file MADEUP.EXE 4 00"
} > "$r/tests/sessions/both.session"
sweep "$r"
expect_code "a committed disk with file lines fails" 1
expect_says "and says why one pin is enough" "pinned by git"

# --- The disk this machine does not have -------------------------------
#
# The case CI is in, and every second person's. It must not pass, it must
# not read as a pass, and it must name what it wanted.
r=$(mkrepo absent)
mkrec "$r" away
echo "disk external" > "$r/tests/sessions/away.session"
sweep "$r"
expect_code "an external session with no disk given does not pass" 1
expect_says "and is spelled as a skip" "SKIP"
expect_says "and says this disk is not that disk" "this disk is not that disk"
expect_says "and refuses to look like a pass" "NOTHING WAS VERIFIED"
expect_says "and names the session that was not checked" "NOT VERIFIED"

# --- A disk that is a different disk -----------------------------------
#
# Three ways for a directory to be the wrong one, and all three are
# skips rather than failures: a disk that is not the recorded one says
# nothing at all about the emulator, and reporting it as a divergence
# would be a finding about the machine that is really a finding about a
# directory.
r=$(mkrepo drifted)
mkrec "$r" leg
echo "disk external" > "$r/tests/sessions/leg.session"
mkdisk "$tmp/copy"
"$python" "$r/scripts/sweep.py" --pin leg --game-disk "$tmp/copy" >/dev/null
if grep -q '^file SAVE\\SLOT.DAT 4 ' "$r/tests/sessions/leg.session"; then
  echo "ok: --pin descends into the save directory"
else
  echo "FAIL: --pin did not pin the file in the save directory"
  fail=1
fi

printf 'later' > "$tmp/copy/SAVE/SLOT.DAT"
sweep "$r" --game-disk "$tmp/copy"
expect_code "a save one run further along does not pass" 1
expect_says "and is a skip, not a divergence" "this disk is not that disk"
expect_silent "and is not reported as a failure" "FAIL "

printf 'slot' > "$tmp/copy/SAVE/SLOT.DAT"
printf 'extra' > "$tmp/copy/EXTRA.DAT"
sweep "$r" --game-disk "$tmp/copy"
expect_code "a file the pin does not name does not pass" 1
expect_says "and says which one" "also holds EXTRA.DAT"

rm "$tmp/copy/EXTRA.DAT" "$tmp/copy/MADEUP.EXE"
sweep "$r" --game-disk "$tmp/copy"
expect_code "a file the pin names and the disk lacks does not pass" 1
expect_says "and says which one" "lacks MADEUP.EXE"

# --- And the pin accepting the disk it was taken from ------------------
#
# The one green thing this file can check without a build tree: the disk
# passes its comparison and the run gets as far as looking for a host.
# Asserted as the *absence* of the skip above, because a check that only
# ever says no is a check that would pass if it always said no.
printf 'made' > "$tmp/copy/MADEUP.EXE"
sweep "$r" --game-disk "$tmp/copy"
expect_silent "the disk it was pinned from is that disk" \
  "this disk is not that disk"
expect_says "and the run went looking for a host" "no desktop host"

# --- Which host it ran, when a tree holds more than one -----------------
#
# A multi-config build tree keeps a host per configuration side by side,
# and the sweep used to take whichever the glob yielded first — `Debug`.
# Build only `Release` and it then replayed a binary that could be days
# old, reporting a divergence that was about neither the machine nor the
# recording. Newest wins, and the summary names it, because a rule
# nobody can check is how the next stale binary gets in.
mkdir -p "$r/build/tree/hosts/sdl/Debug" "$r/build/tree/hosts/sdl/Release"
printf 'configured' > "$r/build/tree/CMakeCache.txt"   # what makes it a tree
printf 'stale' > "$r/build/tree/hosts/sdl/Debug/amberfolio"
printf 'fresh' > "$r/build/tree/hosts/sdl/Release/amberfolio"
chmod +x "$r/build/tree/hosts/sdl/Debug/amberfolio" \
         "$r/build/tree/hosts/sdl/Release/amberfolio"
touch -d "2001-01-01" "$r/build/tree/hosts/sdl/Debug/amberfolio"
sweep "$r" --game-disk "$tmp/copy" --build "$r/build/tree"
expect_says "the summary names the host it replayed with" "desktop host"
expect_says "and a host that will not start is a row, not a traceback" \
  "would not run"
# The separator is the platform's, so the assertion is on the part of the
# path that says which of the two it was and not on the whole of it.
expect_says "and it is the one that was built last" "Release"
expect_silent "and not the one beside it that was not" "Debug"

# --- A host the system ended (#654) ------------------------------------
#
# A host that dies leaves an exit status, and on Windows that status is a
# ten-digit number until somebody converts it by hand. The sweep says
# what it is, and says which kind it is: a status the program chose is a
# divergence to read about, one the system chose is a crash.
exit_in_words() { # exit_in_words <status>
  code=0
  out=$("$python" -c '
import sys
sys.path.insert(0, sys.argv[1])
import sweep
text, by_system = sweep.describe_exit(int(sys.argv[2]))
print(text, "| the system" if by_system else "| the program")
' "$here" "$1" 2>&1) || code=$?
}

exit_in_words 3221225477
expect_says "an access violation is called one" \
  "access violation (0xC0000005) | the system"
exit_in_words 3221230132
expect_says "a status with no name here is still the system's, as its number" \
  "status 0xC0001234 | the system"
exit_in_words -11
expect_says "a signal is named" "killed by SIGSEGV | the system"
exit_in_words 7
expect_says "and a status the program chose is its number" \
  "exit 7 | the program"

# And what such a run leaves behind. The host here is a script, so these
# cases run where a script is a program; on Windows a file is one by its
# format, and what stands in there is a real build's own crash
# (hosts/sdl/CMakeLists.txt, `sdl-host-says-what-ended-it`).
#
# Three hosts: one that dies having said something, one that verifies
# every time, and one that verifies once and dies the second time it is
# asked — the failure the evidence is for, because it is the one a rerun
# does not show again.
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*)
    echo "SKIP: what a dead host leaves is checked where a script can be a host"
    ;;
  *)
    r=$(mkrepo crashed)
    mkrec "$r" leg
    echo "disk external" > "$r/tests/sessions/leg.session"
    mkdisk "$tmp/fresh"
    "$python" "$r/scripts/sweep.py" --pin leg --game-disk "$tmp/fresh" >/dev/null
    mkdir -p "$r/build/tree/hosts/sdl"
    printf 'configured' > "$r/build/tree/CMakeCache.txt"
    host="$r/build/tree/hosts/sdl/amberfolio"

    cat > "$host" <<'HOST'
#!/bin/sh
echo "amberfolio: what it said before it went" >&2
kill -SEGV $$
HOST
    chmod +x "$host"
    sweep "$r" --game-disk "$tmp/fresh" --build "$r/build/tree"
    expect_code "a host that dies does not pass" 1
    expect_says "and is said to have crashed, with what ended it" \
      "the host crashed: killed by SIGSEGV"
    expect_says "and the row says where its output was kept" \
      "kept build/sweep-failures/leg.sdl."
    if grep -qF "what it said before it went" \
        "$r"/build/sweep-failures/leg.sdl.*.txt 2>/dev/null; then
      echo "ok: and what the host said is in that file"
    else
      echo "FAIL: the kept file does not hold what the host said"
      fail=1
    fi
    if grep -q "^ended    killed by SIGSEGV" \
        "$r"/build/sweep-failures/leg.sdl.*.txt 2>/dev/null; then
      echo "ok: beside how it ended"
    else
      echo "FAIL: the kept file does not say how the host ended"
      fail=1
    fi

    # Somewhere else when asked, and never over what is already there.
    sweep "$r" --game-disk "$tmp/fresh" --build "$r/build/tree" \
      --evidence "$tmp/kept"
    sweep "$r" --game-disk "$tmp/fresh" --build "$r/build/tree" \
      --evidence "$tmp/kept"
    kept=$(find "$tmp/kept" -name 'leg.sdl.*.txt' | wc -l)
    if [ "$kept" -eq 2 ]; then
      echo "ok: --evidence moves it, and a second failure keeps the first"
    else
      echo "FAIL: two failures left $kept file(s) under --evidence"
      fail=1
    fi

    cat > "$host" <<'HOST'
#!/bin/sh
echo "amberfolio: replay verified checkpoints=1 keys=0" >&2
HOST
    sweep "$r" --game-disk "$tmp/fresh" --build "$r/build/tree" --repeat 3
    expect_code "a host that verifies every time passes --repeat" 0
    expect_says "and the row says how many times" "keys=0, 3 times"

    cat > "$host" <<'HOST'
#!/bin/sh
beside=$(dirname "$0")
if [ -e "$beside/ran-once" ]; then kill -SEGV $$; fi
: > "$beside/ran-once"
echo "amberfolio: replay verified checkpoints=1 keys=0" >&2
HOST
    sweep "$r" --game-disk "$tmp/fresh" --build "$r/build/tree" --repeat 3
    expect_code "a host that dies the second time fails --repeat" 1
    expect_says "and the row says which run it was" "run 2 of 3: the host crashed"

    sweep "$r" --game-disk "$tmp/fresh" --build "$r/build/tree" \
      --repeat 2 --rehash
    expect_code "--repeat with --rehash is refused" 1
    expect_says "and says why" "rewrites a recording once"
    ;;
esac

# --- A pair that is supposed to differ ---------------------------------
#
# Two recordings of the same script one flag apart, and the assertion
# that the flag mattered. This is the check `docs/seams.md` asks for
# after a seam was twice on, armed, reporting itself, and doing nothing —
# with a green suite throughout. It compares files rather than machines,
# which is what lets CI make it about sessions no runner here can replay.

mkpair() { # mkpair <repo> <name> <partner> <hashes...>
  local repo="$1" name="$2" partner="$3"; shift 3
  {
    echo "amberfolio-recording 1 state=3"
    echo "program MADEUP.EXE 00"
    local tick=1000
    for h in "$@"; do
      echo "checkpoint $tick 1 $h"
      tick=$((tick + 1000))
    done
    echo "end $tick 1"
  } > "$repo/tests/sessions/$name.rec"
  {
    echo "disk external"
    if [ -n "$partner" ]; then echo "contrast $partner"; fi
  } > "$repo/tests/sessions/$name.session"
}

contrast() { # contrast <repo>
  code=0
  out=$("$python" "$1/scripts/sweep.py" --targets contrast 2>&1) || code=$?
}

r=$(mkrepo pair)
mkpair "$r" plain "" aa bb cc dd
mkpair "$r" seamed plain aa bb ff ee
contrast "$r"
expect_code "a pair that shares a prefix and then differs passes" 0
expect_says "and says where it parted" "2 of 4 checkpoints identical"

r=$(mkrepo inert)
mkpair "$r" plain "" aa bb cc dd
mkpair "$r" seamed plain aa bb cc dd
contrast "$r"
expect_code "a pair that is identical throughout fails" 1
expect_says "and says the difference made none" "made no difference"
# Nothing verified here either, but for the opposite reason to the absent
# disk above, and the summary must not confuse the two: it used to say
# "every check was skipped" whenever nothing passed, which sends somebody
# looking for a missing disk when what they have is a divergence.
expect_silent "and does not call a failure a skip" "every check was skipped"
expect_says "and says the checks failed" "every check failed"
expect_says "and still points at the re-record rule" "be re-recorded"

r=$(mkrepo late)
mkpair "$r" plain "" aa bb cc dd
mkpair "$r" seamed plain aa bb cc ee
contrast "$r"
expect_code "a pair that differs only at the end still passes" 0

r=$(mkrepo rejoined)
mkpair "$r" plain "" aa bb cc dd
mkpair "$r" seamed plain aa ff cc dd
contrast "$r"
expect_code "a pair that diverges and comes back together fails" 1
expect_says "and says the difference did not last" "did not last"

r=$(mkrepo fromthetop)
mkpair "$r" plain "" aa bb cc dd
mkpair "$r" seamed plain ee ff gg hh
contrast "$r"
expect_code "a pair that never agreed at all fails" 1
expect_says "and says a pair should share the run first" "should share the run"

r=$(mkrepo shifted)
mkpair "$r" plain "" aa bb cc dd
mkpair "$r" seamed plain aa bb cc
contrast "$r"
expect_code "a pair checkpointing at different ticks fails" 1
expect_says "and says they are not the same run" "not the same run"

r=$(mkrepo orphanpair)
mkpair "$r" seamed nobody aa bb cc
contrast "$r"
expect_code "a contrast naming no session fails" 1
expect_says "and says which name" "no session called nobody"

# --- The journal store a recording was made over (#235) ----------------
#
# A recording is keys, ticks and hashes, and the journal reader's other
# input is a *file*. What it draws out of that file is in the
# framebuffer, and the framebuffer is in every checkpoint hash — so a
# replay handed a different store than the recording was made over
# diverges, and the divergence is about the store rather than the
# machine. The `journal-store` line is what stops that being possible to
# get wrong quietly.

# One in the tree: found by path, no digest wanted.
r=$(mkrepo store-here)
mkrec "$r" reads
mkdisk "$r/tests/sessions/disk"
mkdir -p "$r/tests/visual"
printf 'amberfolio-journal 3
' > "$r/tests/visual/a-store.txt"
{
  echo "about a session over a store this repository carries"
  echo "disk disk"
  echo "journal-store tests/visual/a-store.txt"
} > "$r/tests/sessions/reads.session"
sweep "$r"
expect_silent "a store in the tree is not a reason to skip" "no store at"

# And when somebody deletes it, that is a skip with the path in it, not a
# replay against whatever the host would have found on its own.
rm "$r/tests/visual/a-store.txt"
sweep "$r"
expect_code "a store the descriptor names and nobody committed is a skip" 1
expect_says "and says which file" "a-store.txt"
expect_says "and does not read as a pass" "every check was skipped"

# An external one: pinned by digest, exactly as an external disk is.
r=$(mkrepo store-out)
mkrec "$r" cites
mkdisk "$r/tests/sessions/disk"
printf 'amberfolio-journal 3
' > "$tmp/players-store.txt"
want=$("$python" - "$tmp/players-store.txt" <<'PY2'
import hashlib, sys
print(hashlib.sha256(open(sys.argv[1], 'rb').read()).hexdigest())
PY2
)
{
  echo "about a session over a store this repository may not carry"
  echo "disk disk"
  echo "journal-store external $want"
} > "$r/tests/sessions/cites.session"

sweep "$r"
expect_code "an external store nobody pointed at is a skip" 1
expect_says "and says what would find it" "AMBERFOLIO_JOURNAL_STORE"
expect_says "and does not read as a pass" "every check was skipped"

sweep "$r" --journal-store "$tmp/players-store.txt"
expect_silent "and the right store is not a skip" "no journal store"

# The whole point of a digest: a store that is not that store is refused
# rather than replayed against.
printf 'amberfolio-journal 3
edition x
' > "$tmp/other-store.txt"
sweep "$r" --journal-store "$tmp/other-store.txt"
expect_code "a store that is not that store is a skip" 1
expect_says "and says which digest it wanted" "${want:0:12}"

# A directory of stores counts as all of them, because a player with two
# ingested editions has a folder rather than a list.
mkdir -p "$tmp/store-dir"
cp "$tmp/other-store.txt" "$tmp/store-dir/"
cp "$tmp/players-store.txt" "$tmp/store-dir/"
sweep "$r" --journal-store "$tmp/store-dir"
expect_silent "a directory of stores finds the right one" "no journal store"

# And the two ways a descriptor can be wrong about a store.
r=$(mkrepo store-bad)
mkrec "$r" wrong
mkdisk "$r/tests/sessions/disk"
{
  echo "disk disk"
  echo "journal-store external"
} > "$r/tests/sessions/wrong.session"
sweep "$r"
expect_code "an external store with no digest is refused" 1
expect_says "and says what is missing" "wants a sha256"

r=$(mkrepo store-both)
mkrec "$r" both
mkdisk "$r/tests/sessions/disk"
{
  echo "disk disk"
  echo "journal-store tests/visual/a.txt 00"
} > "$r/tests/sessions/both.session"
sweep "$r"
expect_code "a store in the tree with a digest is refused" 1
expect_says "and says why one pin is enough" "pinned by git"

# --- A document a gated seam needs (#115) ------------------------------
#
# A possession gate is a seam refusing to arm until the player presents
# the document the enhancement is *for*. So a recording made with a gated
# seam on cannot be replayed by somebody who does not hold that document,
# and the machine refuses it by name rather than diverging. The sweep's
# job is to find the file and to be loud when it cannot.

r=$(mkrepo doc-out)
mkrec "$r" gated
mkdisk "$r/tests/sessions/disk"
printf 'not a real document, and not from any game' > "$tmp/held.pdf"
dwant=$("$python" - "$tmp/held.pdf" <<'PY2'
import hashlib, sys
print(hashlib.sha256(open(sys.argv[1], 'rb').read()).hexdigest())
PY2
)
{
  echo "about a session whose seam is gated on a document"
  echo "disk disk"
  echo "document $dwant"
} > "$r/tests/sessions/gated.session"

sweep "$r"
expect_code "a document nobody pointed at is a skip" 1
expect_says "and says what would find it" "AMBERFOLIO_DOCUMENT"
expect_says "and does not read as a pass" "every check was skipped"

sweep "$r" --document "$tmp/held.pdf"
expect_silent "and the right document is not a skip" "no document with digest"

printf 'a different file entirely' > "$tmp/other.pdf"
sweep "$r" --document "$tmp/other.pdf"
expect_code "a document that is not that document is a skip" 1
expect_says "and says which digest it wanted" "${dwant:0:12}"

mkdir -p "$tmp/doc-dir"
cp "$tmp/other.pdf" "$tmp/held.pdf" "$tmp/doc-dir/"
sweep "$r" --document "$tmp/doc-dir"
expect_silent "a directory of documents finds the right one" "no document with digest"

# --- The challenge answered before the run (#291, #293) ----------------
#
# The one input to a replay that is not a file. Since #290 the code
# wheel's possession proof is the act rather than the document, so a game
# session says a *condition* — `code-wheel-answered`, one word and no
# argument — where it used to name a digest, and the sweep states it to
# the host before the recording's seams. A descriptor line nobody parses
# is a line the runner silently ignores, so both halves are checked here:
# that the word is grammar, and that the word with an argument is not.

r=$(mkrepo answered)
mkrec "$r" answered
mkdisk "$r/tests/sessions/disk"
{
  echo "about a session recorded after the challenge was answered"
  echo "disk disk"
  echo "code-wheel-answered"
} > "$r/tests/sessions/answered.session"

sweep "$r"
expect_silent "code-wheel-answered is a descriptor line" "not a descriptor line"

{
  echo "about the same line with something after it"
  echo "disk disk"
  echo "code-wheel-answered yes"
} > "$r/tests/sessions/answered.session"

sweep "$r"
expect_code "the line takes no argument" 1
expect_says "and says so rather than ignoring it" "not a descriptor line"

# --- The other half of a pair: identical (#177) ------------------------
#
# `contrast` asks whether a seam that is on did something. `identical`
# asks the opposite and it is the more important question: a seam on and
# never triggered must leave a machine indistinguishable from one where
# it was off. Both failures it exists to catch are checked here, because
# the second one — a pair that is not the same run at all — would
# otherwise "pass" by comparing nothing.

r=$(mkrepo same)
mkrec "$r" base
mkrec "$r" idle
mkdisk "$r/tests/sessions/disk"
{ echo "disk disk"; } > "$r/tests/sessions/base.session"
{ echo "disk disk"; echo "identical base"; } > "$r/tests/sessions/idle.session"

# Two recordings with the same checkpoints: identical holds.
for n in base idle; do
  {
    echo "amberfolio-recording 1 state=3"
    echo "program MADEUP.EXE 00"
    echo "file MADEUP.EXE 4 00"
    echo "checkpoint 10 1 aaaa"
    echo "checkpoint 20 2 bbbb"
    echo "end 1 1"
  } > "$r/tests/sessions/$n.rec"
done
sweep "$r" --targets contrast
expect_code "a seam on and idle that moved nothing passes" 0
expect_says "and says how many checkpoints agreed" "all 2 checkpoints identical"

# One that moved the machine anyway is the failure this exists for.
sed -i 's/checkpoint 20 2 bbbb/checkpoint 20 2 cccc/' "$r/tests/sessions/idle.rec"
sweep "$r" --targets contrast
expect_code "a seam on and idle that moved the machine fails" 1
expect_says "and says at which tick" "at tick 20"
expect_says "and what that means" "never triggered moved the machine"

# And a pair that is not the same run cannot pass by comparing nothing.
{
  echo "amberfolio-recording 1 state=3"
  echo "program MADEUP.EXE 00"
  echo "file MADEUP.EXE 4 00"
  echo "checkpoint 10 1 aaaa"
  echo "checkpoint 30 3 bbbb"
  echo "end 1 1"
} > "$r/tests/sessions/idle.rec"
sweep "$r" --targets contrast
expect_code "a pair checkpointing at different ticks fails as identical" 1
expect_says "and says they are not the same run" "not the same run"

# An identical naming nothing is a mistake in the tree, not a skip.
{ echo "disk disk"; echo "identical nobody"; } > "$r/tests/sessions/idle.session"
sweep "$r" --targets contrast
expect_code "an identical naming no session fails" 1
expect_says "and says which name" "no session called nobody"

# --- And the committed pair, in this tree ------------------------------
#
# The one case here that is about the real session library rather than an
# invention. It needs no disk and no build tree, so CI runs it: if a
# recorded seam ever stops making a difference, this is where it is said.
contrast "$here/.."
expect_code "the committed sessions' contrasts hold" 0

if [ "$fail" -ne 0 ]; then
  echo "sweep self-test: FAILED"
  exit 1
fi
echo "sweep self-test: all cases behaved"
