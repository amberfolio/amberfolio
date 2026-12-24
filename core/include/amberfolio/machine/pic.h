// SPDX-License-Identifier: AGPL-3.0-only
//
// M2-D1 (#46): the minimal 8259A this machine needs — one controller, no
// slave, existing for exactly one reason: the timer interrupt
// service_floor.h already delivers has to come from somewhere. PLAN.md
// §3 does not name the 8259 at all; it is infrastructure the PIT's IRQ0
// needs, not a device the game family programs for its own sake the way
// it programs the PIT or the EGA.
//
// "Minimal" is a scope, not an excuse: what is here is exact. What is
// left out is left out because PLAN.md §3's discipline says an
// unimplemented register is a loud log line and a clean stop, never a
// silently faked answer — never because faking it looked cheaper.
//
//
// Why this is `pic::controller` and not `class pic`
// --------------------------------------------------
//
// service_floor.h already opened a namespace called `pic` for the two
// facts the default timer handler needed before this device existed —
// the command port and the EOI byte. A device class cannot share that
// name with the namespace it lives in, and the constants belong next to
// it rather than duplicated, so the class is `pic::controller` and this
// file reopens the same namespace to add it. `service_floor.cpp`'s
// `pic::master_command_port` and `pic::end_of_interrupt` are untouched.
//
//
// One controller, no slave, fixed priority
// ----------------------------------------
//
// A real AT wires two 8259As; the slave does not exist in this machine.
// Of this one's eight lines, IRQ0 is PIT channel 0's output edge (pit.h)
// and is on every machine. IRQ7 is the Sound Blaster's (sound_blaster.h)
// and is raised only where one is fitted. IRQ1, the keyboard, is unwired:
// keyboard input goes through the BIOS buffer (keyboard.h).
//
// Priority is the chip's default and only that: line 0 first, line 7
// last. A request goes out when no line of its own priority or higher is
// in service, and a plain EOI ends the highest one that is. No rotation,
// no special mask, no specific EOI.
//
//
// "In service" starts at hand-off, not at INTA
// --------------------------------------------
//
// A real 8259A sets its in-service bit at the processor's acknowledge
// cycle. `cpu::processor` does not announce that moment, so the bit is
// set when `raise_intr()` is called. Whether the vector has been taken
// since can still be asked (`intr_pending()`), and three things ask:
//
//   * a more urgent request takes the place of one handed over and not
//     yet taken, which goes back to waiting;
//   * an EOI is not for a line that was handed over and not yet taken: a
//     handler that ends its own line with interrupts off, while the timer
//     has asked, ends its own;
//   * masking a line, or its device lowering it, withdraws a request
//     nobody has taken.
//
// IRQ0 alone keeps the simpler rule it always had, where masking does not
// withdraw it and an EOI with nothing else in service ends it: a machine
// with only the timer behaves, and hashes, exactly as before there was a
// second line.
//
//
// The stock BIOS-shaped init sequence, and nothing else
// ---------------------------------------------------------
//
// A real ROM BIOS's POST programs the master 8259A once, at boot, before
// DOS or the game ever runs — and this machine has no ROM BIOS POST to
// run (service_floor.h lays the vector table down as data, not as 8086
// code). So the ICW sequence below has to come from the emulated
// program itself, or nothing ever leaves `init_state::uninitialized` and
// IRQ0 is never deliverable. Real DOS-era software occasionally does
// reprogram the master 8259A defensively — which is the whole reason
// this has to parse an incoming ICW sequence rather than assume one.
//
// "Stock BIOS-shaped" names the literal historical sequence: cascade
// mode with an ICW4 to follow (`icw1_edge_cascade_icw4`, 11h), vector
// base 8 (`expected_vector_base`), an ICW3 (unused — there is no slave,
// but a real BIOS sends one because it does not know that, and this
// controller consumes and ignores it rather than refuse a byte that
// changes nothing observable), and ICW4 selecting 8086 mode and nothing
// else (`icw4_8086_mode`, 01h). `icw1_edge_single_icw4` (13h) is accepted
// too — single/no-slave mode skips the ICW3 step — because it says the
// identical thing about this controller's own one IRQ line; a real dual-
// chip PC never sends it, so it exists here mainly for a test that wants
// the shorter sequence.
//
// Every other ICW1 bit is decoded rather than compared byte-for-byte
// (LTIM, SNGL, IC4), because those bits really are the ones an 8086-mode
// PC cares about and the rest — the interrupt-vector-address bits that
// only mean anything in 8080/8085 mode — are documented don't-cares.
// Comparing the whole byte against a fixed constant would make this
// controller reject a real BIOS's exact bytes for reasons that have
// nothing to do with what it can and cannot do.
//
// What gets rejected, always with `report_fault()` (device.h, #65) and
// never with an invented answer: level-triggered mode (`LTIM=1` — the
// PC wires edge-triggered), no ICW4 (`IC4=0` — this controller only
// understands 8086 mode, which ICW4 is what selects), a vector base
// other than 8, an ICW4 that asks for auto-EOI, buffered mode or special
// fully-nested mode (this controller answers to a plain EOI and nothing
// fancier), the 8254 read-back command (SC=11 on OCW3 addressing — this
// is an 8253-family machine, PLAN.md §3), any OCW2 other than
// non-specific EOI (rotation and specific EOI are the "no priority
// rotation" half of scope), and any OCW3 (status/poll reads of IRR or
// ISR — nothing in this project's plan reads them).
//
//
// What is deliberately not here
// ------------------------------
//
// IRQ1 and the slave controller: see above. Priority rotation, the
// special mask mode, and a read of IRR/ISR through OCW3: nothing in the
// plan needs them. Nor the spurious IRQ7 a real chip answers with when a
// line drops between the request and the acknowledge: here the request is
// simply withdrawn.

