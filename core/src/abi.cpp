// SPDX-License-Identifier: AGPL-3.0-only
//
// The C ABI implementation. It is a translation of the C++ API and holds
// no logic of its own — that is the deal: the boundary stays thin enough
// that nothing can be true on one side of it and false on the other.
//
// Which means the rules are: every function here is a null check, a range
// check, a cast, and one call into machine/ or platform.h. Anything that
// needed a decision was a decision for platform.h to make, and if a
// question can only be answered by reading this file then the C++ side
// has a hole in it.

#include "amberfolio/abi.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <new>
#include <span>
#include <string_view>

#include "amberfolio/abi_bridge.h"
#include "amberfolio/cpu/registers.h"
#include "amberfolio/machine/adlib.h"
#include "amberfolio/machine/attention.h"
#include "amberfolio/machine/clock.h"
#include "amberfolio/machine/dma.h"
#include "amberfolio/machine/document.h"
#include "amberfolio/machine/dos.h"
#include "amberfolio/machine/edition.h"
#include "amberfolio/machine/ega.h"
#include "amberfolio/machine/fingerprint.h"
#include "amberfolio/machine/int10.h"
#include "amberfolio/machine/launch.h"
#include "amberfolio/machine/launcher_view.h"
#include "amberfolio/machine/loader.h"
#include "amberfolio/machine/log.h"
#include "amberfolio/machine/machine.h"
#include "amberfolio/machine/memory_vfs.h"
#include "amberfolio/machine/pic.h"
#include "amberfolio/machine/pit.h"
#include "amberfolio/machine/platform.h"
#include "amberfolio/machine/presentation.h"
#include "amberfolio/machine/renderer.h"
#include "amberfolio/machine/replay.h"
#include "amberfolio/machine/report.h"
#include "amberfolio/machine/save_layer.h"
#include "amberfolio/machine/scene.h"
#include "amberfolio/machine/screen_keyboard.h"
#include "amberfolio/machine/screen_text.h"
#include "amberfolio/machine/seam.h"
#include "amberfolio/machine/sound_blaster.h"
#include "amberfolio/machine/speaker.h"
#include "amberfolio/machine/tandy_sound.h"
#include "amberfolio/machine/text_entry.h"
#include "amberfolio/machine/vfs.h"
#include "amberfolio/sha256.h"
#include "amberfolio/version.h"

/// The handle's definition: a machine, and the account of what it says.
///
/// A wrapper struct rather than `typedef machine af_machine`, because the
/// C header declares `struct af_machine` and C has no idea what a
/// namespace is; this is the one place the two spellings meet.
///
/// **Deliberately bare.** The M2 devices (#46-#53) all landed as classes
/// a caller wires up with `machine::attach()`/`schedule()`, and nothing
/// here does that on `af_machine_create()`'s behalf — a fresh machine is
/// CPU and RAM, exactly as `tests/core/abi_test.cpp`'s
/// `AStoppedMachineStillAnswersEveryPull` depends on: it posts a plain
/// `INT 21h` and asserts the machine *stops*, because nothing backs the
/// vector. That is PLAN.md §3's "log, don't fake" rule, demonstrated at
/// the ABI boundary, and it would go silently false the moment this
/// struct grew a DOS handler by default. A host that wants the M2
/// device set — the wasm dev page (#55) does — asks for it explicitly,
/// below.
///
/// The **diagnostic log** (machine/log.h, M4-W1 #108) is the one thing
/// beside the machine, and it does not make the struct less bare in the
/// sense above: it answers nothing, backs no vector, and cannot change
/// what a step does. It only writes down what the machine already said,
/// so that a JS host can read the account a C++ host gets handed as
/// records. It is a member rather than something a host installs because
/// a sink is held by reference for the machine's whole life and there is
/// nowhere else on this side of the boundary for it to live — and it is
/// declared first so that it outlives what points at it.
///
/// The **picture a host shows** (machine/presentation.h, #718, #719) is
/// here on the same terms: it reads the machine, which never knows it is
/// being read, and it is declared last because it holds a reference to it.
struct af_machine {
  amberfolio::machine::diagnostic_log log;
  amberfolio::machine::machine box{amberfolio::machine::memory_layout::pc,
                                   &log};
  amberfolio::machine::presentation picture{box};
};

namespace {

using amberfolio::machine::hash_state;
using amberfolio::machine::key_action;
using amberfolio::machine::machine;
using amberfolio::machine::mouse_button;
using amberfolio::machine::replay_player;
using amberfolio::machine::run_end;
using amberfolio::machine::seam_state;
using amberfolio::machine::speed_preset;
using amberfolio::machine::state_hashes;
using amberfolio::machine::stop_reason;
using amberfolio::machine::verify_recording;
using amberfolio::machine::verify_result;
using amberfolio::machine::wall_time;

// The packing in abi.h gives each component 8 bits. Nothing enforces that
// on the project version, so state it here rather than silently truncating
// at 0.0.256.
constexpr bool fits_in_a_byte(int n) noexcept { return n >= 0 && n <= 0xFF; }

static_assert(fits_in_a_byte(amberfolio::core_version.major) &&
                  fits_in_a_byte(amberfolio::core_version.minor) &&
                  fits_in_a_byte(amberfolio::core_version.patch),
              "af_version() packs each version component into 8 bits; this "
              "project version does not fit. Widen the packing in abi.h.");

constexpr uint32_t byte_of(int n) noexcept {
  return static_cast<uint32_t>(n) & 0xFFu;
}

// The C macros against the C++ enums they restate. A host reading abi.h
// and a handler reading clock.h have to mean the same thing by "turbo
// XT", and there is no compiler that would otherwise notice.
static_assert(AF_MOUSE_LEFT == static_cast<uint32_t>(mouse_button::left));
static_assert(AF_MOUSE_RIGHT == static_cast<uint32_t>(mouse_button::right));
static_assert(AF_SPEED_PC_XT == static_cast<uint32_t>(speed_preset::pc_xt));
static_assert(AF_SPEED_TURBO_XT ==
              static_cast<uint32_t>(speed_preset::turbo_xt));
static_assert(AF_SPEED_AT == static_cast<uint32_t>(speed_preset::at));
static_assert(AF_SPEED_PC_386 == static_cast<uint32_t>(speed_preset::pc_386));
static_assert(AF_OK == static_cast<uint32_t>(stop_reason::none),
              "af_machine_stop_reason() returns machine::stop_reason "
              "directly, so a running machine's reason and AF_OK have to be "
              "the same number.");

// And the seam states (machine/seam.h), which `af_machine_seam_state`
// answers with directly.
static_assert(AF_SEAM_OFF == static_cast<uint32_t>(seam_state::off));
static_assert(AF_SEAM_ON == static_cast<uint32_t>(seam_state::on));
static_assert(AF_SEAM_UNAVAILABLE ==
              static_cast<uint32_t>(seam_state::unavailable));

// `AF_PATH_CAPACITY` is core's `dos_path_capacity` written down where a C
// caller and a JS one can both see it before they have a machine. Two
// spellings of one number, so the header says they are checked here.
static_assert(AF_PATH_CAPACITY == amberfolio::machine::dos_path_capacity,
              "AF_PATH_CAPACITY has drifted from machine::dos_path_capacity");

// The same for the run-end values: a host passes one of these straight
// into `format_stop_report`, so the two spellings have to agree.
static_assert(AF_RUN_END_STOPPED == static_cast<uint32_t>(run_end::stopped));
static_assert(AF_RUN_END_STEP_BUDGET ==
              static_cast<uint32_t>(run_end::step_budget));
static_assert(AF_RUN_END_TICK_BUDGET ==
              static_cast<uint32_t>(run_end::tick_budget));
static_assert(AF_RUN_END_HOST_QUIT ==
              static_cast<uint32_t>(run_end::host_quit));

/// The one machine, in static storage.
///
/// core/ does not allocate (PLAN.md §4), and `af_machine_create` has to
/// produce a megabyte-sized object; the way to have both is a buffer that
/// is already there and a placement new into it. See abi.h's "The handle"
/// section for why one is the right number.
///
/// Uninitialized on purpose: it is .bss, so it costs the wasm module no
/// bytes on the wire, and constructing it before `create` is asked for
/// would mean a machine existing that nobody made.
alignas(af_machine) std::array<std::byte, sizeof(af_machine)> storage;
af_machine* live = nullptr;

/// The one replay player, for the same reason and in the same place.
///
/// A player holds the recording's whole manifest in fixed storage
/// (`replay_max_manifest_entries` bounded paths since #155) — tens of
/// kilobytes, which is not a thing to put on a wasm module's stack. It is
/// .bss, it has a trivial destructor, and `replay_player::load()` resets
/// it at the top of every `af_machine_verify_recording`, so nothing
/// carries from one call to the next.
replay_player verifier;

/// The one accessor. Every entry point below starts by calling it, which
/// is what makes "a null handle answers rather than traps" true by
/// construction rather than by remembering.
machine* box_of(af_machine* handle) noexcept {
  return handle == nullptr ? nullptr : &handle->box;
}

const machine* box_of(const af_machine* handle) noexcept {
  return handle == nullptr ? nullptr : &handle->box;
}

/// A DOS path's own worst case: `max_depth` components of
/// `dos_name::max_length` plus their separators, and a drive. A name
/// longer than this could not canonicalize anyway, so refusing it early
/// is the same answer arrived at sooner.
constexpr std::size_t max_name_text = amberfolio::machine::max_host_path_text;

/// The length of a NUL-terminated C string, refused past `bound`.
///
/// Bounded because the string comes from the other side of an ABI and
/// nothing here can promise it is terminated at all. Looking at `bound +
/// 1` characters is what makes "longer than anything this can accept"
/// and "not a string" one safely detected answer.
[[nodiscard]] bool text_length(const char* text, std::size_t bound,
                               std::size_t& out) noexcept {
  if (text == nullptr) {
    return false;
  }
  for (std::size_t i = 0; i <= bound; ++i) {
    if (text[i] == '\0') {
      out = i;
      return true;
    }
  }
  return false;
}

/// `text`, canonicalized against the root — the one place a raw path
/// becomes a `dos_path`, for every door in the VFS surface (abi.h's
/// "Names are normalized in core").
///
/// That `/` separates as `\` does is `machine::canonicalize()`'s rule,
/// and used to be one here. It moved when M5-D2 (#170) gave the SDL host
/// paths of its own to resolve: a rule with one implementation and one
/// caller is a rule, and the same rule written out again in a second
/// host is two answers waiting to differ — which is the whole argument
/// #146 makes about names, applied to the separator.
[[nodiscard]] bool path_of(const char* text,
                           amberfolio::machine::dos_path& out) noexcept {
  std::size_t length = 0;
  if (!text_length(text, max_name_text, length)) {
    return false;
  }
  const auto where = amberfolio::machine::canonicalize_host_path(
      std::span<const char>(text, length));
  if (!where.ok()) {
    return false;
  }
  out = where.value;
  return true;
}

/// Make every directory `path` names above its leaf, so that a file can
/// then be created at it. `AF_OK`, or the status
/// `af_machine_vfs_put` should answer with: `AF_INVALID` when `path` is
/// one no file can live at, `AF_NO_ROOM` when the backend had no entry
/// left to make a directory in.
///
/// A host hands an installation over one file at a time (abi.h), so
/// `\SAVE\SAVE1.DAT` may arrive before anything has made `\SAVE` — and
/// `machine::filesystem::create()` deliberately will not make it, because
/// a missing parent is what tells `path_not_found` from `file_not_found`
/// for a program that asks (machine/vfs.h). Somebody has to, and abi.h's
/// whole argument is that it is not the host.
///
/// **Everything is decided before anything is made.** A component above
/// the leaf that already exists as a file, and a leaf that already exists
/// as a directory, are both paths no file can be written at; they are
/// found in the first pass, so a refusal never leaves a half-built tree
/// behind. What is left after that is capacity, which is the backend
/// running out rather than the caller being wrong — that is the whole of
/// why this answers a status and not a `bool` (#158), and
/// `af_machine_vfs_put` says what happens then.
[[nodiscard]] uint32_t make_parents(
    amberfolio::machine::filesystem& fs,
    const amberfolio::machine::dos_path& path) noexcept {
  amberfolio::machine::dos_path so_far;
  for (std::size_t i = 0; i + 1 < path.depth(); ++i) {
    static_cast<void>(so_far.push(path.component(i)));
    const auto seen = fs.stat(so_far);
    if (seen.ok() && !seen.value.is_directory) {
      return AF_INVALID;
    }
  }
  const auto leaf = fs.stat(path);
  if (leaf.ok() && leaf.value.is_directory) {
    return AF_INVALID;
  }

  so_far = amberfolio::machine::dos_path{};
  for (std::size_t i = 0; i + 1 < path.depth(); ++i) {
    static_cast<void>(so_far.push(path.component(i)));
    if (fs.exists(so_far)) {
      continue;
    }
    const auto made = fs.mkdir(so_far);
    if (made == amberfolio::machine::vfs_error::directory_full) {
      return AF_NO_ROOM;
    }
    if (made != amberfolio::machine::vfs_error::none) {
      return AF_INVALID;
    }
  }
  return AF_OK;
}

/// Copy `text` into `out` with a terminator, and answer how many
/// characters were copied. Zero, and nothing written, if it will not fit
/// — a truncated name is a different name.
[[nodiscard]] uint32_t copy_out(std::span<const char> text, char* out,
                                uint32_t max) noexcept {
  if (out == nullptr || text.size() + 1 > max) {
    return 0;
  }
  const std::span<char> destination(out, max);
  for (std::size_t i = 0; i < text.size(); ++i) {
    destination[i] = text[i];
  }
  destination[text.size()] = '\0';
  return static_cast<uint32_t>(text.size());
}

// --- The reference device set (M2-H2, #55) -----------------------------
//
// PLAN.md §3's whole device list — PIT, 8259, EGA, its renderer, the
// speaker — plus the video and DOS service handlers, wired up exactly the
// way every device test's own `rig` wires it by hand
// (int10_test.cpp, dos_test.cpp, pit_test.cpp...). Nothing below is new
// machinery; it is `machine::attach()`/`schedule()` and two `install_*()`
// calls, composed once.
//
// This is **opt-in**, through `af_machine_attach_reference_devices()`
// below, and not something `af_machine_create()` does automatically —
// `af_machine`'s own comment says why: a bare machine with an unbacked
// INT 21h is a documented, tested fact
// (`abi_test.cpp::AStoppedMachineStillAnswersEveryPull`), and folding
// device wiring into `create()` would make it false for every caller,
// not only the ones that want a full PC. The wasm dev page (#55) is the
// first caller that does; a native host wanting the same shape through
// the ABI (rather than linking `amberfolio::core` directly, as
// `hosts/sdl` does) would call the identical function.
struct reference_devices {
  /// "The M2 dev page's backend until #55 lands IndexedDB" — memory_vfs.h
  /// describes this exact class for this exact purpose, written before
  /// this file used it. The embedded demo program does no file I/O, so
  /// this starts and stays empty; it exists so INT 21h's file functions
  /// have a real (if empty) filesystem to answer over instead of a null
  /// one, on the chance a future demo program opens a file.
  amberfolio::machine::memory_filesystem fs;

