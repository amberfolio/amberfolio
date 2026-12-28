// SPDX-License-Identifier: AGPL-3.0-only
//
// The service floor: the interrupt vector table, the BIOS data area, and
// the mechanism by which a native C++ handler answers an interrupt
// without the emulated program being able to tell.
//
// PLAN.md §3 says the thin DOS/BIOS layer under the game is provided by
// the emulator rather than emulated from a real ROM. This file is *how*.
// Every service M2 goes on to write — the INT 21h subset (M2-D7), the
// keyboard services (M2-D8), the INT 10h subset (M2-D3) — is a function
// installed here, so the shape of this mechanism is the shape of all of
// them.
//
// Note what this is not: it is not a seam. Seams are opt-in enhancements
// above the fidelity boundary, keyed by binary fingerprint and off by
// default (PLAN.md §5). This is the machine's own service floor, below
// that boundary and always present, because a PC without a BIOS is not a
// PC. Nothing here is toggleable and nothing here knows what program is
// running.
//
//
// The vector table is real memory
// -------------------------------
//
// Nothing about the IVT is virtual. At power-on the machine writes 256
// real four-byte far pointers at 0000:0000, and each of them points at a
// real address in the BIOS region. Interrupt delivery reads them with
// ordinary bus cycles and always has (cpu/interrupts.h): the CPU has no
// idea this layer exists.
//
// That is the whole reason it is done this way. Gold Box binaries hook
// vectors — the timer tick, the keyboard, INT 24h — and a program that
// stores four bytes at 0000:0070 has hooked INT 1Ch, full stop. There is
// no table of "vectors we own" to keep in step, no interception to
// disable, and no way for a hook to be half-applied: the native handler
// stops being reachable the instant the pointer stops pointing at it,
// *by construction*. An emulator that dispatched on the interrupt number
// instead would have to detect hooking, and detecting hooking is
// guessing.
//
// The rejected alternative was a magic opcode: put an illegal or
// otherwise reserved byte at the vector target and dispatch from the
// interpreter when it decodes one. It is cheaper — no CS compare at all
// — and it is wrong twice over. It puts a byte in memory that no real
// machine has, so a program that reads its own vector targets (which
// self-checking loaders of the era did) sees something impossible; and
// it makes the CPU know about the BIOS, which is the one thing the
// core/host split and cpu/bus.h have been careful about since M1.
//
//
// Callout by address
// ------------------
//
// Each vector points at its own one-byte stub in the BIOS region. The
// byte is 0xCF, IRET, and it is ours — written by this file, not copied
// from anything (the clean-content rule, CONTRIBUTING.md).
//
// The machine checks CS at every step boundary, before an instruction is
// fetched. That check is one comparison against a constant on the hot
// path; everything else — is the offset a stub, is a handler installed,
// which one — is inside a branch that is only taken when CS is already
// 0xF000, which nothing but a service call ever makes it. When it is a
// stub, the native handler runs and then the CPU executes the IRET byte
// itself.
//
// Letting the CPU do the return is the point. IRET pops IP, CS and FLAGS
// through the same stack code every other instruction uses, so the stack
// discipline and the restored flag word are the machine's real ones and
// not this layer's imitation of them. A handler that has to hand a flag
// back — DOS reports failure in CF — edits the flags *image on the
// stack* before returning (`set_caller_carry`), which is exactly what a
// handler written in 8086 would do and is why the offsets in
// `service::frame` are named rather than spelled 4 at the call sites.
//
//
// Vector to stub, stub to handler
// -------------------------------
//
// Both directions are arithmetic. Vector *n* gets the stub at
// `stub_base + n`, so a vector becomes an address with an add; an address
// becomes a slot index with a subtract and a range test
// (`service::stub_index`), and the slot holds the function pointer. No
// search, no allocation, nothing on the hot path but the CS compare that
// got us here. It also means the vector a stub belongs to is recoverable
// from the address alone, which is what lets an unimplemented service
// name itself in a log line.
//
// Past the 256 vector stubs sit a few *continuation* stubs. A native
// handler that has to let the emulated machine run and then carry on —
// the timer handler calls the user tick vector and then has an EOI left
// to send — claims one, sets IP to it and delivers the interrupt. The
// return address pushed is therefore the continuation, and when control
// comes back the second half of the handler runs there. It is the same
// thing a BIOS written in 8086 gets for free by having an instruction
// after its `INT 1Ch`; we need an address because our instructions are
// not in the emulated machine.
//
//
// Nothing is faked
// ----------------
//
// A vector with no handler installed still has a stub and still has an
// IVT entry — because a program is entitled to read one, and because
// "the vector points nowhere" is not a state a real machine has. What it
// does not have is a body: reaching it reports the interrupt number, AH
// and the caller's CS:IP, and stops the machine (PLAN.md §3). No
// IRET-and-hope. A service that silently returned would be discovered
// months later as a game that behaves subtly wrongly, which is the
// failure mode this project's discipline rule exists to prevent.
//
//
// Deliberately not here yet
// ------------------------
//
//   * **The character generator.** `reset()` copies font.h's table into
//     the BIOS region and points INT 43h and INT 1Fh at it, the way a
//     real self test leaves them. It is here rather than in the video
//     BIOS because it is memory this floor lays out, like the vectors
//     and the BDA, and because it has to be there before any program
//     runs whether or not INT 10h is ever installed.
//   * **The services themselves.** INT 21h is M2-D7, INT 10h is M2-D3.
//     The keyboard (INT 16h, the BDA buffer, Ctrl-Break) is M2-D8 and
//     lives in keyboard.h — its handlers are `provide()`d there rather
//     than here, but the addresses they maintain are laid out in this
//     file's `bda` namespace, alongside the timer's, because this is the
//     one home the BDA has. The default timer tick is the only handler
//     installed *by this file*, kept as the proof the mechanism works
//     end to end.
//   * **The PIC.** M2-D1 (#46). The timer handler ends with a real EOI
//     write to port 20h; with no controller attached the port map finds
//     nothing there and says so once, which is the honest answer and
//     needs no edit when the 8259 arrives to claim the port. Since M3
//     this file also *initializes* the controller, and the timer, at
//     power-on — see the `post` namespace below.
//   * **A chain into a service with a native body.** A handler that
//     hands control to another stub gets that stub dispatched in the same
//     step, up to `service::max_chain` deep; the loop is in
//     `machine::step()` and its termination is argued there.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "amberfolio/machine/diagnostics.h"

