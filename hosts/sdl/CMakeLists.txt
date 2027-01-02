# SPDX-License-Identifier: AGPL-3.0-only
#
# The SDL3 desktop host — one host for Windows, macOS and Linux (PLAN.md §4).
# Since M2-H1 (#54) it runs a real machine: window, audio, keyboard, and a
# directory-backed VFS. `--headless` drops the window and the audio device
# so the smoke test below still means something on a CI runner with
# neither.

include(AmberfolioSDL3)
# The OCR engine, if this build was asked to carry one (M5-E3c, #216).
# Off by default and returns immediately when it is, so a contributor who
# did not ask pays nothing.
include(AmberfolioTesseract)

add_executable(amberfolio-sdl
  # The audio callback, the state it shares with the main thread and the
  # listening level F11 and F12 move. `listening_level` is arithmetic, so
  # this is in the unit-test target too.
  src/audio_device.cpp
  src/audio_gain.cpp
  # What the host says when the processor ends it (#654). In the
  # unit-test target for its words, and in a program of its own below for
  # the report, which only a dying process writes.
  src/crash_report.cpp
  # The settings a player chose once, and where an OCR engine is looked
  # for (#382). Their own units for press_spec.cpp's reason: a file
  # format and a search order are both things a test can read without a
  # window, an audio device or an engine installed.
  src/desktop_config.cpp
  # The window, its renderer and the audio device, opened once, presented
  # to once a frame and taken down before the closing reports (#472).
  src/desktop_window.cpp
  src/directory_vfs.cpp
  # What this host says about the disk: the edition, the save layer and
  # the VFS door (#472).
  src/disk_reports.cpp
  # Any PDF in, what it was recognised as out (#384). Its own unit for
  # seam_panel.cpp's reason: the two sentences a player reads are the
  # deliverable, and a sentence built inside a main() is a sentence no
  # test can read.
  src/document_control.cpp
  src/dump.cpp
  # `--dump`'s edge list, written as the run makes it (#472).
  src/edge_dump.cpp
  src/install.cpp
  # `--dump-memory`: the machine's memory and registers beside a dump (#619).
  src/memory_dump.cpp
  # A document the player holds, and the journal read out of one (#472).
  src/journal_host.cpp
  # The config file and the one place flag > config > default happens
  # (#472). In the unit-test target: it is the rule, and it can be read
  # without a window.
  src/launch_config.cpp
  src/joined_vfs.cpp
  src/keymap.cpp
  # The key card's lines (#427), the toggle panel's second view -- its own
  # unit for seam_panel.cpp's reason.
  src/key_card_view.cpp
  src/main.cpp
  # `--install` (#397): the directory given, one directory down.
  src/mounted_vfs.cpp
  src/ocr_discovery.cpp
  # Every flag, and the parser (#472). A command line is a thing a test
  # can hand over without a window, so the refusals are checked there.
  src/options.cpp
  # The on-screen keyboard and the toggle panel, over the window (#472).
  src/overlays.cpp
  # Where a run slice ends and how long the host waits after it (#472).
  src/pacing.cpp
  # The window a picture is shown in, and the picture under each of its
  # pixels (#719), in the unit-test target for seam_panel.cpp's reason.
  src/picture_geometry.cpp
  # `--press`'s grammar (#313) -- its own unit so tests/press_spec_test.cpp
  # can read it, on keymap.cpp's argument.
  src/press_spec.cpp
  # `--record`, `--replay` and `--wall` (#472).
  src/recording.cpp
  # `--rehash` (#404): a recording written back with this build's hashes.
  src/rehash.cpp
  # What a run says as it goes and as it ends (#472).
  src/run_reports.cpp
  # The on-screen keyboard's pixels (#377) -- its own unit for the reason
  # press_spec is one: the geometry is arithmetic nobody can check by eye,
  # and tests/screen_keyboard_view_test.cpp cannot reach a lambda inside a
  # main().
  src/screen_keyboard_view.cpp
  # `--dump`'s text beside its pictures (machine/screen_text.h).
  src/screen_text_dump.cpp
  # What this host does and says about the seams (#472).
  src/seam_host.cpp
  # The toggle panel's columns and pixels (#383), on the same argument,
  # and the machine's character generator both overlays draw text with.
  src/seam_panel.cpp
  src/glyph_atlas.cpp
  # The question this host asks before it writes into somebody's game
  # directory (#385). Its own unit for desktop_config.cpp's reason: what
  # is in it is three decisions, and a decision that can be read without
  # a terminal is a decision a test can hold down.
  src/sidecar_consent.cpp
  # The two lines said about the Tandy chip (#404).
  src/sound_report.cpp
  # The desktop's OCR engine (M5-E3, #174) -- the player's own Tesseract,
  # run as a program rather than linked; src/tesseract_ocr.h says why.
  # `tsv_words` is the one part of it that can be checked without an
  # engine installed, which is why it is its own file (M5-E3a, #212).
  src/tesseract_ocr.cpp
  src/tsv_words.cpp
  # The files this host keeps for the player, and where they are (#472).
  src/user_files.cpp
  # `--wall`'s date (#320), its own unit on press_spec's argument.
  src/wall_spec.cpp
  # The machine this host runs, and the sink it reports to (#472).
  src/wiring.cpp
  # `--verify`'s readback, its tally, and the key `--press` pushes.
  src/window_checks.cpp
  # The loop going on while an edge of the window is held (#724).
  src/window_watch.cpp)