  /// The minimal 8259: exists only so PIT channel 0's IRQ0 has somewhere
  /// to go (pic.h). The M2-H2 demo program never touches it — its tone
  /// drives PIT channel 2 directly — but a program that does is not
  /// stopped for touching hardware the rest of this set assumes is
  /// there.
  amberfolio::machine::pic::controller pic_ctrl;

  /// Channels 0 (system tick) and 2 (speaker tone), per PLAN.md §3.
  amberfolio::machine::pit pit_dev;

  /// 320x200x16 planar VRAM and its registers (ega.h).
  amberfolio::machine::ega video;

  /// Composes `video`'s planes into the machine's framebuffer on ega.h's
  /// 60 Hz virtual-time deadline. Not a `device` (renderer.h's own top
  /// comment) — it answers no bus cycle — so it is `schedule()`d, not
  /// `attach()`ed, and its `reset()` has to be called by hand, both here
  /// and after every `af_machine_reset()` on a machine this is attached
  /// to (see that function below).
  amberfolio::machine::renderer render;

  /// Port 61h, PIT channel 2's gate and tone, box-filtered into the
  /// machine's audio timeline (speaker.h).
  amberfolio::machine::speaker spk;

  /// Port C0h, the Tandy 1000's sound chip, published onto the same
  /// timeline (tandy_sound.h, #404).
  amberfolio::machine::tandy_sound chip;

  /// Ports 388h and 389h, the AdLib card, published onto the same
  /// timeline (adlib.h, #616).
  amberfolio::machine::adlib_card card;

  /// The Sound Blaster and the DMA controller it needs
  /// (sound_blaster.h). Built with the rest and on no machine until
  /// `fit_sound_blaster()`.
  amberfolio::machine::dma_controller dma;
  amberfolio::machine::sound_blaster blaster;
  bool blaster_fitted{false};

  /// What the program reads the disk through: `fs` with its configuration file's
  /// sound line read the way this machine's launcher writes it
  /// (launcher_view.h, #404). Host puts and reads go to `fs` itself, so
  /// a page keeps the player's own file.
  amberfolio::machine::launcher_view view;

  /// Construction order is declaration order, not this list's order —
  /// worth stating because every later member's constructor takes a
  /// reference to an earlier one: `pic_ctrl` before `pit_dev` (the PIT
  /// raises IRQ0 through it), `pit_dev` before `spk` (the speaker reads
  /// channel 2 through it and registers as its one reprogram listener),
  /// `video` before `render` (the renderer reads its planes). `fs` has
  /// no dependents and sits wherever is convenient.
  explicit reference_devices(machine& box) noexcept
      : fs(),
        pic_ctrl(box),
        pit_dev(box, pic_ctrl),
        video(box),
        render(box, video),
        spk(box, pit_dev),
        chip(box),
        card(box),
        dma(box),
        blaster(box, pic_ctrl, dma),
        view(fs) {
    box.pointer().wire(pic_ctrl);
    // Every attach() here claims a distinct, non-overlapping memory
    // window or port range (ega.h's 0xA0000 window; pic.h's 20h-21h;
    // pit.h's 40h-43h; speaker.h's 61h), so none of these can fail on a
    // freshly created machine — but the calls still report through
    // `machine::attach()`'s own
    // `stop_with(stop_reason::conflicting_claim, ...)` if that ever
    // stops being true, rather than being asserted away.
    //
    // The order is `hosts/sdl`'s and `tests/programs/machine_harness`'s,
    // and since #100 it has to be: the canonical state hashes attached
    // devices in attach order (machine/state.h), so a recording made on
    // one target verifies on another only if all three wire the same
    // list the same way. It is otherwise free — the claims below do not
    // overlap, so no dispatch depends on it — which is exactly why it
    // can be spent on this.
    box.set_filesystem(view);
    box.attach(pic_ctrl);
    box.attach(pit_dev);
    box.attach(spk);
    box.attach(video);
    box.attach(chip);
    box.attach(card);
    box.schedule(pit_dev.channel0_deadline());
    box.schedule(pit_dev.channel2_deadline());
    box.schedule(spk);
    // The renderer is `scheduled` and not a `device` (renderer.h's own
    // top comment — it answers no bus cycle), so it needs this call the
    // same way the PIT's two channels above do: `scheduler::arm()`
    // refuses a participant that was never `add()`ed, and `schedule()`
    // is `add()`'s door. Forgetting this line leaves `render.reset()`
    // below calling `arm()` on an unregistered participant, which is
    // silently a no-op — the frame deadline is never armed and no frame
    // is ever composed, with nothing anywhere saying so.
    box.schedule(render);

    // "Call once after construction and again after every
    // machine::reset()" (renderer.h). af_machine_reset() below is the
    // second half of that promise.
    render.reset();

    amberfolio::machine::install_int10(box.services());
    amberfolio::machine::install_dos_services(box.services());
  }