namespace amberfolio::machine {

class machine;
class service_floor;

/// A native service body: what runs when the program's interrupt reaches
/// our stub.
///
/// A plain function pointer, like `cpu::handler` and for the same reason
/// — core/ carries no `<functional>` and allocates nothing (PLAN.md §4).
/// The `service_floor` is the handler's whole world: through it the
/// machine, the processor, memory and the caller's stack frame. The
/// vector is passed as well so that one function can back several
/// vectors, which the DOS layer will want.
using service_handler = void (*)(service_floor& floor, std::uint8_t vector);

/// Where the service floor lives and how it is addressed. Constants
/// rather than members: they are facts about the machine's layout, and
/// the machine has exactly one layout.
namespace service {

/// The segment the stubs live in — the bottom of the BIOS region, which
/// memory_map.h reserves and backs as ROM. Nothing else in this machine
/// executes with CS here, which is what makes the step-boundary compare
/// against it both cheap and sufficient.
inline constexpr std::uint16_t stub_segment = 0xF000;

/// Offset of the first stub. The low page of the segment is left clear
/// so that F000:0000 — a plausible value for an uninitialized far
/// pointer — is not a valid stub address.
inline constexpr std::uint16_t stub_base = 0x0100;

/// One stub per interrupt vector. All 256 of them, including the ones no
/// service will ever back: a vector that points nowhere is not a state a
/// real machine has, and a program is entitled to read the entry.
inline constexpr unsigned vector_stubs = 256;

/// Continuation stubs, for handlers that resume after letting the
/// emulated machine run. One is used today (the timer's); eight leaves
/// the M2-D services room without making this a data structure.
inline constexpr unsigned continuation_stubs = 8;

inline constexpr unsigned stub_count = vector_stubs + continuation_stubs;

/// The byte every stub is made of: IRET. Ours, written here, not taken
/// from anywhere — see the clean-content rule in CONTRIBUTING.md.
inline constexpr std::uint8_t iret_opcode = 0xCF;

/// `stub_index`'s answer when the offset is not one of ours.
inline constexpr unsigned not_a_stub = stub_count;

/// Where a seam's call into the program returns to (M5-D4, #188).
///
/// A seam that calls one of the program's own routines has to hand it a
/// return address, and the address has to be one the seam engine can
/// recognise at a step boundary and nothing else will ever execute. This
/// is that address: an offset in the BIOS region, clear of the stubs
/// below it and the font above it, and named here because this file owns
/// the region's layout.
///
/// **It is an address and not a byte, and nothing is written here.** The
/// engine intercepts at the step boundary, which is before the
/// instruction at CS:IP is fetched, and puts the machine back the way the
/// program left it — so there is nothing for a byte to do.
///
/// An earlier cut of #188 left an IRET here as insurance, and it was
/// wrong for a reason worth keeping: the power-on image is *machine
/// state*, it is hashed, and a seam engine that wrote a byte into it
/// would have altered every run whether or not a seam was ever switched
/// on. The committed sessions said so within a minute. Insurance that
/// costs the fidelity invariant is not insurance; the batch's own step
/// budget is what catches a call that does not come back.
inline constexpr std::uint16_t call_return_offset = 0x0800;

/// Where the character generator is put, as an offset in `stub_segment`.
///
/// A real adapter keeps its font in ROM and this machine keeps its own
/// there too, for the reason font.h gives: a program is entitled to read
/// it, index it and pass its address on. The address is here rather than
/// in font.h because this file owns the BIOS region's layout — and it is
/// a whole 4 KiB clear of the stubs so neither can grow into the other
/// by accident.
inline constexpr std::uint16_t font_offset = 0x1000;

/// The stub address for `vector`, as an offset in `stub_segment`.
[[nodiscard]] constexpr std::uint16_t stub_offset(
    std::uint8_t vector) noexcept {
  return static_cast<std::uint16_t>(stub_base + static_cast<unsigned>(vector));
}

/// The stub address for continuation `slot`.
[[nodiscard]] constexpr std::uint16_t continuation_offset(
    unsigned slot) noexcept {
  return static_cast<std::uint16_t>(stub_base + vector_stubs + slot);
}

/// Which slot the stub at `offset` is, or `not_a_stub`. The other half
/// of the mapping, and the reason the hot path needs no search.
[[nodiscard]] constexpr unsigned stub_index(std::uint16_t offset) noexcept {
  const unsigned slot = static_cast<unsigned>(offset) - stub_base;
  return (offset >= stub_base && slot < stub_count) ? slot : not_a_stub;
}

/// How many stubs one step may dispatch. A handler that hands control to
/// another stub is dispatched again in the same step, because the second
/// stub's IRET would otherwise execute without its handler having run.
/// Two is the deepest anything goes today (the timer, into an unhooked
/// INT 1Ch); four is the bound, and it is a bound rather than a
/// correctness argument because a cycle between two handlers would
/// otherwise be an emulator hang instead of a bug report.
inline constexpr unsigned max_chain = 4;

/// The interrupt frame, as offsets from SP at the moment a stub is
/// reached. Delivery pushes FLAGS, then CS, then IP (cpu/interrupts.h),
/// so IP is on top and the flags image — the one a handler edits to
/// report CF to its caller — is six bytes down, at +4.
namespace frame {

inline constexpr std::uint16_t return_ip = 0;
inline constexpr std::uint16_t return_cs = 2;
inline constexpr std::uint16_t flags = 4;
inline constexpr std::uint16_t size = 6;

}  // namespace frame

/// The system timer interrupt: IRQ0 as the PC wires it, and the vector
/// this file's one real handler backs.
inline constexpr std::uint8_t timer_vector = 0x08;

/// The video BIOS: PLAN.md §3's INT 10h subset, "mode set, palette
/// register set" (M2-D3, #48, int10.h). Named here alongside
/// `timer_vector` because both are facts about which vector a service
/// answers, even though — unlike the timer — this file installs no
/// handler for it; `install_int10` does that from its own file.
inline constexpr std::uint8_t video_vector = 0x10;

/// The user tick vector the timer handler calls. Its default body is an
/// IRET and nothing else, which is what makes it the era's standard place
/// to hang a periodic routine — and Gold Box code does.
inline constexpr std::uint8_t user_tick_vector = 0x1C;

/// The BIOS time of day. AH=00h reads the tick count the timer handler
/// keeps at 40:6C into CX:DX, and reports and clears the midnight flag at
/// 40:70 in AL. A sound driver paces itself by it. AH=01h sets the count
/// from CX:DX and clears the flag, which is how a program that ran the
/// timer at a rate of its own puts the clock right as it leaves. Every
/// other AH is refused: this machine has no real-time clock behind 02h
/// and up.
inline constexpr std::uint8_t time_of_day_vector = 0x1A;

/// The mouse driver's vector.
///
/// **A machine with no mouse**, which is every machine unless a host
/// plugged one in (mouse.h): what is behind it is what DOS leaves behind
/// a vector no driver has taken, an `IRET`. A call comes back with every
/// register as it went, and that is the answer a program reads: AX still
/// 0000h after the reset, AH=00h, says no driver is installed. Not an
/// unimplemented service, because nothing is missing: a PC with no mouse
/// driver loaded answers exactly this. The machine says it once, as a
/// notice (`notice_kind::absent_driver_called`), so a log shows why a
/// program that asked for a mouse is being played from the keyboard.
///
/// **A machine with one** (#683): the driver, by the number in AX. These
/// are every function a program this machine runs has been seen to call,
/// and any other is refused as an unimplemented service is.
///
///   0000h  reset: AX=FFFFh, BX the button count; the cursor hidden,
///          centred, an arrow
///   0001h  show the cursor
///   0002h  hide the cursor
///   0003h  BX the buttons (bit 0 left, bit 1 right), CX and DX the
///          position on the 640x200 virtual screen
///   0004h  put the cursor at CX, DX
///   0007h  the least and the most X, in CX and DX
///   0008h  the least and the most Y
///   0009h  the graphics cursor: the hot spot in BX and CX, and at ES:DX
///          sixteen words of screen mask and sixteen of cursor mask
///   000Ch  call ES:DX for the events in CX (`mouse_event`)
///   000Fh  how far the pointer goes for a motion, in CX and DX. A hand
///          here says where the pointer is, so there is no motion for it
///          to scale, and it changes nothing
///   0021h  software reset: as 0000h
inline constexpr std::uint8_t mouse_vector = 0x33;

/// What AX is after a reset that found a driver.
inline constexpr std::uint16_t mouse_installed = 0xFFFF;

/// The continuation the default timer handler resumes at, once INT 1Ch
/// has returned. A constant rather than an allocation, so the address is
/// the same on both sides without either keeping state.
inline constexpr unsigned timer_continuation = 0;

/// And the one the mouse's interrupt resumes at, once the program's
/// handler has returned (function 000Ch above).
inline constexpr unsigned mouse_continuation = 2;

}  // namespace service

/// The BIOS data area at 0040:0000, and the fields in it this machine
/// maintains at their real addresses.
///
/// Real memory, again, and for the same reason: programs of the era read
/// it directly rather than paying for an INT, and one that reads the tick
/// count out of 40:6C must see the number the timer handler put there.
namespace bda {

inline constexpr std::uint16_t segment = 0x0040;

/// 256 bytes, 00400-004FF physical. Cleared and laid out at power-on,
/// which is what the real machine's self test does.
inline constexpr std::uint16_t size = 0x0100;

/// 40:10 — the equipment word INT 11h answers. Written only for a run a
/// batch file starts (process.h): the initial video mode is eighty
/// columns in colour, bits 4 and 5.
inline constexpr std::uint16_t equipment = 0x0010;
inline constexpr std::uint16_t equipment_word = 0x0020;

/// 40:13 — conventional memory in KiB, the number INT 12h reports. A
/// fact of the memory map (memory_map.h), so it is written from it.
inline constexpr std::uint16_t memory_size_kb = 0x0013;

// --- The video block --------------------------------------------------
//
// What the video BIOS keeps about the adapter, at the addresses a real
// BIOS keeps it (int10.h, #87). Programs of the era read every one of
// these directly instead of paying for an INT — 40:49 for "which mode am
// I in" and 40:4A for "how wide is the screen" especially — so they are
// real memory here for exactly the reason the tick count and the
// keystroke buffer are.
//
// `reset()` writes them describing mode 0Dh, which is the one mode this
// machine can display (PLAN.md §9). A real self test always leaves *a*
// mode recorded here because it always sets one; this machine's self
// test does not program the card (`machine::video_mode_set()` stays
// false, and the notice it gates is a separate question — has the
// *program* asked for a mode), but leaving the block zeroed would report
// mode 00h, a mode this machine has even less of a claim to than the one
// it can actually draw.

/// 40:49 — the current video mode number, as AH=00h last set it.
inline constexpr std::uint16_t video_mode = 0x0049;

/// 40:4A — text columns on screen. 40 in mode 0Dh, 80 in mode 03h.
inline constexpr std::uint16_t video_columns = 0x004A;

/// 40:50 — the cursor position for page 0: column byte, then row byte.
/// Eight pages' worth of them run to 40:5F; this machine has one page
/// (int10.h), so only the first pair is ever written.
inline constexpr std::uint16_t cursor_position = 0x0050;

/// 40:60 — the text cursor's last and first line, as INT 10h AH=01h was
/// last told.
inline constexpr std::uint16_t cursor_shape = 0x0060;

/// 40:62 — the active display page. Always 0 here; AH=05h refuses any
/// other (int10.h).
inline constexpr std::uint16_t video_active_page = 0x0062;

/// 40:63 — the CRT controller's index port, 3D4h on a colour display. A
/// VGA program finds the status port from it. Written by a mode set of
/// 13h, and for a run a batch file starts.
inline constexpr std::uint16_t crt_controller_port = 0x0063;
inline constexpr std::uint16_t color_crt_controller = 0x03D4;

/// 40:84 — rows on screen minus one. An EGA-and-later field; 24 for the
/// 25-row screen both modes this machine knows about have.
inline constexpr std::uint16_t video_rows_minus_one = 0x0084;

/// 40:85 — the character cell's height in scan lines ("points"), a word.
/// 8 in mode 0Dh. AH=11h AL=30h reports it.
inline constexpr std::uint16_t character_points = 0x0085;

/// The values `reset()` writes into the block above: mode 0Dh, 320
/// pixels across an 8-dot character clock (40 columns), 25 rows of 8-line
/// characters. int10.cpp restates none of these — it reads them back the
/// way a program does.
inline constexpr std::uint8_t power_on_video_mode = 0x0D;
inline constexpr std::uint16_t power_on_video_columns = 40;
inline constexpr std::uint8_t power_on_video_rows_minus_one = 24;
inline constexpr std::uint16_t power_on_character_points = 8;

/// 40:6C — the 32-bit tick count, incremented by the timer interrupt at
/// the PC's 18.2 Hz. The field this issue's exit criterion reads.
inline constexpr std::uint16_t timer_ticks = 0x006C;

/// 40:70 — the midnight rollover flag: the tick count wrapped, and INT
/// 1Ah reports and clears it so a program can notice a day boundary.
inline constexpr std::uint16_t timer_rollover = 0x0070;

/// Ticks in twenty-four hours, at which the count returns to zero. The
/// number is 24 * 60 * 60 * 1193182 / 65536, rounded as the hardware
/// rounds it, and it is quoted here as the constant the BIOS compares
/// against rather than recomputed.
inline constexpr std::uint32_t ticks_per_day = 0x1800B0;

/// 40:17 — the shift/lock status byte the keyboard service (M2-D8, #53)
/// maintains: which of shift/ctrl/alt are currently held and which of
/// caps/num/scroll lock are latched. Real memory, not a value INT 16h
/// AH=02h computes on demand, because programs of the era read this byte
/// directly instead of paying for the INT.
inline constexpr std::uint16_t keyboard_shift_flags = 0x0017;

/// 40:1A / 40:1C — the circular keystroke buffer's read and write
/// pointers, and 40:1E — the buffer itself: sixteen words running to
/// 40:3E, AL (ASCII, or 0) in the low byte and AH (scan code) in the
/// high one. The pointers are segment offsets, not slot indices — a
/// program that walks the buffer by hand, and some did, expects to find
/// an address there, not a count.
///
/// Sixteen slots hold fifteen keystrokes: head == tail has to mean
/// "empty" rather than be ambiguous with "full", so one slot is always
/// kept open. That is not this emulator rationing itself — the real
/// BIOS's buffer has exactly the same limit for exactly the same reason.
inline constexpr std::uint16_t keyboard_buffer_head = 0x001A;
inline constexpr std::uint16_t keyboard_buffer_tail = 0x001C;
inline constexpr std::uint16_t keyboard_buffer = 0x001E;
inline constexpr unsigned keyboard_buffer_slots = 16;
inline constexpr std::uint16_t keyboard_buffer_end =
    static_cast<std::uint16_t>(keyboard_buffer + keyboard_buffer_slots * 2u);

/// 40:71 — the Ctrl-Break flag. Bit 7 set is the keyboard service's own
/// record that Ctrl-Break happened, independent of what INT 1Bh's
/// handler (hooked or default) does about it; DOS's Ctrl-Break checking
/// (M2-D7, #52) reads this rather than re-deriving it.
inline constexpr std::uint16_t keyboard_break_flag = 0x0071;
inline constexpr std::uint8_t keyboard_break_flag_set = 0x80;
/// 40:71 — the Ctrl-Break flag: bit 7 set means Ctrl-Break has been seen
/// and not yet acted on. A real, documented BIOS Data Area byte (Ralf
/// Brown's Interrupt List and any BIOS technical reference describe it at
/// this address; nothing about the address or the bit comes from a Gold
/// Box binary).
///
/// M2-D8 (#53) is what ever sets it — the translated Ctrl-Break key event
/// raises INT 1Bh and sets this flag, on its own schedule. Until #53
/// lands nothing sets it, so the check M2-D7 (#52) makes against it is
/// dormant, and that is the honest state of a machine with no keyboard
/// service yet: the mechanism is real, the flag is just never raised.
inline constexpr std::uint16_t break_flag = 0x0071;

/// The bit `break_flag` actually uses. The other seven are unused by
/// anything this machine implements.
inline constexpr std::uint8_t break_flag_bit = 0x80;

}  // namespace bda

/// What the self test programs into the hardware, and the values it uses
/// (`service_floor::program_hardware()`).
///
/// M2 had no self test at all: the machine came up with a PIT that had
/// never been given a control word and a PIC that had never seen an
/// ICW1, so IRQ0 was raised into a controller with no vector base and
/// nothing ever reached INT 08h. Every M2 program was self-contained and
/// none of them noticed. M3's first boot did, immediately and silently:
/// it sat in a two-instruction loop watching the low byte of 40:6C for a
/// change that no longer had any way to arrive (#87, #88). That is the
/// one failure this project's discipline cannot catch by refusing to
/// fake an answer, because nobody asked for anything — the honest fix is
/// not a louder log line, it is for the machine to power on the way a PC
/// powers on.
namespace post {

/// Channel 0's control word: select channel 0, read/write both bytes,
/// mode 3 (square wave), binary. The bit layout is the 8253's own
/// (pit.cpp decodes it); the *choice* of mode 3 and a 16-bit load is
/// what every PC's self test has written since the first one.
inline constexpr std::uint8_t timer_control = 0x36;

/// ICW3 for the master: a slave on IRQ2, which is how the PC/AT cascades
/// its second controller. There is no second controller here and this
/// machine's own PIC consumes the byte and ignores it (pic.h) — it is
/// sent because the sequence a real master is given includes it, and
/// sending a shorter one would make this self test the only thing in the
/// machine that knows there is no slave.
inline constexpr std::uint8_t cascade_on_irq2 = 0x04;

/// OCW1, the interrupt mask: every line masked but IRQ0, channel 0's
/// output edge (pic.h). The keyboard has no line here, and a driver
/// that wants a card's opens it itself, as it does on a real machine.
inline constexpr std::uint8_t interrupt_mask = 0xFE;

/// The sequencer register the display clear writes through, and the value
/// that opens all four planes to it at once. A card fresh off its own
/// reset has every plane gated shut (ega.h's map mask), so a clear that
/// did not write this first would reach nothing at all and read as if it
/// had worked. Named here rather than at the call site for the same
/// reason the three above are: these are the bytes this machine's self
/// test writes, and what each one means is a fact about the hardware
/// rather than about the loop that sends it.
inline constexpr std::uint8_t video_map_mask_index = 0x02;
inline constexpr std::uint8_t video_all_planes = 0x0F;

}  // namespace post

/// The interrupt controller's acknowledge, until M2-D1 (#46) brings a
/// real 8259. Here rather than guessed at the call site: the timer
/// handler must end with an EOI or a real controller would deliver
/// nothing else, and writing it now means the day the PIC claims port
/// 20h nothing in this file changes.
namespace pic {

inline constexpr std::uint16_t master_command_port = 0x20;
inline constexpr std::uint8_t end_of_interrupt = 0x20;

}  // namespace pic

/// The vector table, the BDA, the stubs and the handlers behind them.
///
/// Owned by the machine, which is also the only caller of `reset()` and
/// `call()`. A service layer (M2-D7/D8/D3) reaches it through
/// `machine::services()` and installs handlers with `provide()`.
class service_floor {
 public:
  /// `box` must outlive this; `log` may be null, and the floor does the
  /// same thing either way — the trace record is built on every call
  /// whether or not there is anywhere to send it, so a run with a sink
  /// attached and a run without one are the same run.
  ///
  /// The default handlers are installed here, before the machine exists
  /// enough to be touched: nothing in this constructor reads `box`.
  explicit service_floor(machine& box, diagnostics* log) noexcept;

