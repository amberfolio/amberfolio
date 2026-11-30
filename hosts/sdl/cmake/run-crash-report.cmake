# SPDX-License-Identifier: AGPL-3.0-only
#
# Runs the program make_crash.cpp builds, which installs this host's
# crash report and then writes through a null pointer, and reads what it
# said before it went (#654).
#
# A script rather than a bare add_test because three things are claimed
# and a regular expression property can hold one: the fault is named with
# what it was doing and where, the stack under it is given as module and
# offset, and the process still ends the way the fault ends it -- the
# report is said on the way out and changes nothing about the way.

if(NOT PROBE)
  message(FATAL_ERROR "run-crash-report.cmake needs -DPROBE=")
endif()

execute_process(
  COMMAND "${PROBE}"
  RESULT_VARIABLE code
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err)

if(code EQUAL 0)
  message(FATAL_ERROR
    "a write through a null pointer ended with exit 0.\nstderr: ${err}")
endif()

if(NOT err MATCHES
   "amberfolio: crashed: access violation writing 0x0000000000000000 \\(0xC0000005\\)")
  message(FATAL_ERROR
    "the fault was not said (exit '${code}').\nstderr: ${err}")
endif()

if(NOT err MATCHES
   "amberfolio: crashed:   #0 amberfolio-sdl-crash-probe[.]exe[+]0x")
  message(FATAL_ERROR
    "the frame that faulted was not said (exit '${code}').\nstderr: ${err}")
endif()

message(STATUS "sdl host crash report: said the fault and its stack")
