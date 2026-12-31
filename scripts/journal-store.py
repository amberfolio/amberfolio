#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-only
"""Write a journal store for a program whose journal is its author's own.

The journal reader answers a program's "journal entry 1" out of a store
(``hosts/common/include/amberfolio/host/journal_store.h``).  A printed
journal's store is made by ingesting a player's copy of it.  A program with
no printed journal has one made here, from plain text its author wrote:

    python3 scripts/journal-store.py AFJOURN.TXT ledger.txt [second.txt ...]

The first text is entry 1, the second entry 2, and so on.  In a text a blank
line ends a paragraph and any other line break is a space, which is how the
reader reads one.  Curly quotes, dashes and ellipses are written as the plain
characters the reader has letters for; anything else it cannot draw stops the
script, and so does an entry longer than the reader takes.

``AFJOURN.TXT`` beside the program is where the reader looks for one by
itself (``docs/journal.md``).  The same file is what ``--journal-store``
takes on the desktop, and ``journalStoreRead()`` on the page.
"""

import hashlib
import pathlib
import re
import sys

# journal_store.h's version, and journal.h's `journal_page_bytes`.
VERSION = 5
LONGEST = 8192

PLAIN = {
    "\u2018": "'", "\u2019": "'", "\u201c": '"', "\u201d": '"',
    "\u2013": "-", "\u2014": " - ", "\u2026": "...", "\u00a0": " ",
}
# What a font of sixty-four glyphs has pictures for, or nothing.
NOT_DRAWN = set("@[\\]^_$%`{|}~")


def entry_text(path):
    """The entry in `path`: its paragraphs, each on a line of its own."""
    text = path.read_text(encoding="utf-8-sig")
    for fancy, plain in PLAIN.items():
        text = text.replace(fancy, plain)
    paragraphs = [" ".join(p.split()) for p in re.split(r"\n[ \t]*\n", text)]
    text = "\n\n".join(p for p in paragraphs if p)
    wrong = sorted({c for c in text
                    if c != "\n" and (not " " <= c <= "~" or c in NOT_DRAWN)})
    if wrong:
        sys.exit(f"{path}: the reader has no letter for {' '.join(wrong)}")
    if not text:
        sys.exit(f"{path}: nothing in it")
    if len(text) > LONGEST:
        sys.exit(f"{path}: {len(text)} characters, and an entry has at most"
                 f" {LONGEST}")
    return text


def main(arguments):
    if len(arguments) < 2 or arguments[0].startswith("-"):
        sys.exit(__doc__)
    out, *sources = map(pathlib.Path, arguments)
    entries = [entry_text(source) for source in sources]
    # The store's own name for the document it was read from. No printed
    # journal has it, so the store is whichever program's it is beside.
    edition = hashlib.sha256("\0".join(entries).encode("ascii")).hexdigest()
    store = [f"amberfolio-journal {VERSION}\n", f"edition {edition}\n",
             "engine written, not read\n"]
    for number, text in enumerate(entries, 1):
        store.append(f"scanned entry {number} {len(text)}\n{text}\n")
    out.write_bytes("".join(store).encode("ascii"))
    print(f"{out}: {len(entries)} entries, edition {edition}")


if __name__ == "__main__":
    main(sys.argv[1:])