  /// Back `vector` with `handler`. Overwrites whatever was there, which
  /// is how a service layer replaces a default.
  ///
  /// Wiring, not state: the handler table survives `reset()` for the same
  /// reason attached devices do. What a RESET rebuilds is the memory —
  /// the vectors, the stubs and the BDA.
  void provide(std::uint8_t vector, service_handler handler);

  /// Claim continuation `slot` for `vector` and answer the offset to set
  /// IP to. `service::timer_continuation` is the only slot spoken for.
  std::uint16_t provide_continuation(unsigned slot, std::uint8_t vector,
                                     service_handler handler);

  /// Power-on: write the 256 vector entries, the stub bytes and the BDA
  /// into memory. This is the self test, not the RESET line — the line
  /// leaves RAM alone (machine::reset()) and what puts the table back is
  /// the ROM code that runs afterwards. We are that code.
  ///
  /// Every write goes through `memory_map::ram()` rather than a bus
  /// cycle, because the BIOS region is `region::rom` and refuses a
  /// program's writes (memory_map.h). This is the machine writing its own
  /// memory, which is the case that back door exists for.
  ///
  /// Does nothing under `memory_layout::flat`, which is a megabyte of RAM
  /// and no PC at all: it has no BIOS region to put stubs in, and the
  /// programs that run on it are self-contained (tests/programs).
  ///
  /// The last thing it does is `program_hardware()`, which is the other
  /// half of a self test — see the `post` namespace above for what the
  /// machine was doing wrong without one.
  void reset();

