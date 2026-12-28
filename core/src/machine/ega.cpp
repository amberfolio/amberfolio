// SPDX-License-Identifier: AGPL-3.0-only
//
// ega.h has the design; this is the pipeline itself, walked stage by
// stage so a future reader can check the order against real hardware
// without a manual open beside them.

#include "amberfolio/machine/ega.h"

#include <bit>
#include <cstdint>

#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/state.h"

namespace amberfolio::machine {
namespace {

/// The function-select field of the Data Rotate register, applied between
/// this write's per-plane source and that plane's latch. 0 is "replace" —
/// the source stands as computed, the latch contributes nothing — because
/// on real hardware this is a 4-way mux with AND/OR/XOR as the other
/// three positions, not a fifth operation bolted on.
[[nodiscard]] std::uint8_t apply_function(unsigned function_select,
                                          std::uint8_t source,
                                          std::uint8_t latch) noexcept {
  switch (function_select) {
    case 1:
      return static_cast<std::uint8_t>(source & latch);
    case 2:
      return static_cast<std::uint8_t>(source | latch);
    case 3:
      return static_cast<std::uint8_t>(source ^ latch);
    default:
      return source;
  }
}

}  // namespace

claims ega::claimed() const noexcept {
  return {.memory = windows_, .ports = ports_};
}

void ega::reset() {
  // Registers, latches and the halt record go back to power-on state.
  // The planes do not — see ega.h's "Reset" section for why that split is
  // deliberate rather than an oversight.
  seq_index_ = 0;
  seq_regs_.fill(0);

  gc_index_ = 0;
  set_reset_ = 0;
  enable_set_reset_ = 0;
  color_compare_ = 0;
  data_rotate_ = 0;
  read_map_select_ = 0;
  mode_ = 0;
  misc_ = 0;
  color_dont_care_ = 0;
  bit_mask_ = 0xFF;

  attr_index_ = 0;
  attr_expect_data_ = false;
  palette_.fill(0);
  overscan_ = 0;

  latches_.fill(0);
  halt_ = {};

  dac_ = power_on_dac();
  vga_awake_ = false;

  crtc_ = {};
}

void ega::save_state(state_sink& out) const {
  // Registers first, planes last: the order a reader of a divergence
  // would want them in, and the order reset() puts them back.
  out.u8(seq_index_);
  for (const std::uint8_t reg : seq_regs_) {
    out.u8(reg);
  }
  out.u8(gc_index_);
  out.u8(set_reset_);
  out.u8(enable_set_reset_);
  out.u8(color_compare_);
  out.u8(data_rotate_);
  out.u8(read_map_select_);
  out.u8(mode_);
  out.u8(misc_);
  out.u8(color_dont_care_);
  out.u8(bit_mask_);
  out.u8(attr_index_);
  out.flag(attr_expect_data_);
  for (const std::uint8_t reg : palette_) {
    out.u8(reg);
  }
  out.u8(overscan_);
  for (const std::uint8_t latch : latches_) {
    out.u8(latch);
  }
  out.u8(static_cast<std::uint8_t>(halt_.reason));
  out.u16(halt_.port);
  out.u8(halt_.value);
  for (const auto& plane : planes_) {
    out.bytes(plane);
  }
  // An EGA's bytes, for as long as it is only an EGA.
  if (vga_awake_) {
    for (const auto& color : dac_.colors) {
      out.bytes(color);
    }
    out.u8(dac_.mask);
    out.u8(dac_.index);
    out.u8(dac_.channel);
    out.u8(static_cast<std::uint8_t>(dac_.direction));
  }
  if (crtc_moved()) {
    out.u8(crtc_.index);
    out.u8(crtc_.start_high);
    out.u8(crtc_.start_low);
    out.u8(crtc_.underline);
    out.u8(crtc_.mode);
  }
}

std::uint8_t ega::read_memory(std::uint32_t address) {
  if (halted()) {
    return open_bus_value;
  }
  const auto offset = static_cast<std::uint16_t>(address - vram_window.first);
  if (chained()) {
    // The latches fill as in any read; the plane is the address's.
    static_cast<void>(read_pixel(offset & 0xFFFCU));
    return latches_[offset & 3U];
  }
  return read_pixel(offset);
}

void ega::write_memory(std::uint32_t address, std::uint8_t value) {
  if (halted()) {
    return;
  }
  const auto offset = static_cast<std::uint16_t>(address - vram_window.first);
  if (chained()) {
    const auto plane = static_cast<std::uint8_t>(1U << (offset & 3U));
    write_pixel(offset & 0xFFFCU, value,
                static_cast<std::uint8_t>(map_mask() & plane));
    return;
  }
  write_pixel(offset, value, map_mask());
}

std::uint8_t ega::read_port(std::uint16_t port) {
  if (halted()) {
    return open_bus_value;
  }
  switch (port) {
    case sequencer_index_port:
      return seq_index_;
    case sequencer_data_port:
      return read_sequencer_data();
    case graphics_index_port:
      return gc_index_;
    case graphics_data_port:
      return read_graphics_data();
    case attribute_port:
      // Real hardware's answer here is the index register, with a bit
      // this subset does not track (the palette address source). Nothing
      // in v1's scope reads it back; the index is the honest half.
      return attr_index_;
    case attribute_data_read_port:
      return read_attribute_data();
    case dac_mask_port:
    case dac_read_index_port:
    case dac_write_index_port:
    case dac_data_port:
      return read_dac(port);
    case crtc_index_port:
    case crtc_data_port:
      return read_crtc(port);
    case status_port:
      // The flip-flop reset ega.h's top comment describes, and the two
      // timing bits, computed from where the beam is at this instant of
      // virtual time (ega.h, "The raster").
      attr_expect_data_ = false;
      return status_byte();
    default:
      // machine::read_port8 only ever calls this with a port from
      // claimed().ports (device.h), so this is unreachable in practice —
      // open bus is the honest answer if it is ever reached anyway.
      return open_bus_value;
  }
}

void ega::write_port(std::uint16_t port, std::uint8_t value) {
  if (halted()) {
    return;
  }
  switch (port) {
    case sequencer_index_port:
      seq_index_ = value;
      return;
    case sequencer_data_port:
      write_sequencer_data(value);
      return;
    case graphics_index_port:
      gc_index_ = value;
      return;
    case graphics_data_port:
      write_graphics_data(value);
      return;
    case attribute_port:
      write_attribute_port(value);
      return;
    case dac_mask_port:
    case dac_read_index_port:
    case dac_write_index_port:
    case dac_data_port:
      write_dac(port, value);
      return;
    case crtc_index_port:
    case crtc_data_port:
      write_crtc(port, value);
      return;
    default:
      // Covers 3C1h and 3DAh along with every other unclaimed value: 3C1h
      // is documented read-only on real hardware, and a write to the
      // status port at 3DAh (a read-only register on this subset — the
      // Feature Control register some clones put on the same address is
      // out of scope) means nothing here. Neither is a program asking for
      // a register this device does not have — it is a program writing
      // where nothing reads — so this is silence, not a refusal, and the
      // same silence the port map's own default already is.
      return;
  }
}

// --- The write pipeline --------------------------------------------------
//
// CPU byte -> rotate -> set/reset substitution -> ALU op against the
// latches -> bit-mask select -> map-mask gate -> planes. Every stage is
// named in ega.h; this is the same order, as code, with the hardware
// reasoning kept next to the line it explains rather than gathered above
// it — the point being that reading this function top to bottom *is*
// checking the order.

void ega::write_pixel(std::uint16_t offset, std::uint8_t cpu_byte,
                      std::uint8_t map) {
  const unsigned write_mode = mode_ & 0x03u;

  // Write mode 1: the latch content goes straight to the planes the map
  // mask selects. Nothing above this line in the pipeline runs — the CPU
  // byte is not even read — which is the whole point of the mode: it is
  // how a VRAM-to-VRAM block copy replays a byte that was already loaded
  // into the latches by a prior read at the source address.
  if (write_mode == 1) {
    for (unsigned plane = 0; plane < plane_count; ++plane) {
      if (((map >> plane) & 1u) != 0) {
        planes_[plane][offset] = latches_[plane];
      }
    }
    return;
  }

  // Rotate: unconditional, on the raw CPU byte, before any plane has been
  // considered. The real rotator sits on the CPU data bus itself, ahead
  // of the four-way plane split, so every plane that ends up using the
  // rotated byte (rather than a set/reset substitution) sees the same
  // rotated value.
  const unsigned rotate_count = data_rotate_ & 0x07u;
  const unsigned function_select = (data_rotate_ >> 3u) & 0x03u;
  const std::uint8_t rotated =
      std::rotr(cpu_byte, static_cast<int>(rotate_count));

  for (unsigned plane = 0; plane < plane_count; ++plane) {
    // The plane's source. Write mode 2 expands CPU bit n across plane n,
    // on every plane, whatever Enable Set/Reset says: the set/reset
    // registers belong to write mode 0 alone (ega.h). In write mode 0
    // Enable Set/Reset is a per-plane 2-to-1 mux between the rotated CPU
    // byte and the Set/Reset register's bit, expanded.
    std::uint8_t source;
    if (write_mode == 2) {
      source = ((cpu_byte >> plane) & 1u) != 0 ? std::uint8_t{0xFF}
                                               : std::uint8_t{0x00};
    } else if (((enable_set_reset_ >> plane) & 1u) != 0) {
      source = ((set_reset_ >> plane) & 1u) != 0 ? std::uint8_t{0xFF}
                                                 : std::uint8_t{0x00};
    } else {
      source = rotated;
    }

    // ALU: source against this plane's latch, under the function select.
    const std::uint8_t combined =
        apply_function(function_select, source, latches_[plane]);

    // Bit mask: a 1 bit takes the ALU's answer, a 0 bit keeps the latch's
    // own bit untouched — the reason this is its own stage rather than
    // folded into the ALU step above is exactly that it can override the
    // ALU's answer per bit, which no single ALU function can express.
    const auto kept = static_cast<std::uint8_t>(~bit_mask_);
    const auto result = static_cast<std::uint8_t>((combined & bit_mask_) |
                                                  (latches_[plane] & kept));

    // Map mask: the last stage, and it gates the whole plane rather than
    // a bit within it — a plane the map mask excludes is untouched by
    // this write regardless of what the first four stages computed.
    if (((map >> plane) & 1u) != 0) {
      planes_[plane][offset] = result;
    }
  }
}

std::uint8_t ega::read_pixel(std::uint16_t offset) {
  // Every CPU read loads all four latches, whatever the read mode — the
  // read mode only decides what the CPU sees back, not what the latches
  // hold afterward.
  for (unsigned plane = 0; plane < plane_count; ++plane) {
    latches_[plane] = planes_[plane][offset];
  }

  const bool read_mode_1 = ((mode_ >> 3u) & 1u) != 0;
  if (!read_mode_1) {
    return latches_[read_map_select_ & 0x03u];
  }
  return color_compare_result();
}

std::uint8_t ega::color_compare_result() const noexcept {
  std::uint8_t result = 0;
  for (unsigned bit = 0; bit < 8u; ++bit) {
    bool match = true;
    for (unsigned plane = 0; plane < plane_count; ++plane) {
      // Color Don't Care: 1 means this plane counts toward the match —
      // the register's name reads backwards from what the bit does. See
      // ega.h.
      const bool cares = ((color_dont_care_ >> plane) & 1u) != 0;
      if (!cares) {
        continue;
      }
      const bool plane_bit = ((latches_[plane] >> bit) & 1u) != 0;
      const bool want_bit = ((color_compare_ >> plane) & 1u) != 0;
      if (plane_bit != want_bit) {
        match = false;
        break;
      }
    }
    if (match) {
      result = static_cast<std::uint8_t>(result | (1u << bit));
    }
  }
  return result;
}

// --- Register plumbing ----------------------------------------------------

void ega::write_sequencer_data(std::uint8_t value) {
  if (seq_index_ >= sequencer_register_count) {
    halt_now(halt_reason::sequencer_index, sequencer_data_port, seq_index_);
    return;
  }
  seq_regs_[seq_index_] = value;
  vga_awake_ = vga_awake_ || chained();
}

std::uint8_t ega::read_sequencer_data() {
  if (seq_index_ >= sequencer_register_count) {
    halt_now(halt_reason::sequencer_index, sequencer_data_port, seq_index_);
    return open_bus_value;
  }
  return seq_regs_[seq_index_];
}

void ega::write_graphics_data(std::uint8_t value) {
  if (gc_index_ >= gc_register_count) {
    halt_now(halt_reason::gc_index, graphics_data_port, gc_index_);
    return;
  }
  switch (gc_index_) {
    case 0:
      set_reset_ = value;
      return;
    case 1:
      enable_set_reset_ = value;
      return;
    case 2:
      color_compare_ = value;
      return;
    case 3:
      data_rotate_ = value;
      return;
    case 4:
      read_map_select_ = value;
      return;
    case 5:
      // Write modes 0-2 exist on an EGA; mode 3 is a VGA-only field value
      // this hardware never had. Caught here, at the point the program
      // asks for it, rather than lazily inside write_pixel().
      if ((value & 0x03u) == 0x03u) {
        halt_now(halt_reason::write_mode, graphics_data_port, value);
        return;
      }
      mode_ = value;
      return;
    case 6:
      misc_ = value;
      return;
    case 7:
      color_dont_care_ = value;
      return;
    case 8:
      bit_mask_ = value;
      return;
    default:
      return;  // Unreachable: guarded above.
  }
}

std::uint8_t ega::read_graphics_data() {
  if (gc_index_ >= gc_register_count) {
    halt_now(halt_reason::gc_index, graphics_data_port, gc_index_);
    return open_bus_value;
  }
  switch (gc_index_) {
    case 0:
      return set_reset_;
    case 1:
      return enable_set_reset_;
    case 2:
      return color_compare_;
    case 3:
      return data_rotate_;
    case 4:
      return read_map_select_;
    case 5:
      return mode_;
    case 6:
      return misc_;
    case 7:
      return color_dont_care_;
    case 8:
      return bit_mask_;
    default:
      return open_bus_value;  // Unreachable: guarded above.
  }
}

// --- Attribute controller (3C0h index+data / 3C1h data / 3DAh reset) -----
//
// See this file's top comment, "The attribute controller," for the
// flip-flop protocol this pair of functions implements.

void ega::write_attribute_port(std::uint8_t value) {
  if (!attr_expect_data_) {
    // The address register is five bits wide on real hardware (the sixth
    // bit of the byte selects the palette address source, which this
    // subset does not track); masking it here is the same hardware-width
    // truncation the map mask and the palette below apply to their own
    // registers, not a guess at what the program meant.
    attr_index_ = value & 0x1Fu;
    attr_expect_data_ = true;
    return;
  }
  attr_expect_data_ = false;

  if (attr_index_ < palette_register_count) {
    // 6-bit register; the top two bits of the byte the program wrote
    // never latch, which is what a real attribute controller does with
    // them.
    palette_[attr_index_] = value & 0x3Fu;
    return;
  }
  if (attr_index_ == attribute_overscan_index) {
    overscan_ = value & 0x3Fu;
    return;
  }
  halt_now(halt_reason::attribute_index, attribute_port, attr_index_);
}

std::uint8_t ega::read_attribute_data() {
  if (attr_index_ < palette_register_count) {
    return palette_[attr_index_];
  }
  if (attr_index_ == attribute_overscan_index) {
    return overscan_;
  }
  halt_now(halt_reason::attribute_index, attribute_data_read_port, attr_index_);
  return open_bus_value;
}

ega::dac_state ega::power_on_dac() noexcept {
  // The colours the video BIOS leaves for the sixteen-colour modes: an
  // EGA's sixty-four codes, as six-bit channels.
  dac_state dac;
  for (unsigned code = 0; code < ega_color_table.size(); ++code) {
    const rgb color = ega_color_table[code];
    dac.colors[code] = {static_cast<std::uint8_t>(color.red >> 2U),
                        static_cast<std::uint8_t>(color.green >> 2U),
                        static_cast<std::uint8_t>(color.blue >> 2U)};
  }
  return dac;
}

rgb ega::dac_color(std::uint8_t index) const noexcept {
  const auto widen = [](std::uint8_t six) {
    return static_cast<std::uint8_t>((six << 2U) | (six >> 4U));
  };
  const auto& color = dac_.colors[index & dac_.mask];
  return {.red = widen(color[0]),
          .green = widen(color[1]),
          .blue = widen(color[2])};
}

rgb ega::palette_color(unsigned index) const noexcept {
  const std::uint8_t code = palette_register(index);
  return vga_awake_ ? dac_color(code) : ega_color_table[code];
}

void ega::write_dac(std::uint16_t port, std::uint8_t value) noexcept {
  vga_awake_ = true;
  switch (port) {
    case dac_mask_port:
      dac_.mask = value;
      return;
    case dac_read_index_port:
    case dac_write_index_port:
      dac_.index = value;
      dac_.channel = 0;
      dac_.direction = port == dac_read_index_port ? dac_direction::read
                                                   : dac_direction::write;
      return;
    default:
      dac_.colors[dac_.index][dac_.channel] = value & 0x3FU;
      break;
  }
  if (++dac_.channel == 3) {
    dac_.channel = 0;
    ++dac_.index;
  }
}

std::uint8_t ega::read_dac(std::uint16_t port) noexcept {
  switch (port) {
    case dac_mask_port:
      return dac_.mask;
    case dac_read_index_port:
      return static_cast<std::uint8_t>(dac_.direction);
    case dac_write_index_port:
      return dac_.index;
    default:
      break;
  }
  const std::uint8_t value = dac_.colors[dac_.index][dac_.channel];
  vga_awake_ = true;  // The index moves, and that is state.
  if (++dac_.channel == 3) {
    dac_.channel = 0;
    ++dac_.index;
  }
  return value;
}

// --- The CRTC (3D4h index / 3D5h data) ----------------------------------

std::uint8_t* ega::crtc_register() noexcept {
  switch (crtc_.index) {
    case crtc_start_high_index:
      return &crtc_.start_high;
    case crtc_start_low_index:
      return &crtc_.start_low;
    case crtc_underline_index:
      return &crtc_.underline;
    case crtc_mode_index:
      return &crtc_.mode;
    default:
      return nullptr;
  }
}

void ega::write_crtc(std::uint16_t port, std::uint8_t value) {
  if (port == crtc_index_port) {
    crtc_.index = value;
  }
  std::uint8_t* const reg = crtc_register();
  if (reg == nullptr) {
    box_->notice_unclaimed_port_write(port, value);
    return;
  }
  if (port == crtc_index_port) {
    return;
  }
  *reg = value;

  // By bytes in either picture, or by doublewords in the one of 256
  // colours. The order a mode set writes these in never looks like
  // anything else on the way.
  const bool doubleword = (crtc_.underline & crtc_doubleword) != 0;
  const bool addressed =
      doubleword ? crtc_.index != crtc_underline_index || shows_256_colors()
                 : (crtc_.mode & crtc_byte_mode) != 0;
  if (!addressed || (crtc_.mode & crtc_own_rows) != crtc_own_rows) {
    halt_now(halt_reason::crtc_addressing, port, value);
  }
}

std::uint8_t ega::read_crtc(std::uint16_t port) {
  if (port == crtc_index_port) {
    return crtc_.index;
  }
  const std::uint8_t* const reg = crtc_register();
  if (reg == nullptr) {
    box_->notice_unclaimed_port_read(port);
    return open_bus_value;
  }
  return *reg;
}

void ega::halt_now(halt_reason reason, std::uint16_t port,
                   std::uint8_t value) noexcept {
  // A stop is an event, not a state to keep re-recording — the same
  // discipline machine::step() follows once the processor has stopped
  // (see tests/core/machine/machine_test.cpp,
  // machine_step.stays_stopped_and_stops_touching_anything).
  if (halted()) {
    return;
  }
  halt_ = {.reason = reason, .port = port, .value = value};

  // And out to the machine, which is what makes this a stop rather than
  // a device quietly going inert.
  //
  // When this device was written (#47) `device` had no channel back to
  // the machine, so the refusal could only be local: `halted()` went
  // true, later cycles answered open bus, and nothing said so. That was
  // weaker than CLAUDE.md's rule — "a loud log line and a clean stop" —
  // and it was filed as #65 rather than left in a comment. #46 built the
  // channel; this is the EGA joining it.
  //
  // Both records are kept, because they answer different questions.
  // `device_fault` carries what the machine needs to stop and report;
  // `halt_` names *which* register was refused, which a test reads back
  // and a human debugging a mode-set wants. Neither is derivable from
  // the other.
  report_fault(port, value);
}

std::uint8_t ega::status_byte() const noexcept {
  // Where in the frame, then which scan line, then how far along it —
  // one division each, all in 32 bits: `into_frame` is under 19,886 and
  // the widest product below is 19,886 * 455, about nine million.
  const auto into_frame =
      static_cast<std::uint32_t>(box_->time() % frame_period);

  const std::uint32_t scaled_line = into_frame * raster::scan_lines;
  const std::uint32_t line =
      scaled_line / static_cast<std::uint32_t>(frame_period);
  const std::uint32_t into_line =
      scaled_line % static_cast<std::uint32_t>(frame_period);

  if (line >= raster::displayed_scan_lines) {
    // Past the last displayed line: blanked, and reporting the retrace
    // the program is waiting for.
    return status_display_disabled | status_vertical_retrace;
  }

  // Inside a displayed line, `into_line` runs 0..frame_period-1 across
  // the whole line. Comparing it against the displayed fraction without
  // dividing keeps this exact.
  const bool displaying =
      into_line * raster::dots_per_line <
      raster::displayed_dots * static_cast<std::uint32_t>(frame_period);
  return displaying ? 0 : status_display_disabled;
}

}  // namespace amberfolio::machine