# ...and the linked one beside it when there is one. Both implement
# `journal_ocr`, `journal_host.cpp` picks between them, and the program-driven one
# stays in the build either way: a linked build should still be able to
# run a player's own newer engine if they ask for it.
if(AMBERFOLIO_LINK_TESSERACT)
  target_sources(amberfolio-sdl PRIVATE
    src/tesseract_linked_ocr.cpp)
  target_compile_definitions(amberfolio-sdl PRIVATE
    AMBERFOLIO_HAVE_LINKED_TESSERACT=1
    AMBERFOLIO_TESSDATA_DIR="${AMBERFOLIO_TESSDATA_DIR}")
  target_link_libraries(amberfolio-sdl PRIVATE
    amberfolio::tesseract amberfolio::leptonica amberfolio::jpeg)
  # ExternalProject builds at build time, so the ordering is a target
  # dependency rather than anything `find_package` could have answered.
  add_dependencies(amberfolio-sdl amberfolio-ocr-engine)
endif()

# The binary players run is just "amberfolio"; the target name distinguishes
# it from the web host's module, which is called amberfolio too.
set_target_properties(amberfolio-sdl PROPERTIES OUTPUT_NAME amberfolio)

target_link_libraries(amberfolio-sdl PRIVATE
  amberfolio::core
  # The `seam_host_services` both hosts attach (M5-D1, #169) — one
  # object, in hosts/common, so a callout means the same thing on the
  # desktop and in the browser.
  amberfolio::host_services
  amberfolio::warnings
  SDL3::SDL3)

# The linker's map beside the binary (#654): what turns the module and
# offset of a crash report's frame into a function, for a build that has
# no symbols with it.
if(MSVC)
  target_link_options(amberfolio-sdl PRIVATE /MAP)
endif()

# A shared SDL3 (system SDL3, or -DAMBERFOLIO_SDL3_SHARED=ON) leaves a DLL
# that Windows resolves from the executable's own directory. The $<IF:...>
# collapses to a no-op when the list is empty, which is the static case.
if(WIN32)
  add_custom_command(TARGET amberfolio-sdl POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E
      "$<IF:$<BOOL:$<TARGET_RUNTIME_DLLS:amberfolio-sdl>>,copy_if_different,true>"
      "$<TARGET_RUNTIME_DLLS:amberfolio-sdl>"
      "$<TARGET_FILE_DIR:amberfolio-sdl>"
    COMMAND_EXPAND_LISTS
    VERBATIM)
endif()