  /// Whether this machine has a service floor at all — see `reset()`.
  [[nodiscard]] bool enabled() const noexcept;

  /// Run the handler for stub `slot`, which must be a valid index.
  /// Reports the call and answers whether anything backed it; the machine
  /// turns `unimplemented` into a stop, because stopping is the machine's
  /// to do.
  service_outcome call(unsigned slot);

  /// Say what a naming DOS call did (diagnostics.h's `file_event`).
  ///
  /// On the floor rather than on `machine` because the floor is what
  /// holds the sink, and because the handlers that have the answer are
  /// handed a floor and nothing else. `path` and `error` are filled by
  /// the caller; `caller_cs`/`caller_ip` are filled here, so no handler
  /// has to remember to.
  ///
  /// Goes two places: the machine's trace ring, when tracing is on
  /// (trace.h, #121), and the sink, when there is one. Built at all only
  /// when one of the two is listening, which is the rule this call
  /// already had for the sink alone.
  ///
  /// `read_through` and `written_through` are meaningful for a `close`
  /// alone: whether bytes actually moved through the handle being given
  /// back (`diagnostics.h`, `dos.h`).
  void report_file(file_action what, const dos_path& path, std::uint16_t handle,
                   vfs_error error, bool read_through = false,
                   bool written_through = false);

