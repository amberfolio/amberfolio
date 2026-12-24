# SPDX-License-Identifier: AGPL-3.0-only
#
# The desktop config file, end to end (#382).
#
# `desktop_config_test.cpp` checks the format and the precedence rule as
# arithmetic; this checks the thing a player experiences, which is a
# different claim and only a whole host can make it: that a launch with
# nothing to run says what it needs, that `--remember` writes a file, that
# the launch after it needs no arguments at all, that a flag still beats
# the file, and that a file this build cannot read is a loud line and a
# clean start rather than a guess.
#
# `--config` points every one of these at a scratch file, so nothing here
# touches the per-user directory the maintainer's own settings live in —
# and so the case means the same thing on a runner, where there is no
# such directory, as on a desk where there is.

if(NOT HOST OR NOT DISK OR NOT SCRATCH)
  message(FATAL_ERROR
    "run-config-file.cmake needs -DHOST=, -DDISK= and -DSCRATCH=")
endif()

set(config "${SCRATCH}/config-file/config.txt")
file(MAKE_DIRECTORY "${SCRATCH}/config-file")
file(REMOVE "${config}")

# --- 1. A first run says what it needs, and is not an error -----------
#
# The whole of the change to onboarding: no usage block, no failure, and
# a sentence naming the file that would end this.
execute_process(
  COMMAND "${HOST}" --config "${config}"
  RESULT_VARIABLE code
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err)

if(NOT code EQUAL 0)
  message(FATAL_ERROR
    "a first run is not an error; the host returned '${code}'.\n"
    "stdout: ${out}\nstderr: ${err}")
endif()
foreach(expected
    "no game directory yet, which is not a problem"
    "point this at a directory"
    "--remember writes ")
  if(NOT err MATCHES "${expected}")
    message(FATAL_ERROR
      "a first run never said '${expected}'.\nstdout: ${out}\nstderr: ${err}")
  endif()
endforeach()
if(EXISTS "${config}")
  message(FATAL_ERROR
    "a first run wrote ${config}; only --remember writes a config")
endif()

# --- 2. A run that is told everything, and asked to remember it -------
execute_process(
  COMMAND "${HOST}" "${DISK}" HELLO.EXE --headless
    --config "${config}" --remember
  RESULT_VARIABLE code
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err)

if(NOT code EQUAL 7)
  message(FATAL_ERROR
    "the program exits with code 7; the host returned '${code}'.\n"
    "stdout: ${out}\nstderr: ${err}")
endif()
if(NOT EXISTS "${config}")
  message(FATAL_ERROR "--remember wrote no config at ${config}")
endif()
file(READ "${config}" kept)
foreach(expected
    "amberfolio-config 3"
    "program HELLO.EXE"
    "save-sidecars off")
  if(NOT kept MATCHES "${expected}")
    message(FATAL_ERROR "the config has no '${expected}' line:\n${kept}")
  endif()
endforeach()
# Off for somebody who never chose: a remembered run that named no seam
# must not leave one in the file, or the launch after it would turn on a
# seam nobody asked for (CLAUDE.md's fidelity invariant).
if(kept MATCHES "seam ")
  message(FATAL_ERROR
    "--remember wrote a seam line for a run that named no seam:\n${kept}")
endif()
# Nor a speed: written down, it would be the speed of the next program
# too, whose edition may start at another.
if(kept MATCHES "speed ")
  message(FATAL_ERROR
    "--remember wrote a speed line for a run that named no speed:\n${kept}")
endif()

# --- 3. The second launch needs no arguments --------------------------
execute_process(
  COMMAND "${HOST}" --headless --config "${config}"
  RESULT_VARIABLE code
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err)

if(NOT code EQUAL 7)
  message(FATAL_ERROR
    "a second launch with no arguments did not run the program;"
    " the host returned '${code}'.\nstdout: ${out}\nstderr: ${err}")
endif()
if(NOT out MATCHES "amberfolio host says hello")
  message(FATAL_ERROR
    "a second launch ran something other than the remembered program.\n"
    "stdout: ${out}\nstderr: ${err}")