# **No host test reads the developer's config (#445).** The host reads
# the config file of whoever runs it, so every `amberfolio-sdl` launch
# below -- here and in cmake/run-*.cmake -- passes `--no-config`, or
# `--config` pointing at a file the test wrote. The two are refused
# together, so a test that needs a config is not also told to ignore one.
# `scripts/check-host-tests.sh` (a CI guard) fails a launch that says
# neither; only the config tests themselves (`run-config-file.cmake`,
# `run-sidecar-consent.cmake`, `run-replay-past-config.cmake`) use a file.
#
# The smoke tests. The first three are headless, so they run on a CI box
# with no display and no audio device; the fourth is not, and that is the
# point of it (#80).
#
# The first is the M0 check kept alive: invoked with no arguments the host
# says what it needs, which proves it starts, links and can talk. The
# second is the M2 one — it boots a real program out of a real directory
# and checks the exit code the program itself chose. Neither needs a
# window, which is the whole reason `--headless` exists.
#
# It used to expect a failure and a usage block; since #382 a launch with
# no game directory yet is a **first run**, and a first run is not an
# error. `--no-config` is what makes the case mean the same thing on a
# runner and on a maintainer's machine, where there is a config file and
# a game in it: a check whose answer depends on whose desk it runs at is
# not a check.
add_test(NAME sdl-host-usage COMMAND amberfolio-sdl --no-config)
set_tests_properties(sdl-host-usage PROPERTIES
  LABELS smoke
  PASS_REGULAR_EXPRESSION "no game directory yet")