#pragma once

#include <cstdint>
#include <span>

#include "amberfolio/machine/device.h"
#include "amberfolio/machine/service_floor.h"

namespace amberfolio::machine {

class machine;

namespace pic {

// master_command_port (20h) and end_of_interrupt (20h) already live here,
// added by service_floor.h for the default timer handler's EOI write.

/// The data/mask port, 21h — ICW2 through ICW4 arrive here during init,
/// and OCW1 (the mask register) after it.
inline constexpr std::uint16_t data_port = 0x21;

/// ICW1 with SNGL=0 (cascade — the real, historical PC/AT master byte)
/// and ICW1 with SNGL=1 (single — the identical statement about this
/// controller's own one IRQ line, without the unused ICW3 step). Both
/// select edge-triggered mode and "ICW4 will follow," which this
/// controller requires either way.
inline constexpr std::uint8_t icw1_edge_cascade_icw4 = 0x11;
inline constexpr std::uint8_t icw1_edge_single_icw4 = 0x13;

/// The only ICW2 (vector base) this controller accepts — IRQ0 lands on
/// vector 8, `service::timer_vector` (service_floor.h).
inline constexpr std::uint8_t expected_vector_base = 0x08;

/// The only ICW4 this controller accepts: 8086/88 mode, normal EOI,
/// non-buffered, not specially nested. Nothing else in this five-bit
/// register is supported.
inline constexpr std::uint8_t icw4_8086_mode = 0x01;

/// The 8259A at 20h-21h, minimal on purpose (this file's top comment).
/// Eight request lines at fixed priority, an init state machine that
/// accepts the stock BIOS-shaped ICW sequence and nothing else, and a mask
/// register that is exactly what OCW1 makes it.
class controller final : public device {
 public:
  /// `box` must outlive this. Not the fault channel — that is
  /// `report_fault()`, device.h's own door (#65) — but the processor's
  /// `raise_intr()`, for delivering a request.
  explicit controller(machine& box) noexcept;

  static constexpr port_range port_window{.first = master_command_port,
                                          .last = data_port};

  [[nodiscard]] claims claimed() const noexcept override {
    return {.ports = std::span(&port_window, 1)};
  }

  void reset() override;
  void save_state(state_sink& out) const override;

  [[nodiscard]] std::uint8_t read_port(std::uint16_t port) override;
  void write_port(std::uint16_t port, std::uint8_t value) override;

  /// PIT channel 0's output edge (pit.h): IRQ0 requested. Delivered
  /// immediately if the controller is initialized, IRQ0 is unmasked and
  /// nothing is already in service; otherwise the request waits — in
  /// IMR's shadow until unmasked, or behind ISR until the handler's EOI
  /// — for `try_deliver()` to find it later. Never queues more than one
  /// outstanding request, which is what the real chip's one IRR bit
  /// does too.
  void raise_irq0() noexcept { raise(0); }

  /// A rising edge on request line `line`, 0 to 7: the same bargain as
  /// `raise_irq0()`, at that line's priority.
  void raise(unsigned line) noexcept;

  /// Line `line` went low again before anybody took the request, because
  /// the program acknowledged the device some other way: a request still
  /// waiting is forgotten. One already taken is not affected.
  void lower(unsigned line) noexcept;

 private:
  enum class init_state : std::uint8_t {
    /// No ICW1 has ever arrived. A line can be raised (pit.h does not
    /// know or care whether the controller is ready) but nothing is ever
    /// delivered from here.
    uninitialized,
    expect_icw2,
    /// Only reached when ICW1 selected cascade mode (SNGL=0) — see
    /// `icw1_edge_cascade_icw4` above.
    expect_icw3,
    expect_icw4,
    /// The steady state: 20h takes OCW2 (EOI), 21h takes OCW1 (the
    /// mask), and requests can be delivered.
    ready,
  };

  /// 20h with bit 4 set: ICW1, which can restart initialization at any
  /// time — the same thing a real 8259A does, and the reason this is not
  /// folded into `write_port`'s ordinary dispatch.
  void begin_init(std::uint8_t icw1) noexcept;

  /// 21h, whatever the current init state makes of it: ICW2, ICW3,
  /// ICW4, or — once `ready` — a plain OCW1 mask write.
  void write_data(std::uint8_t value) noexcept;

  /// IRR/ISR/IMR resolved into "does a request go out right now": only
  /// once, on whichever of raise()/EOI/unmask/ICW4-completion could have
  /// changed the answer, never polled.
  void try_deliver() noexcept;

  /// The line handed to the processor and not yet taken, as its bit, or 0.
  [[nodiscard]] std::uint8_t handed_over() const noexcept;

  /// Take back what was handed over: the processor never sees it. The
  /// caller says what becomes of the request.
  void withdraw(std::uint8_t bit) noexcept;

  /// A non-specific EOI.
  void end_interrupt() noexcept;

  machine* box_;
  init_state state_{init_state::uninitialized};

  /// Set from ICW1's SNGL bit, consulted once — when the following ICW2
  /// write completes, to know whether an ICW3 is still owed before ICW4.
  bool expects_icw3_{false};

  std::uint8_t vector_base_{0};

  /// OCW1: the mask register, a bit a line.
  std::uint8_t imr_{0};

  /// IRR and ISR, a bit a line.
  std::uint8_t irr_{0};
  std::uint8_t isr_{0};
};

}  // namespace pic
}  // namespace amberfolio::machine