endif()
if(NOT err MATCHES "config read ")
  message(FATAL_ERROR
    "the host never said which config it read.\nstderr: ${err}")
endif()

# --- 4. flag > config -------------------------------------------------
#
# The same config, and a command line naming the other program on the
# disk. The load line has to be the flag's answer and not the file's.
execute_process(
  COMMAND "${HOST}" "${DISK}" STOPPER.EXE --headless --steps 200
    --config "${config}"
  RESULT_VARIABLE code
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err)

if(NOT err MATCHES "load STOPPER.EXE")
  message(FATAL_ERROR
    "the config's program beat the command line's.\nstderr: ${err}")
endif()

# --- 5. --no-config ignores it ----------------------------------------
execute_process(
  COMMAND "${HOST}" --headless --no-config
  RESULT_VARIABLE code
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err)

if(NOT code EQUAL 0)
  message(FATAL_ERROR
    "--no-config with nothing to run is a first run, not an error;"
    " the host returned '${code}'.\nstderr: ${err}")
endif()
if(NOT err MATCHES "no game directory yet")
  message(FATAL_ERROR
    "--no-config read a config anyway.\nstderr: ${err}")
endif()

# --- 6. A malformed file is a loud line and a clean start -------------
#
# Never a guess (CLAUDE.md's "log, don't fake"), never half-read, and the
# file is left where it is: whatever it is, it is somebody's.
file(WRITE "${config}"
  "amberfolio-config 1\ngame-directory ${DISK}\nprogram HELLO.EXE\nvolume 300\n")
execute_process(
  COMMAND "${HOST}" --headless --config "${config}"
  RESULT_VARIABLE code
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err)

if(NOT code EQUAL 0)
  message(FATAL_ERROR
    "a refused config leaves a first run, not a failure;"
    " the host returned '${code}'.\nstderr: ${err}")
endif()
foreach(expected
    "line 4 - bad-value: volume 300"
    "starting on the defaults"
    "no game directory yet")
  if(NOT err MATCHES "${expected}")
    message(FATAL_ERROR
      "a refused config never said '${expected}'.\nstderr: ${err}")
  endif()
endforeach()
file(READ "${config}" after)
if(NOT after MATCHES "volume 300")
  message(FATAL_ERROR "a refused config was not left where it is:\n${after}")
endif()

# --- 7. --forget-config -----------------------------------------------
execute_process(
  COMMAND "${HOST}" --headless --config "${config}" --forget-config
  RESULT_VARIABLE code
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err)

file(READ "${config}" emptied)
if(emptied MATCHES "game-directory")
  message(FATAL_ERROR "--forget-config left a setting behind:\n${emptied}")
endif()
if(NOT err MATCHES "config forgotten ")
  message(FATAL_ERROR "--forget-config said nothing.\nstderr: ${err}")
endif()

# --- 8. A remembered seam this program refuses does not stop it -------
#
# The bug #382 could already write with `--remember` (#383): a player
# turns a seam on for one program, loads another a week later, and the
# launch dies on a refusal there is nothing wrong with. A `--seam` flag
# is a command line to fix and still stops the run; a *remembered* choice
# that no longer fits is a row in the panel with a reason on it, and
# taking the game away over one is persistence doing harm.
#
# `HELLO.EXE` is not a known edition, so every seam is `wrong_binary` for
# it — which is exactly the shape of a config carried to another program.
file(WRITE "${config}"
  "amberfolio-config 1\ngame-directory ${DISK}\nprogram HELLO.EXE\nseam automap\n")
execute_process(
  COMMAND "${HOST}" --headless --config "${config}"
  RESULT_VARIABLE code
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err)

# 7 is the code HELLO.EXE itself exits with: the program ran.
if(NOT code EQUAL 7)
  message(FATAL_ERROR
    "a remembered seam this program refuses killed the launch;"
    " the host returned '${code}'.\nstdout: ${out}\nstderr: ${err}")
endif()
foreach(expected
    "seam automap refused"
    "was remembered, not asked for on this command line")
  if(NOT err MATCHES "${expected}")
    message(FATAL_ERROR
      "a refused remembered seam never said '${expected}'.\nstderr: ${err}")
  endif()
