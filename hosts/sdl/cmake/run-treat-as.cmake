# SPDX-License-Identifier: AGPL-3.0-only
#
# `--treat-as WORD`, over the disk make_smoke_disk built: a program no
# edition names, loaded as one that has a Sound Blaster and a speed of its
# own and that reads no configuration file. What only the whole host can
# show is that the facts reached the machine, that the run says loudly it
# is standing in for another file, and that nothing of it is there without
# the flag.

if(NOT HOST OR NOT DISK)
  message(FATAL_ERROR "run-treat-as.cmake needs -DHOST= and -DDISK=")
endif()

function(run_host)
  execute_process(
    COMMAND "${HOST}" --no-config "${DISK}" HELLO.EXE ${ARGN}
    RESULT_VARIABLE code
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err)
  set(code "${code}" PARENT_SCOPE)
  set(out "${out}" PARENT_SCOPE)
  set(err "${err}" PARENT_SCOPE)
endfunction()

run_host(--headless --treat-as tithe --save-layer)
if(NOT code EQUAL 7 OR NOT out MATCHES "amberfolio host says hello")
  message(FATAL_ERROR
    "the program did not run as itself: '${code}'.\n"
    "stdout: ${out}\nstderr: ${err}")
endif()
foreach(expected
    "TREATED AS tithe \\(The Candle Tithe\\), WHICH IT IS NOT"
    "HELLO.EXE has sha256 [0-9a-f]+"
    "edition The Candle Tithe"
    "speed 386 "
    "a Sound Blaster at 220h"
    "save-layer none - this program has no configuration file")
  if(NOT err MATCHES "${expected}")
    message(FATAL_ERROR "nothing said '${expected}'.\nstderr: ${err}")
  endif()
endforeach()

# Without it the program is what its bytes are, which is nothing known.
run_host(--headless)
if(NOT code EQUAL 7 OR NOT err MATCHES "edition unrecognized")
  message(FATAL_ERROR
    "without --treat-as the program should be unrecognized: '${code}'.\n"
    "stderr: ${err}")
endif()
if(err MATCHES "TREATED AS|Sound Blaster|speed 386")
  message(FATAL_ERROR "without --treat-as something of it is left.\n${err}")
endif()

# A recording has no line for it, so neither end of one takes it.
foreach(flag --record --replay)
  run_host(--headless --treat-as tithe ${flag} "${DISK}/none.rec")
  if(code EQUAL 0 OR NOT err MATCHES "--treat-as cannot be given with")
    message(FATAL_ERROR
      "--treat-as was taken beside ${flag}: '${code}'.\nstderr: ${err}")
  endif()
  if(EXISTS "${DISK}/none.rec")
    message(FATAL_ERROR "a refused command line wrote ${DISK}/none.rec")
  endif()
endforeach()

message(STATUS
  "sdl host treat-as: that edition's card and speed, loudly, and neither"
  " without it")