# --- What the host says when the processor ends it (#654) --------------
#
# A report nobody can read until a host dies is a report nobody has
# checked, so this one is made to happen: a program of its own that asks
# for the report and writes through a null pointer. Windows only, as the
# report is (src/crash_report.h says why).
if(WIN32)
  add_executable(amberfolio-sdl-crash-probe
    src/crash_report.cpp
    tests/make_crash.cpp)
  target_compile_features(amberfolio-sdl-crash-probe
    PRIVATE cxx_std_${AMBERFOLIO_CXX_STANDARD_EFFECTIVE})
  target_include_directories(amberfolio-sdl-crash-probe PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src")
  target_link_libraries(amberfolio-sdl-crash-probe PRIVATE
    amberfolio::warnings)

  add_test(NAME sdl-host-says-what-ended-it
    COMMAND "${CMAKE_COMMAND}"
      "-DPROBE=$<TARGET_FILE:amberfolio-sdl-crash-probe>"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run-crash-report.cmake")
  set_tests_properties(sdl-host-says-what-ended-it PROPERTIES
    LABELS smoke)
endif()

# The M2 check: a self-written program, assembled by the test rig into a
# directory this test makes, run headless through the whole machine. It
# asserts the program's own console output and the exit code the program
# chose, which together mean the loader, the CPU, the DOS layer, the
# console sink and the directory VFS all did their part.
add_executable(amberfolio-sdl-smoke-disk tests/make_smoke_disk.cpp)
# The standard explicitly: this target links no core library, and
# amberfolio::warnings carries flags rather than a language level, so
# without this it compiles as whatever the toolchain defaults to — which
# on MSVC is old enough not to have <filesystem>.
target_compile_features(amberfolio-sdl-smoke-disk
  PRIVATE cxx_std_${AMBERFOLIO_CXX_STANDARD_EFFECTIVE})
target_link_libraries(amberfolio-sdl-smoke-disk PRIVATE amberfolio::warnings)

add_test(NAME sdl-host-smoke-disk
  COMMAND amberfolio-sdl-smoke-disk
    "${CMAKE_CURRENT_BINARY_DIR}/smoke-disk")
set_tests_properties(sdl-host-smoke-disk PROPERTIES
  LABELS smoke
  FIXTURES_SETUP sdl_smoke_disk)

# Every case below that reads or writes one of the two disks takes a
# RESOURCE_LOCK named for that disk, because the suite runs in parallel
# (CMakePresets.json) and these are the only cases in the tree that share
# mutable state.
#
# A FIXTURES_REQUIRED orders setup against use; it does **not** order the
# users against each other, which is the thing that is easy to assume and
# wrong. `sdl-host-vfs-door` writes a save into the smoke disk and takes
# it away again, and `run-record-replay.cmake` copies the whole demo disk
# to compare a replay against the manifest it recorded — so a concurrent
# writer makes a replay fail for a reason that has nothing to do with
# replay. That is not hypothetical: it took `sdl-host-records-and-replays`
# down on three platforms the first time this suite ran in parallel, and
# the message it failed with ("a recording with a wrong checkpoint hash
# was accepted") pointed nowhere near the cause.
#
# One lock per disk rather than one for all eight: the two groups are
# independent, and they run concurrently with each other and with the
# other twelve hundred cases. Serially among themselves they cost about
# ten seconds, which is well under the suite's critical path.

add_test(NAME sdl-host-runs-a-program
  COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:amberfolio-sdl>"
    "-DDISK=${CMAKE_CURRENT_BINARY_DIR}/smoke-disk"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run-smoke-program.cmake")
set_tests_properties(sdl-host-runs-a-program PROPERTIES
  LABELS smoke
  FIXTURES_REQUIRED sdl_smoke_disk
  RESOURCE_LOCK sdl_smoke_disk_contents)

# --- A program being written, as an edition (--treat-as) ---------------
#
# The same disk, whose programs no edition names. It writes nothing.
add_test(NAME sdl-host-treats-a-program-as-an-edition
  COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:amberfolio-sdl>"
    "-DDISK=${CMAKE_CURRENT_BINARY_DIR}/smoke-disk"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run-treat-as.cmake")
set_tests_properties(sdl-host-treats-a-program-as-an-edition PROPERTIES
  LABELS smoke
  FIXTURES_REQUIRED sdl_smoke_disk
  RESOURCE_LOCK sdl_smoke_disk_contents)

# --- The VFS door, over a real directory (M5-D2, #170) -----------------
#
# The same disk again. `--vfs-list`, `--vfs-get` and `--vfs-remove` are
# the SDL half of the door the ABI opens for a browser; this drives all
# three and then looks at the disk, because "it deleted a real file" is
# a claim only the filesystem can settle.
#
# It runs after the two above and makes its own file, so nothing it does
# can change what they see — but it *deletes* from the shared disk, so
# it takes the same fixture and adds nothing the others read.
add_test(NAME sdl-host-vfs-door
  COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:amberfolio-sdl>"
    "-DDISK=${CMAKE_CURRENT_BINARY_DIR}/smoke-disk"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run-vfs-door.cmake")
set_tests_properties(sdl-host-vfs-door PROPERTIES
  LABELS smoke
  FIXTURES_REQUIRED sdl_smoke_disk
  RESOURCE_LOCK sdl_smoke_disk_contents)

# --- The config file, and a first run (#382) ---------------------------
#
# The desktop half of M6's onboarding: a launch with nothing to run says
# what it needs instead of printing usage, `--remember` writes the answer
# down, and the launch after it needs no arguments. Every step of it is
# pointed at a scratch config by `--config`, so it never reads or writes
# the per-user file a person's own settings live in.
#
# It reads the smoke disk and writes nothing to it, but it *runs* the
# programs on it, so it takes the same lock as everything else that does.
add_test(NAME sdl-host-config-file
  COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:amberfolio-sdl>"
    "-DDISK=${CMAKE_CURRENT_BINARY_DIR}/smoke-disk"
    "-DSCRATCH=${CMAKE_CURRENT_BINARY_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run-config-file.cmake")
set_tests_properties(sdl-host-config-file PROPERTIES
  LABELS smoke
  FIXTURES_REQUIRED sdl_smoke_disk
  RESOURCE_LOCK sdl_smoke_disk_contents)

# --- The one question this host asks a person (#385) -------------------
#
# `--save-sidecars` writes into the player's own game directory, so a
# launch with a person in it asks before it does, once, and keeps the
# answer with everything else they chose. What only a whole host can
# check is the part that spans two launches — that answering `y` once
# means never being asked again — and the part the session library
# depends on, which is that a driven run is asked nothing whatever is on
# its stdin.
#
# Not headless, unlike everything else here: a headless run is defined as
# one nobody is watching and is therefore the case that must *not* ask.
# The script points SDL at the same driverless drivers
# `run-verify-program.cmake` does.
add_test(NAME sdl-host-asks-about-sidecars
  COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:amberfolio-sdl>"
    "-DDISK=${CMAKE_CURRENT_BINARY_DIR}/smoke-disk"
    "-DSCRATCH=${CMAKE_CURRENT_BINARY_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run-sidecar-consent.cmake")
set_tests_properties(sdl-host-asks-about-sidecars PROPERTIES
  LABELS smoke
  FIXTURES_REQUIRED sdl_smoke_disk
  RESOURCE_LOCK sdl_smoke_disk_contents)

# --- Presenting a document (M5-D3, #171) -------------------------------
#
# The other end of PLAN.md §5's possession gate: `--document PATH` reads
# a file off this machine, hashes it and answers. The file this drives it
# with is three bytes of the script's own, so what is checked is the path
# and never a table entry nobody without the document could verify.
add_test(NAME sdl-host-presents-a-document
  COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:amberfolio-sdl>"
    "-DDISK=${CMAKE_CURRENT_BINARY_DIR}/smoke-disk"
    "-DSCRATCH=${CMAKE_CURRENT_BINARY_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run-document-gate.cmake")
set_tests_properties(sdl-host-presents-a-document PROPERTIES
  LABELS smoke
  FIXTURES_REQUIRED sdl_smoke_disk
  RESOURCE_LOCK sdl_smoke_disk_contents)

# --- Ingesting a journal (M5-E3, #174) ---------------------------------
#
# The one place this host reads *inside* a document. The document is one
# this project generates -- no real edition may ever be in this tree
# (PLAN.md 6) -- written out by the tool below and recognized only
# because `--journal-probe` asks for the synthetic edition.
add_executable(amberfolio-sdl-journal-probe tests/make_journal_probe.cpp)
target_link_libraries(amberfolio-sdl-journal-probe PRIVATE
  amberfolio::host_services
  amberfolio::warnings)

add_test(NAME sdl-host-ingests-a-journal
  COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:amberfolio-sdl>"
    "-DPROBE=$<TARGET_FILE:amberfolio-sdl-journal-probe>"
    "-DDISK=${CMAKE_CURRENT_BINARY_DIR}/smoke-disk"
    "-DSCRATCH=${CMAKE_CURRENT_BINARY_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run-journal.cmake")
set_tests_properties(sdl-host-ingests-a-journal PROPERTIES
  LABELS smoke
  FIXTURES_REQUIRED sdl_smoke_disk
  RESOURCE_LOCK sdl_smoke_disk_contents)

# --- The boot driver's report (#83) ------------------------------------
#
# The same disk, and the other program on it: one that asks for a service
# nothing backs and lets the machine refuse. What this asserts is the
# *shape* of what comes back — the fingerprint at load, the fixed stop
# line, the service named alongside it, the worklist line, a bounded hang,
# and a dumped frame. tests/core/machine/report_test.cpp checks the
# formatting field by field; this checks that the shape survives a real
# host, a real directory and a real MZ load, which is the only way the
# browser's copy of the same line (#84) can be compared against anything.
add_test(NAME sdl-host-reports-a-stop
  COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:amberfolio-sdl>"
    "-DDISK=${CMAKE_CURRENT_BINARY_DIR}/smoke-disk"
    "-DOUT=${CMAKE_CURRENT_BINARY_DIR}/smoke-dump"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run-stop-report.cmake")
set_tests_properties(sdl-host-reports-a-stop PROPERTIES
  LABELS smoke
  FIXTURES_REQUIRED sdl_smoke_disk
  RESOURCE_LOCK sdl_smoke_disk_contents)

# --- The windowed check (#80) ------------------------------------------
#
# Everything above this line runs with `--headless`, which is what makes
# it meaningful on a runner. What that leaves untouched is everything at
# the window: the texture upload, the integer scaling, SDL's audio stream
# and the callback that calls `audio_timeline::render()` off the machine
# thread, and the step from an SDL key event to a posted XT scan code.
# All of it had been compiled on three desktop targets and run on none.
#
# So: a second disk, holding M2-T1's composite program and a demo program
# for a person to look at and listen to, and one more case that runs the
# composite with a real window and a real audio device — under SDL's
# `dummy` video and audio drivers, which is what a runner has.
# cmake/run-verify-program.cmake says what it asserts and why.
#
# The generator links amberfolio::programs, which is how it gets the
# composite byte for byte rather than building a second one that would
# drift. That library fetches nothing and links nothing but the core
# (tests/programs/CMakeLists.txt), and the web host already links it for
# the same reason, so this is a dependency the tree already has.
add_executable(amberfolio-sdl-demo-disk tests/make_demo_disk.cpp)
target_link_libraries(amberfolio-sdl-demo-disk PRIVATE
  amberfolio::programs
  amberfolio::warnings)

add_test(NAME sdl-host-demo-disk
  COMMAND amberfolio-sdl-demo-disk
    "${CMAKE_CURRENT_BINARY_DIR}/demo-disk")
set_tests_properties(sdl-host-demo-disk PROPERTIES
  LABELS smoke
  FIXTURES_SETUP sdl_demo_disk)

# Two runs of the same script over the same disk, because the two
# programs answer different halves of the question. The composite draws a
# picture derived pixel by pixel in #56, echoes the keystroke this host
# posts and exits with a code it chose — the video, keyboard and exit
# paths. The demo plays continuously, so it is the one that can be asked
# whether what reached the audio device was a tone rather than a
# well-plumbed silence.
#
# Since M4-A1 (#106) the demo's run is also asked the *other* audio
# question, and it is a different one: `--dump` now writes the edge list
# the machine published, and every gap in it must be the 1356 ticks that
# divisor 2712 in mode 3 means. "What reached the device" and "what the
# machine produced" have different owners in the code, and this is the
# first check in the tree that asks the second of them through a host.
add_test(NAME sdl-host-presents-a-frame
  COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:amberfolio-sdl>"
    "-DDISK=${CMAKE_CURRENT_BINARY_DIR}/demo-disk"
    "-DPROGRAM=COMPOSIT.EXE"
    "-DPRESS=A@60"
    "-DEXPECT_CODE=90"
    "-DEXPECT_CONSOLE=aDONE"
    "-DSTILLS=${CMAKE_CURRENT_BINARY_DIR}/verify-stills"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run-verify-program.cmake")
set_tests_properties(sdl-host-presents-a-frame PROPERTIES
  LABELS smoke
  FIXTURES_REQUIRED sdl_demo_disk
  RESOURCE_LOCK sdl_demo_disk_contents)

add_test(NAME sdl-host-sounds-a-tone
  COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:amberfolio-sdl>"
    "-DDISK=${CMAKE_CURRENT_BINARY_DIR}/demo-disk"
    "-DPROGRAM=DEMO.EXE"
    "-DPRESS=Escape@60"
    "-DEXPECT_CODE=0"
    "-DEXPECT_SOUND=ON"
    "-DEDGES=${CMAKE_CURRENT_BINARY_DIR}/verify-edges"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run-verify-program.cmake")
set_tests_properties(sdl-host-sounds-a-tone PROPERTIES
  LABELS smoke
  FIXTURES_REQUIRED sdl_demo_disk
  RESOURCE_LOCK sdl_demo_disk_contents)

# --- The picture that is shown, beside the machine's frame (#719) ------
#
# The same disk, whose programs draw and take no notice of a seam.
add_test(NAME sdl-host-shows-its-picture
  COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:amberfolio-sdl>"
    "-DDISK=${CMAKE_CURRENT_BINARY_DIR}/demo-disk"
    "-DSCRATCH=${CMAKE_CURRENT_BINARY_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run-shown-picture.cmake")
set_tests_properties(sdl-host-shows-its-picture PROPERTIES
  LABELS smoke
  FIXTURES_REQUIRED sdl_demo_disk
  RESOURCE_LOCK sdl_demo_disk_contents)

# --- And the same program with the volume down (#148) ------------------
#
# The case above is the only one in the tree where silence would be wrong,
# which makes it the only one where *silence on purpose* can be asked for
# and told apart from a broken audio path. So: the same program, the same
# window, the same device, one more word on the command line, and the
# opposite expectation.
#
# What it settles is the whole of volume and mute on this host, end to
# end: an option parsed, a level handed to `audio_gain` before the device
# opens, an atomic read on SDL's own audio thread, and a device that got
# nothing but zeros out of a program that was playing a 440 Hz tone
# throughout. `sounded 0` is only meaningful because the run beside it
# proves the same program sounds; a mute that "worked" because nothing
# was playing would be no check at all.
#
# It does not check the two runtime keys. F11 and F12 change the same two
# variables this reaches through `--volume`/`--mute`, and what is
# genuinely separate about them — that they cost the emulated program
# nothing — is `keymap_test.cpp`'s, where the claim is that the board has
# no scan code for either.
add_test(NAME sdl-host-mutes-the-tone
  COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:amberfolio-sdl>"
    "-DDISK=${CMAKE_CURRENT_BINARY_DIR}/demo-disk"
    "-DPROGRAM=DEMO.EXE"
    "-DPRESS=Escape@60"
    "-DEXPECT_CODE=0"
    "-DEXPECT_SILENCE=ON"
    "-DEXTRA=--mute"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run-verify-program.cmake")
set_tests_properties(sdl-host-mutes-the-tone PROPERTIES
  LABELS smoke
  FIXTURES_REQUIRED sdl_demo_disk
  RESOURCE_LOCK sdl_demo_disk_contents)

# --- The round trip (#100) ---------------------------------------------
#
# M4-R1's claim, as one case: a run is keys, ticks and hashes, and a
# second machine handed those three reproduces the first exactly. Over
# the same disk and the same composite as the case above, because a
# program that draws, sounds, reads a key and exits with a code of its
# own exercises every part of the state a checkpoint hashes.
# cmake/run-record-replay.cmake says what it asserts and why, including
# the tampered recording it finishes with — a check that cannot fail is
# not one.
#
# It records the run twice: once at a checkpoint a frame, and once at one
# every eight (#101). Eight does not divide sixty, which is the frame the
# scripted press lands on, so the checkpoint beside that key in the sparse
# recording is there because a key was posted and for no other reason.
add_test(NAME sdl-host-records-and-replays
  COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:amberfolio-sdl>"
    "-DDISK=${CMAKE_CURRENT_BINARY_DIR}/demo-disk"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/replay-work"
    "-DPROGRAM=COMPOSIT.EXE"
    "-DPRESS=A@60"
    "-DEXPECT_CODE=90"
    "-DRECORD_EVERY=8"
    "-DRECORD_UNTIL=400000"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run-record-replay.cmake")
set_tests_properties(sdl-host-records-and-replays PROPERTIES
  LABELS smoke
  FIXTURES_REQUIRED sdl_demo_disk
  RESOURCE_LOCK sdl_demo_disk_contents)

# --- Fast-forward changes no run (#695) --------------------------------
#
# Started and stopped, left alone, and the key pressed with the option off:
# cmake/run-fast-forward.cmake has what the three recordings must say.
add_test(NAME sdl-host-fast-forward-changes-no-run
  COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:amberfolio-sdl>"
    "-DDISK=${CMAKE_CURRENT_BINARY_DIR}/demo-disk"
    "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/fast-forward-work"
    "-DPROGRAM=COMPOSIT.EXE"
    "-DEXPECT_CODE=90"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run-fast-forward.cmake")
set_tests_properties(sdl-host-fast-forward-changes-no-run PROPERTIES
  LABELS smoke
  FIXTURES_REQUIRED sdl_demo_disk
  RESOURCE_LOCK sdl_demo_disk_contents)

# --- The committed session, on this host (#100) ------------------------
#
# The third leg of the cross-target proof. `tests/core/machine/
# session_test.cpp` verifies tests/sessions/spin.rec through the ABI on a
# native build and `hosts/web/tests/smoke.mjs` verifies the same file on
# wasm; this is the desktop host doing it through its own `--replay`,
# over the disk the session was recorded against.
#
# It is worth being a third and not a repetition. This host builds its
# device set with its own code rather than through
# `af_machine_attach_reference_devices()`, and the canonical state hashes
# attached devices in attach order — so a wiring that drifted apart from
# the ABI's would pass both of the other two and fail here. That is not
# hypothetical: it is what #100 found, in the other direction.
#
# Headless, because nothing about a replay wants a window: the machine is
# checked against the recording, not the picture against the eye.
add_test(NAME sdl-host-verifies-a-session
  COMMAND amberfolio-sdl
    "${PROJECT_SOURCE_DIR}/tests/sessions/spin"
    SPIN.EXE
    --headless --no-config
    --replay "${PROJECT_SOURCE_DIR}/tests/sessions/spin.rec")
set_tests_properties(sdl-host-verifies-a-session PROPERTIES
  LABELS smoke
  PASS_REGULAR_EXPRESSION "replay verified checkpoints=[1-9][0-9]*")

# And the one with a mouse plugged in (#683): the recording's own `mouse`
# line is what plugs it, so the command names no flag for it, and the
# pointer's lines go through this host's own replay loop.
add_test(NAME sdl-host-verifies-a-mouse-session
  COMMAND amberfolio-sdl
    "${PROJECT_SOURCE_DIR}/tests/sessions/spin"
    SPIN.EXE
    --headless --no-config
    --replay "${PROJECT_SOURCE_DIR}/tests/sessions/spin-mouse.rec")
set_tests_properties(sdl-host-verifies-a-mouse-session PROPERTIES
  LABELS smoke
  PASS_REGULAR_EXPRESSION "replay verified checkpoints=6 keys=0 pulls=0 pointer=6")

# --- And the same session, with a config in the way (#382) -------------
#
# A recording is verified by exact comparison — here, by
# `tests/core/machine/session_test.cpp`, by `hosts/web/tests/smoke.mjs`,
# and by `scripts/sweep.py` on whatever machine happens to run it. So a
# settings file on that machine must not reach the run, or a replay's
# answer would depend on whose desk it ran at.
#
# The config this points at names a different directory, a different
# program, three seams, another speed and another volume — every setting
# the file can carry, each of them wrong for this recording. The
# recording still verifies, and the host says why it ignored the file.
# Without the rule this fails on a checkpoint hash, which is the divergence
# three steps from its cause that #320 already paid for once.
add_test(NAME sdl-host-replays-past-a-config
  COMMAND "${CMAKE_COMMAND}"
    "-DHOST=$<TARGET_FILE:amberfolio-sdl>"
    "-DDISK=${PROJECT_SOURCE_DIR}/tests/sessions/spin"
    "-DSESSION=${PROJECT_SOURCE_DIR}/tests/sessions/spin.rec"
    "-DSCRATCH=${CMAKE_CURRENT_BINARY_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/run-replay-past-config.cmake")
set_tests_properties(sdl-host-replays-past-a-config PROPERTIES
  LABELS smoke)

# --- The mapping table, on its own (#80) -------------------------------
#
# The check above posts one key. The table has eighty-odd rows, and a
# table like that is exactly the kind of thing that is wrong in one row
# and right in every other — which is a bug a player finds, in a game,
# on the one key nobody pressed here.
#
# So src/keymap.cpp is its own translation unit and this asserts it
# against core's `xt_keyboard::xt_table`, which was written from the same
# hardware facts by different hands on a different day. tests/keymap_test.cpp
# says what the three claims are.
if(AMBERFOLIO_BUILD_TESTS)
  include(AmberfolioGoogleTest)
  include(GoogleTest)

  add_executable(amberfolio-sdl-tests
    src/audio_device.cpp
    src/audio_gain.cpp
    src/crash_report.cpp
    src/desktop_config.cpp
    src/directory_vfs.cpp
    src/document_control.cpp
    src/install.cpp
    src/joined_vfs.cpp
    src/key_card_view.cpp
    src/keymap.cpp
    src/launch_config.cpp
    src/mounted_vfs.cpp
    src/ocr_discovery.cpp
    src/glyph_atlas.cpp
    src/options.cpp
    src/pacing.cpp
    src/picture_geometry.cpp
    src/press_spec.cpp
    src/rehash.cpp
    src/screen_keyboard_view.cpp
    src/seam_host.cpp
    src/seam_panel.cpp
    src/sidecar_consent.cpp
    src/sound_report.cpp
    src/tsv_words.cpp
    src/user_files.cpp
    src/wall_spec.cpp
    tests/audio_device_test.cpp
    tests/audio_gain_test.cpp
    tests/crash_report_test.cpp
    tests/desktop_config_test.cpp
    tests/document_control_test.cpp
    tests/install_test.cpp
    tests/joined_vfs_test.cpp
    tests/journal_store_files_test.cpp
    tests/key_card_view_test.cpp
    tests/keymap_test.cpp
    tests/launch_config_test.cpp
    tests/mounted_vfs_test.cpp
    tests/ocr_discovery_test.cpp
    tests/options_test.cpp
    tests/pacing_test.cpp
    tests/picture_geometry_test.cpp
    tests/press_spec_test.cpp
    tests/rehash_test.cpp
    tests/screen_keyboard_view_test.cpp
    tests/seam_host_test.cpp
    tests/seam_panel_test.cpp
    tests/sidecar_consent_test.cpp
    tests/sound_report_test.cpp
    tests/tsv_words_test.cpp
    tests/wall_spec_test.cpp)
  target_include_directories(amberfolio-sdl-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src")
  target_link_libraries(amberfolio-sdl-tests PRIVATE
    amberfolio::core
    # `tsv_words` takes a `journal_region`, so this suite needs the host
    # library's headers the way the host itself does (M5-E3a, #212).
    amberfolio::host_services
    amberfolio::warnings
    SDL3::SDL3
    GTest::gmock_main)

  gtest_discover_tests(amberfolio-sdl-tests
    DISCOVERY_MODE PRE_TEST
    DISCOVERY_TIMEOUT 60
    PROPERTIES LABELS unit)
endif()
