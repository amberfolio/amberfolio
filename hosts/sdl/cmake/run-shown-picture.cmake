# SPDX-License-Identifier: AGPL-3.0-only
#
# The picture this host shows (#718, #719), over the demo disk: the two seams
# about it are on in a run with a window that said nothing, off where nobody
# looks and where they were turned off, and the machine's own frame is the
# same file either way.
#
# They are facts about one of the games, so the demo program is loaded as
# that one (`--treat-as`). What its picture is *of* is nothing either seam
# knows, which is enough here: the picture is 424 across and the frame, which
# has no border, stands in the middle of it.
#
# The drivers are run-verify-program.cmake's, and its reasons.

if(NOT HOST OR NOT DISK OR NOT SCRATCH)
  message(FATAL_ERROR
    "run-shown-picture.cmake needs -DHOST=, -DDISK= and -DSCRATCH=")
endif()

set(ENV{SDL_VIDEODRIVER} "dummy")
set(ENV{SDL_AUDIODRIVER} "dummy")
set(ENV{SDL_RENDER_DRIVER} "software")

set(dir "${SCRATCH}/shown-picture")
file(REMOVE_RECURSE "${dir}")
file(MAKE_DIRECTORY "${dir}")

function(run_host)
  execute_process(
    COMMAND "${HOST}" "${DISK}" DEMO.EXE --treat-as pool --until 500000
      --wall none ${ARGN}
    RESULT_VARIABLE code
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err)
  if(NOT code EQUAL 1 AND NOT code EQUAL 0)
    message(FATAL_ERROR
      "the run ended with '${code}'.\nstdout: ${out}\nstderr: ${err}")
  endif()
  set(err "${err}" PARENT_SCOPE)
endfunction()

function(expect_size file size)
  if(NOT EXISTS "${dir}/${file}")
    message(FATAL_ERROR "no ${file} was written.\n${err}")
  endif()
  file(READ "${dir}/${file}" header LIMIT 15)
  if(NOT header MATCHES "^P6\n${size}\n255\n")
    message(FATAL_ERROR "${file} is not ${size}.\n${err}")
  endif()
endfunction()

function(expect_said)
  foreach(expected IN LISTS ARGN)
    if(NOT err MATCHES "${expected}")
      message(FATAL_ERROR "nothing said '${expected}'.\nstderr: ${err}")
    endif()
  endforeach()
endfunction()

# Nobody said anything about either, and both are on. The window is 200 lines
# over 480, which is no whole number, and `--verify` still has an answer for
# every pixel of it.
run_host(--no-config --scale 2 --verify --dump "${dir}/on" --dump-every 10)
expect_said("seam smooth-view on" "seam widescreen on" "verify OK"
  "mismatched pixels 0" "dump shown=.*on\\.shown\\.ppm size=848x480")
expect_size(on.ppm "320 200")
expect_size(on-000010.ppm "320 200")
expect_size(on.shown.ppm "848 480")
expect_size(on-000010.shown.ppm "848 480")
if(err MATCHES "more than this display has room for")
  message(FATAL_ERROR "a window that fits was made smaller.\n${err}")
endif()

# A window larger than the display is the largest whole scale that fits, and
# says so once. The dummy driver's display is 1024 by 768.
run_host(--no-config --scale 6 --verify)
expect_said("--scale 6 is a window of 2544x1440, more than this display has"
  "it is 848x480" "verify OK" "mismatched pixels 0")

# Turned off for a run, by the flag.
run_host(--no-config --scale 2 --verify --dump "${dir}/off"
  --no-seam widescreen --no-seam smooth-view)
expect_said("verify OK" "mismatched pixels 0")
if(err MATCHES "seam (smooth-view|widescreen) on")
  message(FATAL_ERROR "--no-seam left one on.\n${err}")
endif()
if(EXISTS "${dir}/off.shown.ppm")
  message(FATAL_ERROR "a second picture where the frame is what was shown")
endif()
file(SHA256 "${dir}/on.ppm" with)
file(SHA256 "${dir}/off.ppm" without)
if(NOT with STREQUAL without)
  message(FATAL_ERROR "the machine's frame is another one with the two on")
endif()

# And by the file, one of them, as the panel writes it. An earlier version's
# file says nothing about either.
file(WRITE "${dir}/config.txt"
  "amberfolio-config 5\nseam-off widescreen\nsave-sidecars off\n")
run_host(--config "${dir}/config.txt" --scale 2 --verify)
expect_said("seam smooth-view on" "verify OK")
if(err MATCHES "seam widescreen on")
  message(FATAL_ERROR "a remembered seam-off was not kept.\n${err}")
endif()
file(WRITE "${dir}/config.txt"
  "amberfolio-config 4\nsave-sidecars off\nscale 2\n")
run_host(--config "${dir}/config.txt")
expect_said("seam smooth-view on" "seam widescreen on")

# Nobody is looking at a headless run, and there either is on only by name.
run_host(--no-config --headless --dump "${dir}/headless")
if(err MATCHES "seam (smooth-view|widescreen) on" OR
    EXISTS "${dir}/headless.shown.ppm")
  message(FATAL_ERROR "a headless run turned one on by itself.\n${err}")
endif()
run_host(--no-config --headless --scale 1 --seam widescreen
  --dump "${dir}/named")
expect_size(named.ppm "320 200")
expect_size(named.shown.ppm "424 240")

message(STATUS
  "sdl host picture: 16:9 where somebody looks and did not say no, and the"
  " machine's frame as it was")