  // --- The caller's frame ---------------------------------------------
  //
  // Named accessors over `service::frame`, so that a handler reporting an
  // error says what it means instead of writing to SP+4.

  [[nodiscard]] std::uint16_t caller_ip();
  [[nodiscard]] std::uint16_t caller_cs();

  /// The flags image the stub's IRET will pop. Reading it is how a
  /// handler sees the flags its caller had; writing it is how a handler
  /// hands flags back.
  [[nodiscard]] std::uint16_t caller_flags();
  void set_caller_flags(std::uint16_t value);

  /// DOS's error convention, which every INT 21h function in M2-D7 uses:
  /// CF set on failure with the code in AX, CF clear on success. Edited
  /// on the stack rather than in the register file, because IRET is about
  /// to overwrite the register file with what is on the stack.
  void set_caller_carry(bool failed);

  /// The machine this floor serves. A handler's way to registers, memory
  /// and ports.
  [[nodiscard]] machine& box() noexcept { return *box_; }

 private:
  /// The hardware half of `reset()`: give the interval timer and the
  /// interrupt controller the programming a PC's own ROM gives them
  /// before the first program runs. Real bus cycles, and only to devices
  /// this machine actually has attached — the `post` namespace above has
  /// the values and the argument for both.
  void program_hardware();

  /// One word of the caller's interrupt frame, by `service::frame`
  /// offset. Through the bus, because the stack is memory like any other
  /// and a handler must see it exactly as the program does.
  [[nodiscard]] std::uint16_t frame_word(std::uint16_t at);
  void set_frame_word(std::uint16_t at, std::uint16_t value);

  /// What a stub means. A null handler is the whole of "unimplemented":
  /// there is no default body to accidentally leave in place, so a vector
  /// gets a real answer only when somebody has written one.
  struct stub {
    service_handler handler{nullptr};
    std::uint8_t vector{};
  };

  machine* box_;
  diagnostics* log_;
  std::array<stub, service::stub_count> stubs_{};
};

}  // namespace amberfolio::machine