  /// Put the Sound Blaster and its DMA controller into `box`, the machine
  /// this was built with: for the one program that looks for them, before
  /// the machine's first step, in `hosts/sdl`'s order. A second call does
  /// nothing.
  void fit_sound_blaster(machine& box) noexcept {
    if (blaster_fitted) {
      return;
    }
    blaster_fitted = true;
    box.attach(dma);
    box.attach(blaster);
    box.schedule(blaster);
  }
};

/// At most one reference device set, tied to the one machine
/// `af_machine_create()` can produce — the same "one of these, in static
/// storage, placement-new'd on demand" shape `storage`/`live` above uses,
/// for the same reason (PLAN.md §4: core does not allocate).
alignas(reference_devices)
    std::array<std::byte, sizeof(reference_devices)> devices_storage;
reference_devices* devices_live = nullptr;

/// Why the last `af_machine_load_from_vfs` failed — see
/// `af_machine_load_error()` in abi.h for why the reason is a second call
/// rather than part of the status. Reset on every attempt, so it is
/// always about the most recent one.
amberfolio::machine::loader_error last_load_error =
    amberfolio::machine::loader_error::none;

/// The listing `af_machine_vfs_count` takes and `_name_at`, `_path_at`
/// and `_size_at` read (M5-D2, #170).
///
/// **A snapshot, taken by `af_machine_vfs_count`**, and abi.h says so.
/// Every caller of this trio asks for the count and then reads the rows;
/// with a live listing, anything that changed the filesystem in between
/// shifted the rows underneath the loop and nothing said so. It is also
/// one walk of the tree rather than one a row (machine/vfs.h,
/// `tree_files()`).
///
/// Static, like the machine and the device set above, and for the same
/// reason: core allocates nothing (PLAN.md §4). `max_entries` is what
/// the backend can hold, so the array can never be too small for it.
std::array<amberfolio::machine::tree_file,
           amberfolio::machine::memory_filesystem::max_entries>
    listing;
std::size_t listed = 0;

/// The filesystem the `af_machine_vfs_*` calls are about: the reference
/// device set's own `memory_filesystem`.
///
/// Not `machine::vfs()`, which answers a `filesystem&` — the abstract
/// interface has no `clear()` and no `bytes_used()`, deliberately, since
/// neither is something a DOS program can ask for (machine/vfs.h). These
/// are host affordances over the *one backend a wasm host has*, so this
/// reaches the concrete object rather than widening the interface every
/// backend would then have to implement.
amberfolio::machine::memory_filesystem* vfs_of(af_machine* handle) noexcept {
  if (handle == nullptr || devices_live == nullptr) {
    return nullptr;
  }
  return &devices_live->fs;
}

const amberfolio::machine::memory_filesystem* vfs_of(
    const af_machine* handle) noexcept {
  if (handle == nullptr || devices_live == nullptr) {
    return nullptr;
  }
  return &devices_live->fs;
}

/// What the program saves into, read the way it reads it: its
/// configuration file relative to the current directory, its save line against
/// the same (machine/save_layer.h, #397). A machine with no filesystem
/// has no configuration file either, and says so the same way.
[[nodiscard]] amberfolio::machine::save_directory_answer saves_of(
    const af_machine* handle) {
  // Reading a file opens it, which a `const` filesystem cannot do; the
  // one this reaches is the live device set's, the object `vfs_of`
  // answers for a handle that has one.
  const machine* box = box_of(handle);
  if (box == nullptr || vfs_of(handle) == nullptr) {
    return {};
  }
  return amberfolio::machine::read_save_directory(
      devices_live->fs, box->dos().current_directory());
}

/// The loaded program's save layer and where its rows are, or null when
/// nothing is loaded, this build has no table for what is, or the copy
/// does not say where it saves. Every call below starts here, which is
/// what makes all three answer the same nothing: a host that cannot be
/// told which files are the player's persists none of them.
[[nodiscard]] const amberfolio::machine::save_layer* layer_of(
    const af_machine* handle, amberfolio::machine::save_layer_places& places) {
  const machine* box = box_of(handle);
  if (box == nullptr || !box->seams().have_program()) {
    return nullptr;
  }
  const amberfolio::machine::save_layer* layer =
      amberfolio::machine::save_layer_for(box->seams().program());
  if (layer == nullptr) {
    return nullptr;
  }
  const amberfolio::machine::save_directory_answer saves = saves_of(handle);
  if (!saves.ok()) {
    return nullptr;
  }
  places.save_directory = saves.directory;
  places.current_directory = box->dos().current_directory();
  return layer;
}

[[nodiscard]] const amberfolio::machine::save_layer* layer_of(
    const af_machine* handle) {
  amberfolio::machine::save_layer_places places;
  return layer_of(handle, places);
}

/// The row `path` is, matched against the loaded program's layer.
[[nodiscard]] amberfolio::machine::save_layer_row row_of(
    const af_machine* handle, const char* path) {
  amberfolio::machine::save_layer_places places;
  const amberfolio::machine::save_layer* layer = layer_of(handle, places);
  amberfolio::machine::dos_path where;
  if (layer == nullptr || !path_of(path, where) || where.is_root()) {
    return {};
  }
  return amberfolio::machine::match_save_file(*layer, places, where);
}

/// Row `index` of the loaded program's layer, or null past the end.
[[nodiscard]] const amberfolio::machine::save_file* file_at(
    const af_machine* handle, uint32_t index,
    amberfolio::machine::save_layer_places& places) {
  const amberfolio::machine::save_layer* layer = layer_of(handle, places);
  if (layer == nullptr || index >= layer->files.size()) {
    return nullptr;
  }
  return &layer->files[index];
}

[[nodiscard]] const amberfolio::machine::save_file* file_at(
    const af_machine* handle, uint32_t index) {
  amberfolio::machine::save_layer_places places;
  return file_at(handle, index, places);
}

// --- The on-screen keyboard (machine/screen_keyboard.h, #377) ----------
//
// The one thing every call below has to do first: turn an index a host
// handed in into a layout, or refuse. None of them takes a machine, so
// there is no handle to check and this is the whole of the guard.

namespace osk = amberfolio::machine::screen_keyboard;

[[nodiscard]] const osk::layout* layout_at(uint32_t index) noexcept {
  const std::span<const osk::layout> all = osk::layouts();
  return index < all.size() ? &all[index] : nullptr;
}

[[nodiscard]] const osk::key* osk_key_at(uint32_t layout,
                                         uint32_t key) noexcept {
  const osk::layout* which = layout_at(layout);
  if (which == nullptr || key >= which->keys.size()) {
    return nullptr;
  }
  return &which->keys[key];
}

/// A commit's events, in the one form that crosses the boundary:
/// `(scancode << 1) | down`, packed rather than paired because a host
/// posting them wants one array and not two.
[[nodiscard]] uint32_t pack_commit(const osk::commit& made, uint32_t* events,
                                   uint32_t max) noexcept {
  if (events == nullptr || made.count > max) {
    return 0;
  }
  const std::span<uint32_t> out(events, max);
  for (std::size_t i = 0; i < made.count; ++i) {
    out[i] = static_cast<uint32_t>(made.events[i].scancode) << 1U;
    if (made.events[i].down) {
      out[i] |= 1U;
    }
  }
  return static_cast<uint32_t>(made.count);
}

}  // namespace

extern "C" {

uint32_t af_version(void) {
  const amberfolio::version v = amberfolio::linked_version();
  return (byte_of(v.major) << 16) | (byte_of(v.minor) << 8) | byte_of(v.patch);
}

double af_ticks_per_second(void) {
  return static_cast<double>(amberfolio::machine::pit_input_hz);
}

uint32_t af_frame_width(void) { return amberfolio::machine::frame_width; }

uint32_t af_frame_height(void) { return amberfolio::machine::frame_height; }

uint32_t af_palette_entries(void) {
  return amberfolio::machine::palette_entries;
}

af_machine* af_machine_create(void) {
  if (live != nullptr) {
    return nullptr;
  }
  // Default-initialized, not `af_machine{}`: `machine` has an explicit
  // default constructor, which aggregate initialization may not call.
  live = ::new (static_cast<void*>(storage.data())) af_machine;
  return live;
}

void af_machine_destroy(af_machine* handle) {
  if (handle == nullptr || handle != live) {
    return;
  }
  // The reference device set, if this machine has one, is this handle's
  // own state exactly as `live` itself is — nothing ties its lifetime to
  // anything else, so nothing but this call is in a position to end it.
  // Torn down before the machine it points into, for the ordinary reason
  // a device must not outlive what it was given a reference to.
  if (devices_live != nullptr) {
    devices_live->~reference_devices();
    devices_live = nullptr;
  }
  live->~af_machine();
  live = nullptr;
}

uint32_t af_machine_attach_reference_devices(af_machine* handle) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  // Idempotent rather than an error: a host that attaches once at
  // startup and again defensively after a code path it is not sure ran
  // should not have to track whether it already did this, and there is
  // only ever one machine for this to be attached to twice over.
  if (devices_live == nullptr) {
    devices_live = ::new (static_cast<void*>(devices_storage.data()))
        reference_devices(*box);
  }
  return AF_OK;
}

uint32_t af_machine_reset(af_machine* handle) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  box->reset();
  // machine::reset() walks every *attached* device (machine.h), and the
  // renderer is deliberately not one (renderer.h's own top comment) — so
  // it does not know to re-arm the renderer's frame deadline, and
  // nothing else will if this does not. Only relevant once
  // af_machine_attach_reference_devices() has been called; on a bare
  // machine there is no renderer to re-arm.
  if (devices_live != nullptr) {
    devices_live->render.reset();
  }
  return AF_OK;
}

uint32_t af_machine_run_until(af_machine* handle, double tick) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  if (tick < 0.0) {
    return AF_INVALID;
  }
  box->run(static_cast<amberfolio::machine::ticks>(tick));
  return box->stopped() ? AF_STOPPED : AF_OK;
}

double af_machine_time(const af_machine* handle) {
  const machine* box = box_of(handle);
  return box == nullptr ? 0.0 : static_cast<double>(box->time());
}

double af_machine_steps(const af_machine* handle) {
  const machine* box = box_of(handle);
  return box == nullptr ? 0.0 : static_cast<double>(box->steps());
}

uint32_t af_machine_set_trace(af_machine* handle, int32_t on) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  box->trace().enable(on != 0);
  // Both halves of the one facility — see abi.h.
  handle->log.set_tracing(on != 0);
  return AF_OK;
}

uint32_t af_machine_stop_report(const af_machine* handle, uint32_t how,
                                char* out, uint32_t max) {
  const machine* box = box_of(handle);
  if (box == nullptr || out == nullptr || max == 0) {
    return 0;
  }
  // An unknown `how` is treated as "the machine stopped" rather than
  // refused: the report is the one thing that must always be printable,
  // and the machine's own reason is the honest default when the host has
  // not named one this file recognizes.
  const run_end ended = (how <= AF_RUN_END_HOST_QUIT)
                            ? static_cast<run_end>(how)
                            : run_end::stopped;
  return static_cast<uint32_t>(
      format_stop_report(*box, ended, std::span<char>(out, max)));
}

