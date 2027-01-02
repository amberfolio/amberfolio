# SPDX-License-Identifier: AGPL-3.0-only
#
# amberfolio-core — the emulator library.
#
# Freestanding in the sense PLAN.md §4 means it: no host dependencies. It
# links nothing but our own compile-flag interface targets, and that rule is
# the point of this file. Everything the machine needs from the outside
# world arrives through the narrow platform interface the hosts implement.
#
# M0 content was a placeholder: a version symbol and the C ABI shim that
# exposes it to a non-C++ host. M1 adds the first real component, the 8086
# interpreter, under src/cpu with its headers in include/amberfolio/cpu.
# M2 adds the machine around it, under src/machine — the memory map, the
# port map, the device contract and the wiring that holds them together.

configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/include/amberfolio/version.h.in"
  "${CMAKE_CURRENT_BINARY_DIR}/include/amberfolio/version.h"
  @ONLY)

add_library(amberfolio-core STATIC
  src/abi.cpp
  src/cpu/alu.cpp
  src/cpu/decoder.cpp
  src/cpu/dispatch.cpp
  src/cpu/instructions/add.cpp
  src/cpu/instructions/address.cpp
  src/cpu/instructions/bcd.cpp
  src/cpu/instructions/call.cpp
  src/cpu/instructions/div.cpp
  src/cpu/instructions/incdec.cpp
  src/cpu/instructions/interrupt.cpp
  src/cpu/instructions/jump.cpp
  src/cpu/instructions/logic.cpp
  src/cpu/instructions/misc.cpp
  src/cpu/instructions/mov.cpp
  src/cpu/instructions/mul.cpp
  src/cpu/instructions/shift.cpp
  src/cpu/instructions/stack.cpp
  src/cpu/instructions/string.cpp
  src/cpu/instructions/sub.cpp
  src/cpu/interrupts.cpp
  src/cpu/processor.cpp
  src/machine/adlib.cpp
  src/machine/attention.cpp
  src/machine/automap.cpp
  src/machine/automap_draw.cpp
  src/machine/automap_faces.cpp
  src/machine/automap_overland.cpp
  src/machine/dark_queen_map.cpp
  src/machine/dark_queen_pointer.cpp
  src/machine/dark_queen_scene.cpp
  src/machine/device.cpp
  src/machine/dma.cpp
  src/machine/dos.cpp
  src/machine/document.cpp
  src/machine/edition.cpp
  src/machine/ega.cpp
  src/machine/fanfare_score.cpp
  src/machine/fanfare_score_curse.cpp
  src/machine/fingerprint.cpp
  src/machine/font.cpp
  src/machine/glyph_pictures.cpp
  src/machine/int10.cpp
  src/machine/journal.cpp
  src/machine/journal_reader.cpp
  src/machine/keyboard.cpp
  src/machine/launch.cpp
  src/machine/loader.cpp
  src/machine/launcher_view.cpp
  src/machine/log.cpp
  src/machine/machine.cpp
  src/machine/memory_map.cpp
  src/machine/memory_vfs.cpp
  src/machine/mouse.cpp
  src/machine/opl2.cpp
  src/machine/overlay.cpp
  src/machine/pic.cpp
  src/machine/pit.cpp
  src/machine/platform.cpp
  src/machine/port_map.cpp
  src/machine/process.cpp
  src/machine/presentation.cpp
  src/machine/program_profile.cpp
  src/machine/psg.cpp
  src/machine/renderer.cpp
  src/machine/replay.cpp
  src/machine/report.cpp
  src/machine/save_layer.cpp
  src/machine/scene.cpp
  src/machine/scheduler.cpp
  src/machine/screen_keyboard.cpp
  src/machine/screen_text.cpp
  src/machine/seam.cpp
  src/machine/seam_automap.cpp
  src/machine/seam_bar_keys.cpp
  src/machine/seam_hero_keys.cpp
  src/machine/seam_move_mode.cpp
  src/machine/seam_cheats.cpp
  src/machine/seam_code_wheel.cpp
  src/machine/seam_edit_keys.cpp
  src/machine/seam_dark_queen_automap.cpp
  src/machine/seam_dark_queen_blocks.cpp
  src/machine/seam_dark_queen_controls.cpp
  src/machine/seam_dark_queen_cheats.cpp
  src/machine/seam_dark_queen_font.cpp
  src/machine/seam_dark_queen_journal.cpp
  src/machine/seam_dark_queen_messages.cpp
  src/machine/seam_dark_queen_question.cpp
  src/machine/seam_dark_queen_story.cpp
  src/machine/seam_encamp_fix.cpp
  src/machine/seam_explored.cpp
  src/machine/seam_explored_sheets.cpp
  src/machine/seam_font.cpp
  src/machine/seam_journal.cpp
  src/machine/seam_list_arrows.cpp
  src/machine/seam_menu_cursor.cpp
  src/machine/seam_menu_letters.cpp
  src/machine/seam_quick_steps.cpp
  src/machine/seam_message_pause.cpp
  src/machine/seam_fanfare.cpp
  src/machine/seam_roster_fix.cpp
  src/machine/seam_timer_fix.cpp
  src/machine/seam_view.cpp
  src/machine/seam_tithe_automap.cpp
  src/machine/seam_tithe_font.cpp
  src/machine/seam_tithe_journal.cpp
  src/machine/seam_tithe_messages.cpp
  src/machine/seam_modern_controls.cpp
  src/machine/seam_select_yellow.cpp
  src/machine/seam_story_mode.cpp
  src/machine/story.cpp
  src/machine/stored_picture.cpp
  src/machine/street_backdrop.cpp
  src/machine/street_reader.cpp
  src/machine/street_view.cpp
  src/machine/street_walk.cpp
  src/machine/seam_table.cpp
  src/machine/seam_text_entry.cpp
  src/machine/seam_aim_watch.cpp
  src/machine/selection_margin.cpp
  src/machine/service_floor.cpp
  src/machine/sound_blaster.cpp
  src/machine/speaker.cpp
  src/machine/tandy_sound.cpp
  src/machine/state.cpp
  src/machine/text_face.cpp
  src/machine/tithe_map.cpp
  src/machine/tithe_scene.cpp
  src/machine/trace.cpp
  src/machine/vfs.cpp
  src/machine/view_program.cpp
  src/machine/wide_field.cpp
  src/sha256.cpp
  src/version.cpp)
add_library(amberfolio::core ALIAS amberfolio-core)

target_compile_features(amberfolio-core
  PUBLIC cxx_std_${AMBERFOLIO_CXX_STANDARD_EFFECTIVE})

target_include_directories(amberfolio-core PUBLIC
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>")

target_link_libraries(amberfolio-core PRIVATE amberfolio::warnings)
