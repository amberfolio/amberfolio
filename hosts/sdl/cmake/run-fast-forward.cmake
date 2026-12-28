# SPDX-License-Identifier: AGPL-3.0-only
#
# Fast-forward changes how long a run takes and nothing else (#695).
#
# One program, three runs over three copies of one disk, all recorded, all
# with the same scripted presses but for the held key:
#
#   plain    the key never touched
#   held     `--fast-forward` on and the key down for most of the run
#   off      the key pressed at the same frames with the option off
#
# The first two recordings are compared byte for byte: a recording is the
# run's keys, its ticks and a hash of its whole state at every checkpoint
# (docs/replay.md), so equal files are equal runs, and the key is in
# neither. The third is what makes that mean something: the same presses do
# reach a machine whose host has no use for them, and its recording differs.
# Then the held run's recording is replayed.

if(NOT HOST OR NOT DISK OR NOT PROGRAM OR NOT WORK OR NOT DEFINED EXPECT_CODE)
  message(FATAL_ERROR
    "run-fast-forward.cmake needs -DHOST=, -DDISK=, -DPROGRAM=, -DWORK= and"
    " -DEXPECT_CODE=")
endif()

set(ENV{SDL_VIDEODRIVER} "dummy")
set(ENV{SDL_AUDIODRIVER} "dummy")
set(ENV{SDL_RENDER_DRIVER} "software")

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(run name expected)
  file(COPY "${DISK}/" DESTINATION "${WORK}/${name}-disk")
  execute_process(
    COMMAND "${HOST}" "${WORK}/${name}-disk" "${PROGRAM}" --no-config ${ARGN}
    RESULT_VARIABLE code
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err
    TIMEOUT 60)
  if(NOT code STREQUAL expected)
    message(FATAL_ERROR "${name}: exited ${code}, not ${expected}\n${err}")
  endif()
  set(said "${err}" PARENT_SCOPE)
endfunction()

# A checkpoint every eight frames and at every key: enough to pin the run.
set(finish --wall none --press A@60 --record-every 8)
set(key --press "`@4:down" --press "`@56:up")

run(plain "${EXPECT_CODE}" ${finish} --record "${WORK}/plain.rec")
if(said MATCHES "amberfolio: fast-forward")
  message(FATAL_ERROR "a run nobody asked for it spoke of fast-forward\n${said}")
endif()

run(held "${EXPECT_CODE}" ${finish} ${key} --fast-forward 6
  --record "${WORK}/held.rec")
if(NOT said MATCHES "fast-forward held=1")
  message(FATAL_ERROR "the key was never held\n${said}")
endif()

run(off "${EXPECT_CODE}" ${finish} ${key} --record "${WORK}/off.rec")

file(READ "${WORK}/plain.rec" plain)
file(READ "${WORK}/held.rec" held)
file(READ "${WORK}/off.rec" off)
if(NOT plain MATCHES "\nkey [^\n]*\n")
  message(FATAL_ERROR "the recording has no key in it\n${plain}")
endif()
if(NOT held STREQUAL plain)
  message(FATAL_ERROR "holding fast-forward changed the run")
endif()
if(off STREQUAL plain)
  message(FATAL_ERROR "the key did not reach the machine with the option off")
endif()

run(replayed "${EXPECT_CODE}" --fast-forward 6 --replay "${WORK}/held.rec")
if(NOT said MATCHES "replay verified checkpoints=[1-9]")
  message(FATAL_ERROR "the held run's recording did not verify\n${said}")
endif()