uint32_t af_machine_trace_report(const af_machine* handle, char* out,
                                 uint32_t max) {
  const machine* box = box_of(handle);
  if (box == nullptr || out == nullptr || max == 0) {
    return 0;
  }
  return static_cast<uint32_t>(
      format_trace_report(*box, std::span<char>(out, max)));
}

int32_t af_machine_stopped(const af_machine* handle) {
  const machine* box = box_of(handle);
  return (box != nullptr && box->stopped()) ? 1 : 0;
}

uint32_t af_machine_stop_reason(const af_machine* handle) {
  const machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  return static_cast<uint32_t>(box->stop().reason);
}

uint32_t af_machine_read_log(af_machine* handle, char* out, uint32_t max) {
  if (handle == nullptr || out == nullptr) {
    return 0;
  }
  return static_cast<uint32_t>(handle->log.read(std::span<char>(out, max)));
}

uint32_t af_machine_log_pending(const af_machine* handle) {
  if (handle == nullptr) {
    return 0;
  }
  return static_cast<uint32_t>(handle->log.pending());
}

double af_machine_log_dropped(const af_machine* handle) {
  if (handle == nullptr) {
    return 0.0;
  }
  return static_cast<double>(handle->log.dropped());
}

uint32_t af_machine_clear_log(af_machine* handle) {
  if (handle == nullptr) {
    return AF_NO_MACHINE;
  }
  handle->log.clear();
  return AF_OK;
}

uint32_t af_machine_set_speed(af_machine* handle, uint32_t preset) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  if (preset > AF_SPEED_MAX) {
    return AF_INVALID;
  }
  box->set_speed(static_cast<speed_preset>(preset));
  return AF_OK;
}

const uint8_t* af_machine_framebuffer(const af_machine* handle) {
  const machine* box = box_of(handle);
  return box == nullptr ? nullptr : box->display().pixels().data();
}

const uint8_t* af_machine_palette(const af_machine* handle) {
  const machine* box = box_of(handle);
  if (box == nullptr) {
    return nullptr;
  }
  // Three bytes per entry, in memory order, which is what `rgb` already
  // is — the reinterpretation is a fact about the layout, asserted rather
  // than assumed.
  static_assert(sizeof(amberfolio::machine::rgb) == 3);
  static_assert(alignof(amberfolio::machine::rgb) == 1);
  return reinterpret_cast<const uint8_t*>(box->display().palette().data());
}

double af_machine_frame_generation(const af_machine* handle) {
  const machine* box = box_of(handle);
  return box == nullptr ? 0.0
                        : static_cast<double>(box->display().generation());
}

int32_t af_machine_picture_compose(af_machine* handle) {
  return handle != nullptr && handle->picture.compose() ? 1 : 0;
}

uint32_t af_machine_picture_width(const af_machine* handle) {
  return handle == nullptr ? 0 : handle->picture.width();
}

uint32_t af_machine_picture_height(const af_machine* handle) {
  return handle == nullptr ? 0 : handle->picture.height();
}

uint32_t af_machine_set_picture_width(af_machine* handle, uint32_t width) {
  if (handle == nullptr) {
    return AF_NO_MACHINE;
  }
  return handle->picture.set_wide_width(width) ? AF_OK : AF_INVALID;
}

const uint8_t* af_machine_picture(const af_machine* handle) {
  return handle == nullptr ? nullptr : handle->picture.pixels().data();
}

const uint8_t* af_machine_picture_palette(const af_machine* handle) {
  // Three bytes an entry for `af_machine_palette`'s reason, asserted there.
  return handle == nullptr ? nullptr
                           : reinterpret_cast<const uint8_t*>(
                                 handle->picture.palette().data());
}

uint32_t af_machine_picture_to_frame(const af_machine* handle, uint32_t x,
                                     uint32_t y) {
  if (handle == nullptr) {
    return 0;
  }
  const amberfolio::machine::presentation::place at =
      handle->picture.machine_pixel(x, y);
  return (at.y << 16) | at.x;
}

int32_t af_machine_picture_fine(const af_machine* handle, uint32_t across,
                                uint32_t down, uint32_t* part) {
  if (handle == nullptr || part == nullptr) {
    return 0;
  }
  const amberfolio::machine::fine_part at =
      handle->picture.fine_in(across, down);
  if (at.across == 0) {
    return 0;
  }
  part[0] = at.left;
  part[1] = at.top;
  part[2] = at.across;
  part[3] = at.down;
  return 1;
}

double af_machine_picture_fine_changes(const af_machine* handle) {
  return handle == nullptr
             ? 0.0
             : static_cast<double>(handle->picture.fine_changes());
}

uint32_t af_machine_picture_draw_fine(af_machine* handle, uint32_t across,
                                      uint32_t down, uint8_t* rgba,
                                      uint32_t size) {
  using amberfolio::machine::fine_pixel;
  if (handle == nullptr || rgba == nullptr ||
      reinterpret_cast<std::uintptr_t>(rgba) % alignof(fine_pixel) != 0) {
    return 0;
  }
  const amberfolio::machine::fine_part at =
      handle->picture.fine_in(across, down);
  const std::size_t count = std::size_t{at.across} * at.down;
  if (count == 0 || size / sizeof(fine_pixel) < count) {
    return 0;
  }
  handle->picture.draw_fine(
      across, down, std::span(reinterpret_cast<fine_pixel*>(rgba), count));
  return static_cast<uint32_t>(count * sizeof(fine_pixel));
}

uint32_t af_screen_text_columns(void) {
  return amberfolio::machine::text_columns;
}

uint32_t af_screen_text_rows(void) { return amberfolio::machine::text_rows; }

uint32_t af_machine_screen_text(const af_machine* handle, uint8_t* out,
                                uint32_t size, char* why, uint32_t why_max) {
  const machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  constexpr std::size_t needed =
      amberfolio::machine::text_cells * AF_SCREEN_TEXT_CELL_BYTES;
  if (out == nullptr || size < needed) {
    return AF_INVALID;
  }
  amberfolio::machine::text_grid grid{};
  const std::string_view said = amberfolio::machine::screen_text_trouble_name(
      amberfolio::machine::read_screen_text(*box, grid));
  const std::span<std::uint8_t> cells(out, needed);
  for (std::size_t i = 0; i < grid.size(); ++i) {
    cells[i * AF_SCREEN_TEXT_CELL_BYTES] = grid[i].code;
    cells[(i * AF_SCREEN_TEXT_CELL_BYTES) + 1] = grid[i].ink;
    cells[(i * AF_SCREEN_TEXT_CELL_BYTES) + 2] = grid[i].paper;
  }
  (void)copy_out(std::span<const char>(said.data(), said.size()), why, why_max);
  return AF_OK;
}

uint32_t af_machine_render_audio(af_machine* handle, float* out,
                                 uint32_t frames, uint32_t sample_rate) {
  machine* box = box_of(handle);
  if (box == nullptr || out == nullptr) {
    return 0;
  }
  const std::span<float> buffer(out, frames);
  return static_cast<uint32_t>(box->audio().render(buffer, sample_rate));
}

double af_machine_audio_underruns(const af_machine* handle) {
  const machine* box = box_of(handle);
  return box == nullptr ? 0.0 : static_cast<double>(box->audio().underruns());
}

double af_machine_audio_resyncs(const af_machine* handle) {
  const machine* box = box_of(handle);
  return box == nullptr ? 0.0 : static_cast<double>(box->audio().resyncs());
}

void af_machine_audio_log_edges(af_machine* handle, int32_t on) {
  machine* box = box_of(handle);
  if (box != nullptr) {
    box->audio().log_edges(on != 0);
  }
}

int32_t af_machine_audio_logging_edges(const af_machine* handle) {
  const machine* box = box_of(handle);
  return box != nullptr && box->audio().logging_edges() ? 1 : 0;
}

uint32_t af_machine_audio_read_edges(af_machine* handle, double* at,
                                     uint8_t* level, uint32_t max) {
  machine* box = box_of(handle);
  if (box == nullptr || at == nullptr || level == nullptr || max == 0) {
    return 0;
  }
  // Drained in batches into a fixed buffer on the stack, rather than
  // handing core's `read_edge_log` a span over the caller's memory: the
  // caller's is two parallel arrays and core's is one of pairs, so
  // something has to transpose, and doing it here keeps the shape core
  // owns out of the ABI's grammar (abi.h says why two arrays).
  std::array<amberfolio::machine::audio_edge, 64> batch{};
  uint32_t written = 0;
  while (written < max) {
    const std::size_t want = std::min<std::size_t>(batch.size(), max - written);
    const std::size_t got = box->audio().read_edge_log(
        std::span<amberfolio::machine::audio_edge>(batch.data(), want));
    if (got == 0) {
      break;
    }
    for (std::size_t i = 0; i < got; ++i) {
      at[written] = static_cast<double>(batch[i].at);
      level[written] = batch[i].level ? 1 : 0;
      ++written;
    }
  }
  return written;
}

double af_machine_audio_edges_dropped(const af_machine* handle) {
  const machine* box = box_of(handle);
  return box == nullptr ? 0.0
                        : static_cast<double>(box->audio().edge_log_dropped());
}

double af_machine_audio_edges_pending(const af_machine* handle) {
  const machine* box = box_of(handle);
  return box == nullptr ? 0.0
                        : static_cast<double>(box->audio().edge_log_pending());
}

uint32_t af_machine_post_key(af_machine* handle, uint32_t scancode,
                             int32_t down) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  // The 0x80 bit is the release bit on the wire and `down` carries it
  // here, so a code with it set is a host that has not read the contract.
  if (scancode == 0 || scancode > 0x7Fu) {
    return AF_INVALID;
  }
  box->post_key(static_cast<std::uint8_t>(scancode),
                down != 0 ? key_action::down : key_action::up);
  return AF_OK;
}

uint32_t af_machine_set_mouse(af_machine* handle, int32_t present) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  box->pointer().plug(present != 0);
  return AF_OK;
}

int32_t af_machine_mouse(const af_machine* handle) {
  const machine* box = box_of(handle);
  return box != nullptr && box->pointer().present() ? 1 : 0;
}

uint32_t af_machine_post_pointer(af_machine* handle, uint32_t x, uint32_t y) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  if (x >= amberfolio::machine::frame_width ||
      y >= amberfolio::machine::frame_height || !box->post_pointer(x, y)) {
    return AF_INVALID;
  }
  return AF_OK;
}