endforeach()
if(NOT out MATCHES "amberfolio host says hello")
  message(FATAL_ERROR
    "a refused remembered seam stopped the program running.\n"
    "stdout: ${out}\nstderr: ${err}")
endif()

# --- 9. The same seam as a flag still does stop it --------------------
#
# The other half of the claim, and the half that keeps the first from
# being "refusals are ignored now". Nothing is remembered here, so the
# refusal is somebody's command line.
execute_process(
  COMMAND "${HOST}" "${DISK}" HELLO.EXE --headless --no-config
    --seam automap
  RESULT_VARIABLE code
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err)

if(code EQUAL 7 OR code EQUAL 0)
  message(FATAL_ERROR
    "--seam naming a seam this program refuses ran anyway;"
    " the host returned '${code}'.\nstdout: ${out}\nstderr: ${err}")
endif()
if(err MATCHES "was remembered")
  message(FATAL_ERROR
    "a --seam refusal was treated as a remembered one.\nstderr: ${err}")
endif()

# --- 10. A hostile config is real, and --no-config is what keeps it out ----
#
# Every other host test starts with `--no-config` (#445), so that what a
# test answers never depends on the settings of whoever runs the suite.
# This is the case that says the rule is worth having: a config that
# turns every seam this build carries on, and `save-sidecars` with them,
# does reach an ordinary launch, and the very same launch with
# `--no-config` is untouched by it.
#
# The seams are read out of the host's own `--seams` listing rather than
# named here, so a seam added tomorrow is in the hostile file tomorrow.
execute_process(
  COMMAND "${HOST}" "${DISK}" HELLO.EXE --headless --no-config --seams
  RESULT_VARIABLE code
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err)
string(REGEX MATCHALL "amberfolio: seams [a-z0-9-]+ " listed "${err}")
list(LENGTH listed seam_count)
if(seam_count LESS 5)
  message(FATAL_ERROR
    "--seams listed ${seam_count} seams, which is not every seam:\n${err}")
endif()
set(hostile
  "amberfolio-config 1\ngame-directory ${DISK}\nprogram HELLO.EXE\n")
foreach(line IN LISTS listed)
  string(REGEX REPLACE "^amberfolio: seams ([a-z0-9-]+) $" "\\1" seam "${line}")
  string(APPEND hostile "seam ${seam}\n")
endforeach()
string(APPEND hostile "speed at\nsave-sidecars on\n")
file(WRITE "${config}" "${hostile}")

execute_process(
  COMMAND "${HOST}" --headless --config "${config}"
  RESULT_VARIABLE code
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err)
if(NOT code EQUAL 7)
  message(FATAL_ERROR
    "the hostile config's launch did not run the program;"
    " the host returned '${code}'.\nstderr: ${err}")
endif()
# Read, and acted on: the seams were asked for and refused by name, which
# is what "reached the run" looks like for a program no seam fits.
foreach(expected
    "config read "
    "seam automap refused"
    "was remembered, not asked for on this command line")
  if(NOT err MATCHES "${expected}")
    message(FATAL_ERROR
      "a hostile config never reached the run ('${expected}').\n"
      "stderr: ${err}")
  endif()
endforeach()

execute_process(
  COMMAND "${HOST}" "${DISK}" HELLO.EXE --headless --no-config
  RESULT_VARIABLE code
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err)
if(NOT code EQUAL 7)
  message(FATAL_ERROR
    "--no-config did not run the program; the host returned '${code}'.\n"
    "stderr: ${err}")
endif()
foreach(forbidden "config read " "seam automap" "remembered")
  if(err MATCHES "${forbidden}")
    message(FATAL_ERROR
      "--no-config let a config reach the run ('${forbidden}').\n"
      "stderr: ${err}")
  endif()
endforeach()

message(STATUS
  "sdl host config: a first run, a remembered one, a second launch with"
  " no arguments, a flag that beat the file, a file that was refused, a"
  " remembered seam that this program refuses without killing it, and a"
  " hostile config that --no-config keeps out")