uint32_t af_machine_post_mouse_button(af_machine* handle, uint32_t button,
                                      int32_t down) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  if (button > AF_MOUSE_RIGHT ||
      !box->post_button(
          button == AF_MOUSE_LEFT ? mouse_button::left : mouse_button::right,
          down != 0)) {
    return AF_INVALID;
  }
  return AF_OK;
}

int32_t af_machine_mouse_cursor_shown(const af_machine* handle) {
  const machine* box = box_of(handle);
  return box != nullptr && box->pointer().present() && box->pointer().drawn()
             ? 1
             : 0;
}

uint32_t af_machine_set_wall_clock(af_machine* handle, uint32_t year,
                                   uint32_t month, uint32_t day, uint32_t hour,
                                   uint32_t minute, uint32_t second,
                                   uint32_t centisecond) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  if (year > 0xFFFFu || month > 0xFFu || day > 0xFFu || hour > 0xFFu ||
      minute > 0xFFu || second > 0xFFu || centisecond > 0xFFu) {
    return AF_INVALID;
  }

  const wall_time when{.year = static_cast<std::uint16_t>(year),
                       .month = static_cast<std::uint8_t>(month),
                       .day = static_cast<std::uint8_t>(day),
                       .weekday = 0,
                       .hour = static_cast<std::uint8_t>(hour),
                       .minute = static_cast<std::uint8_t>(minute),
                       .second = static_cast<std::uint8_t>(second),
                       .centisecond = static_cast<std::uint8_t>(centisecond)};
  return box->set_wall_time(when) ? AF_OK : AF_INVALID;
}

uint32_t af_machine_read_console(af_machine* handle, uint8_t* out,
                                 uint32_t max) {
  machine* box = box_of(handle);
  if (box == nullptr || out == nullptr) {
    return 0;
  }
  return static_cast<uint32_t>(
      box->console().read(std::span<uint8_t>(out, max)));
}

uint32_t af_machine_console_pending(const af_machine* handle) {
  const machine* box = box_of(handle);
  if (box == nullptr) {
    return 0;
  }
  return static_cast<uint32_t>(box->console().pending());
}

double af_machine_console_dropped(const af_machine* handle) {
  const machine* box = box_of(handle);
  if (box == nullptr) {
    return 0.0;
  }
  return static_cast<double>(box->console().dropped());
}

uint32_t af_machine_vfs_clear(af_machine* handle) {
  if (box_of(handle) == nullptr) {
    return AF_NO_MACHINE;
  }
  amberfolio::machine::memory_filesystem* fs = vfs_of(handle);
  if (fs == nullptr) {
    return AF_NO_FILESYSTEM;
  }
  fs->clear();
  return AF_OK;
}

uint32_t af_machine_vfs_put(af_machine* handle, const char* path,
                            const uint8_t* bytes, uint32_t size) {
  if (box_of(handle) == nullptr) {
    return AF_NO_MACHINE;
  }
  amberfolio::machine::memory_filesystem* fs = vfs_of(handle);
  if (fs == nullptr) {
    return AF_NO_FILESYSTEM;
  }
  if (bytes == nullptr && size != 0) {
    return AF_INVALID;
  }

  amberfolio::machine::dos_path where;
  if (!path_of(path, where) || where.is_root()) {
    return AF_INVALID;
  }
  const uint32_t parents = make_parents(*fs, where);
  if (parents != AF_OK) {
    return parents;
  }

  const auto made = fs->create(where);
  if (!made.ok()) {
    // The line #158 draws: a refusal about what the *machine* has left
    // (no entry in the table, no handle to open the file with) is
    // AF_NO_ROOM, and a refusal about what the caller asked for (a
    // directory already under that name) stays AF_INVALID. A host can
    // act on the first and cannot on the second.
    const bool out_of_room =
        made.error == amberfolio::machine::vfs_error::directory_full ||
        made.error == amberfolio::machine::vfs_error::too_many_open_files;
    return out_of_room ? AF_NO_ROOM : AF_INVALID;
  }

  bool whole = true;
  if (size != 0) {
    const auto wrote =
        fs->write(made.value, std::span<const uint8_t>(bytes, size));
    // A short count is the backend's honest answer to running out of room
    // (machine/vfs.h). A partly-written file is not the file the host
    // asked for, though, so this refuses — and takes the fragment away
    // again, because a half-written `START.EXE` sitting there under the
    // right name is precisely the plausible wrong answer PLAN.md §3 is
    // about.
    whole = wrote.ok() && wrote.value == size;
  }
  static_cast<void>(fs->close(made.value));
  if (!whole) {
    static_cast<void>(fs->unlink(where));
    // Bytes rather than entries — the arena is full, or this one file is
    // larger than one file may be. Both are room, not a bad argument.
    return AF_NO_ROOM;
  }
  return AF_OK;
}

uint32_t af_machine_vfs_count(const af_machine* handle) {
  const amberfolio::machine::memory_filesystem* fs = vfs_of(handle);
  if (fs == nullptr) {
    listed = 0;
    return 0;
  }
  // The one walk (see `listing` above). Everything the backend can hold
  // fits, so the count and the rows can never disagree.
  listed = amberfolio::machine::tree_files(*fs, listing);
  return static_cast<uint32_t>(listed);
}

uint32_t af_machine_vfs_name_at(const af_machine* handle, uint32_t index,
                                char* out, uint32_t max) {
  if (vfs_of(handle) == nullptr || index >= listed) {
    return 0;
  }
  return copy_out(listing[index].path.leaf().text(), out, max);
}

uint32_t af_machine_vfs_path_at(const af_machine* handle, uint32_t index,
                                char* out, uint32_t max) {
  if (vfs_of(handle) == nullptr || index >= listed) {
    return 0;
  }
  // Spelled by core, not here: a path in a listing and a path in a log
  // line are the same characters, which is what lets a reader compare a
  // listing against a file trace without translating between two
  // renderings (machine/report.h says why that matters).
  std::array<char, amberfolio::machine::dos_path_capacity> text{};
  const std::size_t length =
      amberfolio::machine::format_dos_path(listing[index].path, text);
  if (length >= text.size()) {
    return 0;
  }
  return copy_out(std::span<const char>(text.data(), length), out, max);
}

uint32_t af_machine_vfs_size_at(const af_machine* handle, uint32_t index) {
  if (vfs_of(handle) == nullptr || index >= listed) {
    return 0;
  }
  return listing[index].size;
}

uint32_t af_machine_vfs_size(const af_machine* handle, const char* path) {
  const amberfolio::machine::memory_filesystem* fs = vfs_of(handle);
  if (fs == nullptr) {
    return 0;
  }
  amberfolio::machine::dos_path where;
  if (!path_of(path, where) || where.is_root()) {
    return 0;
  }
  const auto seen = fs->stat(where);
  if (!seen.ok() || seen.value.is_directory) {
    return 0;
  }
  return seen.value.size;
}

uint32_t af_machine_vfs_get(af_machine* handle, const char* path, uint8_t* out,
                            uint32_t max) {
  if (box_of(handle) == nullptr) {
    return AF_NO_MACHINE;
  }
  amberfolio::machine::memory_filesystem* fs = vfs_of(handle);
  if (fs == nullptr) {
    return AF_NO_FILESYSTEM;
  }
  if (out == nullptr && max != 0) {
    return AF_INVALID;
  }
  amberfolio::machine::dos_path where;
  if (!path_of(path, where) || where.is_root()) {
    return AF_INVALID;
  }
  const auto seen = fs->stat(where);
  if (!seen.ok() || seen.value.is_directory) {
    return AF_INVALID;
  }
  // The buffer, before a byte is read. A short answer would be a caller
  // holding a prefix of a file and no way to know it — the plausible
  // wrong answer PLAN.md §3 is about, in the one direction where the
  // caller is the browser rather than the program.
  if (seen.value.size > max) {
    return AF_NO_ROOM;
  }
  const auto read = amberfolio::machine::read_file(
      *fs, where, std::span<uint8_t>(out, seen.value.size));
  if (!read.ok() || read.value != seen.value.size) {
    return AF_INVALID;
  }
  return AF_OK;
}

uint32_t af_machine_vfs_remove(af_machine* handle, const char* path) {
  if (box_of(handle) == nullptr) {
    return AF_NO_MACHINE;
  }
  amberfolio::machine::memory_filesystem* fs = vfs_of(handle);
  if (fs == nullptr) {
    return AF_NO_FILESYSTEM;
  }
  amberfolio::machine::dos_path where;
  if (!path_of(path, where) || where.is_root()) {
    return AF_INVALID;
  }
  // `unlink()` already refuses a directory, the root and a file with a
  // handle open on it (machine/vfs.h). Every one of those is the caller
  // asking for something this call does not do, so they are one answer
  // here — abi.h says which they are.
  return fs->unlink(where) == amberfolio::machine::vfs_error::none ? AF_OK
                                                                   : AF_INVALID;
}

double af_machine_vfs_bytes_used(const af_machine* handle) {
  const amberfolio::machine::memory_filesystem* fs = vfs_of(handle);
  return fs == nullptr ? 0.0 : static_cast<double>(fs->bytes_used());
}

double af_machine_vfs_generation(const af_machine* handle) {
  // The disk the host puts files on, as every other call in the family
  // answers about. The machine reads it through the launcher's view
  // (launcher_view.h, #404), and that view's own counter moves only for
  // what the program does through it; every change, the program's and
  // the host's, lands on the disk underneath and moves this one. A
  // machine with none answers zero, which is also what a filesystem
  // nothing has happened to answers; abi.h says why that is not an
  // ambiguity a caller can be hurt by.
  const amberfolio::machine::memory_filesystem* fs = vfs_of(handle);
  return fs == nullptr ? 0.0 : static_cast<double>(fs->generation());
}

uint32_t af_machine_vfs_fingerprint(af_machine* handle, const char* name,
                                    char* out, uint32_t max) {
  amberfolio::machine::memory_filesystem* fs = vfs_of(handle);
  if (fs == nullptr) {
    return 0;
  }
  amberfolio::machine::dos_path where;
  if (!path_of(name, where) || where.is_root()) {
    return 0;
  }
  const auto digest = amberfolio::machine::fingerprint_file(*fs, where);
  if (!digest.ok()) {
    return 0;
  }
  std::array<char, amberfolio::sha256_digest::text_length + 1> text{};
  if (amberfolio::format_hex(digest.value, text) == 0) {
    return 0;
  }
  return copy_out(std::span<const char>(text.data(),
                                        amberfolio::sha256_digest::text_length),
                  out, max);
}

namespace {

/// Both loads: `treat_as` null is the plain one.
uint32_t load_from_vfs(af_machine* handle, const char* name,
                       const char* command_tail,
                       const amberfolio::machine::edition* treat_as) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  amberfolio::machine::memory_filesystem* fs = vfs_of(handle);
  if (fs == nullptr) {
    return AF_NO_FILESYSTEM;
  }

  last_load_error = amberfolio::machine::loader_error::none;

  amberfolio::machine::dos_path where;
  if (!path_of(name, where) || where.is_root()) {
    return AF_INVALID;
  }

  // Bounded by what a PSP can hold (machine/loader.h): a longer tail is
  // `loader_error::command_tail_too_long` there, and refusing it here
  // means the same answer without reading past the end of whatever the
  // host actually passed.
  std::size_t tail_length = 0;
  if (command_tail != nullptr &&
      !text_length(command_tail,
                   amberfolio::machine::psp::command_tail_max_length,
                   tail_length)) {
    return AF_INVALID;
  }

  const auto loaded = amberfolio::machine::launch_program(
      *box, *fs, where,
      std::span<const char>(command_tail == nullptr ? "" : command_tail,
                            tail_length),
      treat_as);
  if (!loaded.ok()) {
    last_load_error = loaded.error;
    return AF_INVALID;
  }

  // The card the program looks for, before the machine's first step.
  if (const amberfolio::machine::edition* known = box->seams().known_edition();
      known != nullptr && known->sound_blaster && devices_live != nullptr) {
    devices_live->fit_sound_blaster(*box);
  }

  // The program is known to the seam engine by now (machine/launch.h):
  // a host that loaded one and forgot to say which would be a host whose
  // seams are all unavailable for a reason nothing explains.
  return AF_OK;
}

}  // namespace

uint32_t af_machine_load_from_vfs(af_machine* handle, const char* name,
                                  const char* command_tail) {
  return load_from_vfs(handle, name, command_tail, nullptr);
}

uint32_t af_machine_load_from_vfs_as(af_machine* handle, const char* name,
                                     const char* command_tail,
                                     const char* word) {
  if (box_of(handle) == nullptr) {
    return AF_NO_MACHINE;
  }
  std::size_t length = 0;
  if (word == nullptr || !text_length(word, max_name_text, length)) {
    return AF_INVALID;
  }
  const amberfolio::machine::edition* as =
      amberfolio::machine::find_edition_by_word({word, length});
  if (as == nullptr) {
    return AF_UNRECOGNIZED;
  }
  return load_from_vfs(handle, name, command_tail, as);
}

uint32_t af_machine_edition(const af_machine* handle, char* out, uint32_t max) {
  const machine* box = box_of(handle);
  if (box == nullptr) {
    return 0;
  }
  const amberfolio::machine::edition* known = box->seams().known_edition();
  if (known == nullptr) {
    return 0;
  }
  return copy_out(std::span<const char>(known->name.data(), known->name.size()),
                  out, max);
}

uint32_t af_machine_edition_speed(const af_machine* handle) {
  const machine* box = box_of(handle);
  const amberfolio::machine::edition* known =
      box == nullptr ? nullptr : box->seams().known_edition();
  return static_cast<uint32_t>(
      known == nullptr ? amberfolio::machine::default_speed : known->speed);
}

uint32_t af_machine_program_fingerprint(const af_machine* handle, char* out,
                                        uint32_t max) {
  const machine* box = box_of(handle);
  if (box == nullptr || !box->seams().have_program()) {
    return 0;
  }
  std::array<char, amberfolio::sha256_digest::text_length + 1> text{};
  if (amberfolio::format_hex(box->seams().program(), text) == 0) {
    return 0;
  }
  return copy_out(std::span<const char>(text.data(),
                                        amberfolio::sha256_digest::text_length),
                  out, max);
}

uint32_t af_machine_seam_count(const af_machine* handle) {
  const machine* box = box_of(handle);
  return box == nullptr ? 0 : static_cast<uint32_t>(box->seams().count());
}

uint32_t af_machine_seam_id(const af_machine* handle, uint32_t index, char* out,
                            uint32_t max) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0;
  }
  const std::string_view id = box->seams().status(index).id;
  return copy_out(std::span<const char>(id.data(), id.size()), out, max);
}

uint32_t af_machine_seam_about(const af_machine* handle, uint32_t index,
                               char* out, uint32_t max) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0;
  }
  const std::string_view about = box->seams().status(index).about;
  return copy_out(std::span<const char>(about.data(), about.size()), out, max);
}

uint32_t af_machine_seam_state(const af_machine* handle, uint32_t index) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return AF_SEAM_NONE;
  }
  return static_cast<uint32_t>(box->seams().status(index).state);
}

uint32_t af_machine_seam_reason(const af_machine* handle, uint32_t index,
                                char* out, uint32_t max) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0;
  }
  const std::string_view why =
      amberfolio::machine::seam_reason_name(box->seams().status(index).reason);
  return copy_out(std::span<const char>(why.data(), why.size()), out, max);
}

uint32_t af_machine_seam_reading(const af_machine* handle, uint32_t index,
                                 char* out, uint32_t max) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0;
  }
  const amberfolio::machine::seam_status row = box->seams().status(index);
  const std::string_view say = amberfolio::machine::seam_reading_text(
      amberfolio::machine::seam_reading_of(row));
  return copy_out(std::span<const char>(say.data(), say.size()), out, max);
}

int32_t af_machine_seam_armed(const af_machine* handle, uint32_t index) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0;
  }
  return box->seams().status(index).armed ? 1 : 0;
}

double af_machine_seam_fired(const af_machine* handle, uint32_t index) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0.0;
  }
  return static_cast<double>(box->seams().status(index).fired);
}

uint32_t af_machine_seam_enable(af_machine* handle, const char* id) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  std::size_t length = 0;
  if (!text_length(id, 64, length)) {
    return AF_INVALID;
  }
  return box->seams().enable(std::string_view(id, length)) ==
                 amberfolio::machine::seam_reason::none
             ? AF_OK
             : AF_INVALID;
}

uint32_t af_machine_seam_disable(af_machine* handle, const char* id) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  std::size_t length = 0;
  if (!text_length(id, 64, length)) {
    return AF_INVALID;
  }
  return box->seams().disable(std::string_view(id, length)) ==
                 amberfolio::machine::seam_reason::none
             ? AF_OK
             : AF_INVALID;
}

int32_t af_machine_seam_view(const af_machine* handle, uint32_t index) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0;
  }
  return box->seams().status(index).view ? 1 : 0;
}

int32_t af_machine_seam_starts_on(const af_machine* handle, uint32_t index) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0;
  }
  return box->seams().status(index).starts_on ? 1 : 0;
}

uint32_t af_machine_seam_setting_name(const af_machine* handle, uint32_t index,
                                      uint32_t which, char* out, uint32_t max) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0;
  }
  const amberfolio::machine::seam_definition* seam =
      box->seams().find(box->seams().status(index).id);
  if (seam == nullptr || !seam->setting.present()) {
    return 0;
  }
  std::string_view text;
  if (which == AF_SEAM_SETTING_NAME) {
    text = seam->setting.name;
  } else if (which == AF_SEAM_SETTING_UNIT) {
    text = seam->setting.unit;
  } else {
    return 0;
  }
  return copy_out(std::span<const char>(text.data(), text.size()), out, max);
}

uint32_t af_machine_seam_setting_limit(const af_machine* handle, uint32_t index,
                                       uint32_t which) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0;
  }
  const amberfolio::machine::seam_definition* seam =
      box->seams().find(box->seams().status(index).id);
  if (seam == nullptr || !seam->setting.present()) {
    return 0;
  }
  switch (which) {
    case AF_SEAM_SETTING_MINIMUM:
      return seam->setting.minimum;
    case AF_SEAM_SETTING_MAXIMUM:
      return seam->setting.maximum;
    case AF_SEAM_SETTING_STEP:
      return seam->setting.step;
    case AF_SEAM_SETTING_INITIAL:
      return seam->setting.initial;
    default:
      return 0;
  }
}

uint32_t af_machine_seam_setting(const af_machine* handle, uint32_t index) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0;
  }
  return box->seams().setting(box->seams().status(index).id);
}

uint32_t af_machine_seam_set_setting(af_machine* handle, const char* id,
                                     uint32_t value) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  std::size_t length = 0;
  if (!text_length(id, 64, length) || value > 0xFFFFU) {
    return AF_INVALID;
  }
  return box->seams().set_setting(std::string_view(id, length),
                                  static_cast<std::uint16_t>(value)) ==
                 amberfolio::machine::seam_reason::none
             ? AF_OK
             : AF_INVALID;
}

int32_t af_machine_seam_triggered(const af_machine* handle, uint32_t index) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0;
  }
  return box->seams().status(index).trigger ? 1 : 0;
}

int32_t af_machine_seam_waiting(const af_machine* handle, uint32_t index) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0;
  }
  return box->seams().status(index).waiting ? 1 : 0;
}

double af_machine_seam_reached(const af_machine* handle, uint32_t index) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0.0;
  }
  return static_cast<double>(box->seams().status(index).reached);
}

double af_machine_seam_waited(const af_machine* handle, uint32_t index) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0.0;
  }
  return static_cast<double>(box->seams().status(index).waited);
}

double af_machine_seam_pulled_at(const af_machine* handle, uint32_t index) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0.0;
  }
  return static_cast<double>(box->seams().status(index).pulled_at);
}

uint32_t af_machine_seam_pull(af_machine* handle, const char* id) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  std::size_t length = 0;
  if (!text_length(id, 64, length)) {
    return AF_INVALID;
  }
  // The machine's own clock stamps the pull, never the caller's: a
  // latency measured against a tick a host chose would be a measurement
  // of the host (machine/clock.h).
  return box->seams().pull(std::string_view(id, length), box->time()) ==
                 amberfolio::machine::seam_reason::none
             ? AF_OK
             : AF_INVALID;
}

double af_machine_seam_host_calls(const af_machine* handle, uint32_t which) {
  const machine* box = box_of(handle);
  if (box == nullptr || which >= amberfolio::machine::seam_host_service_count) {
    return 0.0;
  }
  return static_cast<double>(box->seams().host_calls(
      static_cast<amberfolio::machine::seam_host_service>(which)));
}

uint32_t af_machine_seam_host_argument(const af_machine* handle,
                                       uint32_t which) {
  const machine* box = box_of(handle);
  if (box == nullptr || which >= amberfolio::machine::seam_host_service_count) {
    return 0;
  }
  return box->seams().host_argument(
      static_cast<amberfolio::machine::seam_host_service>(which));
}

uint32_t af_machine_load_error(const af_machine* handle) {
  if (box_of(handle) == nullptr) {
    return AF_NO_MACHINE;
  }
  return static_cast<uint32_t>(last_load_error);
}

uint32_t af_machine_set_current_directory(af_machine* handle,
                                          const char* path) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  amberfolio::machine::memory_filesystem* fs = vfs_of(handle);
  if (fs == nullptr) {
    return AF_NO_FILESYSTEM;
  }
  // The root is a directory like any other here: `\` and the empty
  // string both name it, and making it current puts a machine back where
  // every run before #397 was.
  amberfolio::machine::dos_path where;
  if (!path_of(path, where)) {
    return AF_INVALID;
  }
  return box->dos().set_current_directory(*fs, where) ==
                 amberfolio::machine::vfs_error::none
             ? AF_OK
             : AF_INVALID;
}

uint32_t af_machine_current_directory(const af_machine* handle, char* out,
                                      uint32_t max) {
  const machine* box = box_of(handle);
  if (box == nullptr) {
    return 0;
  }
  std::array<char, amberfolio::machine::dos_path_capacity> text{};
  const std::size_t length = amberfolio::machine::format_dos_path(
      box->dos().current_directory(), text);
  if (length >= text.size()) {
    return 0;
  }
  return copy_out(std::span<const char>(text.data(), length), out, max);
}

uint32_t af_machine_save_directory(const af_machine* handle, char* out,
                                   uint32_t max) {
  const amberfolio::machine::save_directory_answer saves = saves_of(handle);
  if (!saves.ok()) {
    return 0;
  }
  std::array<char, amberfolio::machine::dos_path_capacity> text{};
  const std::size_t length =
      amberfolio::machine::format_dos_path(saves.directory, text);
  if (length >= text.size()) {
    return 0;
  }
  return copy_out(std::span<const char>(text.data(), length), out, max);
}

uint32_t af_machine_save_directory_trouble(const af_machine* handle, char* out,
                                           uint32_t max) {
  if (box_of(handle) == nullptr) {
    return 0;
  }
  const std::string_view name =
      amberfolio::machine::save_directory_trouble_name(
          saves_of(handle).trouble);
  return copy_out(std::span<const char>(name.data(), name.size()), out, max);
}

uint32_t af_machine_present_document(af_machine* handle, const uint8_t* bytes,
                                     uint32_t size, char* out, uint32_t max) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  if (bytes == nullptr || size == 0 || out == nullptr ||
      max < amberfolio::sha256_digest::text_length + 1) {
    return AF_INVALID;
  }
  const amberfolio::sha256_digest digest =
      amberfolio::sha256(std::span<const uint8_t>(bytes, size));
  std::array<char, amberfolio::sha256_digest::text_length + 1> text{};
  if (amberfolio::format_hex(digest, text) == 0) {
    return AF_INVALID;
  }
  // Written whatever the answer, and abi.h says why: a player holding an
  // edition this build does not know can be shown the fingerprint of the
  // file they hold, which is what turns "this does not work" into a line
  // somebody can add to the table.
  static_cast<void>(
      copy_out(std::span<const char>(text.data(),
                                     amberfolio::sha256_digest::text_length),
               out, max));
  return box->seams().present_document(digest) == nullptr ? AF_UNRECOGNIZED
                                                          : AF_OK;
}

uint32_t af_machine_code_wheel_answered(const af_machine* handle) {
  const machine* box = box_of(handle);
  return box != nullptr && box->seams().code_wheel_answered() ? 1u : 0u;
}

uint32_t af_machine_set_code_wheel_answered(af_machine* handle, int answered) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  box->seams().set_code_wheel_answered(answered != 0);
  return AF_OK;
}

uint32_t af_machine_text_entry(const af_machine* handle) {
  const machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_TEXT_ENTRY_UNKNOWN;
  }
  using amberfolio::machine::text_entry;
  switch (amberfolio::machine::text_entry_now(*box)) {
    case text_entry::not_reading:
      return AF_TEXT_ENTRY_NOT_READING;
    case text_entry::reading:
      return AF_TEXT_ENTRY_READING;
    case text_entry::unknown:
      break;
  }
  return AF_TEXT_ENTRY_UNKNOWN;
}

uint32_t af_machine_attention(const af_machine* handle) {
  const machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_ATTENTION_NONE;
  }
  using amberfolio::machine::attention;
  switch (amberfolio::machine::attention_now(*box)) {
    case attention::message:
      return AF_ATTENTION_MESSAGE;
    case attention::fight:
      return AF_ATTENTION_FIGHT;
    case attention::none:
      break;
  }
  return AF_ATTENTION_NONE;
}

uint32_t af_machine_scene_json(const af_machine* handle, char* out,
                               uint32_t cap) {
  amberfolio::machine::scene now{};
  if (const machine* box = box_of(handle); box != nullptr) {
    (void)amberfolio::machine::read_scene(*box, now);
  }
  const std::span<char> into =
      out == nullptr ? std::span<char>{} : std::span<char>(out, cap);
  return static_cast<uint32_t>(amberfolio::machine::scene_json(now, into));
}

uint32_t af_machine_document_count(const af_machine* handle) {
  const machine* box = box_of(handle);
  return box == nullptr ? 0
                        : static_cast<uint32_t>(box->seams().document_count());
}

uint32_t af_machine_document_name_at(const af_machine* handle, uint32_t index,
                                     char* out, uint32_t max) {
  const machine* box = box_of(handle);
  if (box == nullptr) {
    return 0;
  }
  const amberfolio::machine::document_edition* document =
      box->seams().document_at(index);
  if (document == nullptr) {
    return 0;
  }
  return copy_out(
      std::span<const char>(document->name.data(), document->name.size()), out,
      max);
}

uint32_t af_machine_document_kind_at(const af_machine* handle, uint32_t index,
                                     char* out, uint32_t max) {
  const machine* box = box_of(handle);
  if (box == nullptr) {
    return 0;
  }
  const amberfolio::machine::document_edition* document =
      box->seams().document_at(index);
  if (document == nullptr) {
    return 0;
  }
  // Core's own word for the kind, the one `af_machine_seam_gate` writes
  // into a seam's `waits for` column: a host comparing the two is
  // comparing the same spelling.
  const std::string_view name =
      amberfolio::machine::document_kind_name(document->kind);
  return copy_out(std::span<const char>(name.data(), name.size()), out, max);
}

uint32_t af_machine_seam_gate(const af_machine* handle, uint32_t index,
                              char* out, uint32_t max) {
  const machine* box = box_of(handle);
  if (box == nullptr || index >= box->seams().count()) {
    return 0;
  }
  const amberfolio::machine::seam_definition* seam =
      box->seams().find(box->seams().status(index).id);
  if (seam == nullptr) {
    return 0;
  }
  const std::string_view name =
      amberfolio::machine::document_kind_name(seam->gate);
  return copy_out(std::span<const char>(name.data(), name.size()), out, max);
}

uint32_t af_machine_save_layer_slots(const af_machine* handle, char* out,
                                     uint32_t max) {
  const amberfolio::machine::save_layer* layer = layer_of(handle);
  if (layer == nullptr) {
    return 0;
  }
  return copy_out(
      std::span<const char>(layer->slots.data(), layer->slots.size()), out,
      max);
}

uint32_t af_machine_save_layer_members(const af_machine* handle) {
  const amberfolio::machine::save_layer* layer = layer_of(handle);
  return layer == nullptr ? 0 : layer->members;
}

uint32_t af_machine_save_layer_count(const af_machine* handle) {
  const amberfolio::machine::save_layer* layer = layer_of(handle);
  return layer == nullptr ? 0 : static_cast<uint32_t>(layer->files.size());
}

uint32_t af_machine_save_layer_pattern_at(const af_machine* handle,
                                          uint32_t index, char* out,
                                          uint32_t max) {
  amberfolio::machine::save_layer_places places;
  const amberfolio::machine::save_file* file = file_at(handle, index, places);
  if (file == nullptr) {
    return 0;
  }
  // With its directory in front: `SAVE\SAVGAM<S>.DAT` on the archive
  // release, exactly the spelling this answered before the rows had
  // directories, and `POOLRAD\SAVGAM<S>.DAT` on a copy that saves there.
  std::array<char, amberfolio::machine::save_pattern_capacity> spelled{};
  const std::size_t length =
      amberfolio::machine::spell_save_pattern(*file, places, spelled);
  if (length == 0) {
    return 0;
  }
  return copy_out(std::span<const char>(spelled.data(), length), out, max);
}

uint32_t af_machine_save_layer_kind_at(const af_machine* handle, uint32_t index,
                                       char* out, uint32_t max) {
  const amberfolio::machine::save_file* file = file_at(handle, index);
  if (file == nullptr) {
    return 0;
  }
  const std::string_view name =
      amberfolio::machine::save_file_kind_name(file->kind);
  return copy_out(std::span<const char>(name.data(), name.size()), out, max);
}

uint32_t af_machine_save_layer_about_at(const af_machine* handle,
                                        uint32_t index, char* out,
                                        uint32_t max) {
  const amberfolio::machine::save_file* file = file_at(handle, index);
  if (file == nullptr) {
    return 0;
  }
  return copy_out(std::span<const char>(file->about.data(), file->about.size()),
                  out, max);
}

int32_t af_machine_save_layer_required_at(const af_machine* handle,
                                          uint32_t index) {
  const amberfolio::machine::save_file* file = file_at(handle, index);
  return (file != nullptr && file->required) ? 1 : 0;
}

uint32_t af_machine_save_layer_row_of(const af_machine* handle,
                                      const char* path) {
  const amberfolio::machine::save_layer_row found = row_of(handle, path);
  if (found.file == nullptr) {
    return AF_SAVE_LAYER_NO_ROW;
  }
  return static_cast<uint32_t>(found.index);
}

uint32_t af_machine_save_layer_slot_of(const af_machine* handle,
                                       const char* path) {
  return static_cast<uint32_t>(
      static_cast<unsigned char>(row_of(handle, path).slot));
}

uint32_t af_machine_save_layer_member_of(const af_machine* handle,
                                         const char* path) {
  return row_of(handle, path).member;
}

uint32_t af_machine_write_memory(af_machine* handle, uint32_t address,
                                 const uint8_t* bytes, uint32_t size) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  if (bytes == nullptr) {
    return AF_INVALID;
  }
  const std::span<std::uint8_t> ram = box->memory().ram();
  if (address > ram.size() || size > ram.size() - address) {
    return AF_INVALID;
  }

  const std::span<const std::uint8_t> source(bytes, size);
  for (std::size_t i = 0; i < source.size(); ++i) {
    ram[address + i] = source[i];
  }
  return AF_OK;
}

uint32_t af_machine_read_memory(af_machine* handle, uint32_t address,
                                uint8_t* out, uint32_t size) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  if (out == nullptr) {
    return AF_INVALID;
  }
  const std::span<const std::uint8_t> ram = box->memory().ram();
  if (address > ram.size() || size > ram.size() - address) {
    return AF_INVALID;
  }

  const std::span<std::uint8_t> destination(out, size);
  for (std::size_t i = 0; i < destination.size(); ++i) {
    destination[i] = ram[address + i];
  }
  return AF_OK;
}

uint32_t af_machine_set_entry(af_machine* handle, uint32_t cs, uint32_t ip,
                              uint32_t ss, uint32_t sp) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  if (cs > 0xFFFFu || ip > 0xFFFFu || ss > 0xFFFFu || sp > 0xFFFFu) {
    return AF_INVALID;
  }

  amberfolio::cpu::registers& regs = box->processor().regs();
  regs[amberfolio::cpu::sreg::cs] = static_cast<std::uint16_t>(cs);
  regs.ip = static_cast<std::uint16_t>(ip);
  regs[amberfolio::cpu::sreg::ss] = static_cast<std::uint16_t>(ss);
  regs[amberfolio::cpu::reg16::sp] = static_cast<std::uint16_t>(sp);
  return AF_OK;
}

uint32_t af_machine_state_hash(const af_machine* handle, char* out,
                               uint32_t max) {
  const machine* box = box_of(handle);
  if (box == nullptr || out == nullptr ||
      max < amberfolio::sha256_digest::text_length + 1) {
    return 0;
  }
  const state_hashes hashes = hash_state(*box);
  return static_cast<uint32_t>(
      amberfolio::format_hex(hashes.whole, std::span<char>(out, max)));
}

uint32_t af_machine_verify_recording(af_machine* handle, const char* text,
                                     uint32_t length, char* out, uint32_t max) {
  machine* box = box_of(handle);
  if (box == nullptr) {
    return AF_NO_MACHINE;
  }
  if (text == nullptr) {
    return AF_INVALID;
  }

  // The player is the caller's in core so that a host can read its
  // report whichever way it went; here it is this call's, because the
  // report is the only thing the ABI hands back and it is handed back
  // now.
  //
  // In static storage rather than on the stack, for the reason `storage`
  // above is: a player keeps the whole manifest in fixed storage
  // (`replay_max_manifest_entries` bounded paths since #155), which is
  // some tens of kilobytes, and the stack this is called on is a wasm
  // module's. `load()` is the first thing `verify_recording` does and it
  // resets the player, so one that outlives the call carries nothing
  // into the next.
  const verify_result result =
      verify_recording(*box, box->vfs(), std::span<const char>(text, length),
                       amberfolio::machine::renderer::frame_period, verifier);

  if (out != nullptr && max != 0) {
    static_cast<void>(verifier.report(std::span<char>(out, max)));
  }
  return result.ok() ? AF_OK : AF_INVALID;
}

// --- The on-screen keyboard (machine/screen_keyboard.h, #377) ----------

uint32_t af_screen_keyboard_layouts(void) {
  return static_cast<uint32_t>(osk::layouts().size());
}

uint32_t af_screen_keyboard_name(uint32_t layout, char* out, uint32_t max) {
  const osk::layout* which = layout_at(layout);
  if (which == nullptr) {
    return 0;
  }
  return copy_out(std::span<const char>(which->name.data(), which->name.size()),
                  out, max);
}

uint32_t af_screen_keyboard_about(uint32_t layout, char* out, uint32_t max) {
  const osk::layout* which = layout_at(layout);
  if (which == nullptr) {
    return 0;
  }
  return copy_out(
      std::span<const char>(which->about.data(), which->about.size()), out,
      max);
}

uint32_t af_screen_keyboard_unit(void) { return osk::unit; }

uint32_t af_screen_keyboard_rows(uint32_t layout) {
  const osk::layout* which = layout_at(layout);
  return which == nullptr ? 0 : which->rows;
}

uint32_t af_screen_keyboard_width(uint32_t layout) {
  const osk::layout* which = layout_at(layout);
  return which == nullptr ? 0 : which->width;
}

uint32_t af_screen_keyboard_keys(uint32_t layout) {
  const osk::layout* which = layout_at(layout);
  return which == nullptr ? 0 : static_cast<uint32_t>(which->keys.size());
}

uint32_t af_screen_keyboard_focus(uint32_t layout) {
  const osk::layout* which = layout_at(layout);
  if (which == nullptr) {
    return AF_NO_KEY;
  }
  const std::size_t focus = osk::default_focus(*which);
  return focus == osk::no_key ? AF_NO_KEY : static_cast<uint32_t>(focus);
}

uint32_t af_screen_keyboard_key_label(uint32_t layout, uint32_t key, char* out,
                                      uint32_t max) {
  const osk::key* one = osk_key_at(layout, key);
  if (one == nullptr) {
    return 0;
  }
  return copy_out(std::span<const char>(one->label.data(), one->label.size()),
                  out, max);
}

uint32_t af_screen_keyboard_key_scancode(uint32_t layout, uint32_t key) {
  const osk::key* one = osk_key_at(layout, key);
  return one == nullptr ? 0 : one->scancode;
}

uint32_t af_screen_keyboard_key_row(uint32_t layout, uint32_t key) {
  const osk::key* one = osk_key_at(layout, key);
  return one == nullptr ? 0 : one->row;
}

uint32_t af_screen_keyboard_key_column(uint32_t layout, uint32_t key) {
  const osk::key* one = osk_key_at(layout, key);
  return one == nullptr ? 0 : one->column;
}

uint32_t af_screen_keyboard_key_width(uint32_t layout, uint32_t key) {
  const osk::key* one = osk_key_at(layout, key);
  return one == nullptr ? 0 : one->width;
}

uint32_t af_screen_keyboard_key_latch(uint32_t layout, uint32_t key) {
  const osk::key* one = osk_key_at(layout, key);
  if (one == nullptr) {
    return 0;
  }
  return static_cast<uint32_t>(osk::latch_of(one->scancode));
}

uint32_t af_screen_keyboard_key_at(uint32_t layout, uint32_t row,
                                   uint32_t column) {
  const osk::layout* which = layout_at(layout);
  if (which == nullptr || row > 0xFFU || column > 0xFFFFU) {
    return AF_NO_KEY;
  }
  const std::size_t found = osk::key_at(*which, static_cast<std::uint8_t>(row),
                                        static_cast<std::uint16_t>(column));
  return found == osk::no_key ? AF_NO_KEY : static_cast<uint32_t>(found);
}

uint32_t af_screen_keyboard_move(uint32_t layout, uint32_t key,
                                 uint32_t where) {
  const osk::layout* which = layout_at(layout);
  if (which == nullptr || where > static_cast<uint32_t>(osk::nav::down)) {
    return AF_NO_KEY;
  }
  // `AF_NO_KEY` in means "nothing is focused yet", which core spells as
  // its own `no_key` and answers with the layout's starting focus.
  const std::size_t from =
      key == AF_NO_KEY ? osk::no_key : static_cast<std::size_t>(key);
  const std::size_t found =
      osk::move(*which, from, static_cast<osk::nav>(where));
  return found == osk::no_key ? AF_NO_KEY : static_cast<uint32_t>(found);
}

uint32_t af_screen_keyboard_latch_of(uint32_t scancode) {
  if (scancode > 0xFFU) {
    return 0;
  }
  return static_cast<uint32_t>(
      osk::latch_of(static_cast<std::uint8_t>(scancode)));
}

uint32_t af_screen_keyboard_commit_scancode(uint32_t scancode, uint32_t latched,
                                            uint32_t* events, uint32_t max,
                                            uint32_t* latched_after) {
  const osk::commit made =
      scancode > 0xFFU
          ? osk::commit{}
          : osk::commit_scancode(static_cast<std::uint8_t>(scancode),
                                 static_cast<std::uint8_t>(latched & 0xFFU));
  const uint32_t count = pack_commit(made, events, max);
  if (latched_after != nullptr) {
    *latched_after = count == 0 ? latched : made.latched;
  }
  return count;
}

uint32_t af_screen_keyboard_commit(uint32_t layout, uint32_t key,
                                   uint32_t latched, uint32_t* events,
                                   uint32_t max, uint32_t* latched_after) {
  const osk::layout* which = layout_at(layout);
  if (which == nullptr) {
    return 0;
  }
  const osk::commit made = osk::commit_key(
      *which, key == AF_NO_KEY ? osk::no_key : static_cast<std::size_t>(key),
      static_cast<std::uint8_t>(latched & 0xFFU));
  const uint32_t count = pack_commit(made, events, max);
  // The mask is written whether or not the events fitted: a host whose
  // buffer was too small posts nothing, and a mask that had moved anyway
  // would be a latch it never pressed.
  if (latched_after != nullptr) {
    *latched_after = count == 0 ? latched : made.latched;
  }
  return count;
}

uint32_t af_screen_keyboard_release(uint32_t latched, uint32_t* events,
                                    uint32_t max) {
  return pack_commit(
      osk::release_latched(static_cast<std::uint8_t>(latched & 0xFFU)), events,
      max);
}

}  // extern "C"

namespace amberfolio {

machine::diagnostic_log* af_machine_log_unwrap(af_machine* box) noexcept {
  return box == nullptr ? nullptr : &box->log;
}

machine::machine* af_machine_unwrap(af_machine* box) noexcept {
  return box_of(box);
}

}  // namespace amberfolio
