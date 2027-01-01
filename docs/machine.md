# Extending the machine

The sibling of [`cpu-implementation.md`](cpu-implementation.md): adding
a device, adding a BIOS or DOS service, or working out where a new piece
of hardware belongs.

> A **device** answers bus cycles inside the ports and memory it claimed.
> A **service** is a native function behind an interrupt vector. Neither
> knows about the other, and neither invents an answer it does not have.

## 1. The layer in ten minutes

Headers under `core/include/amberfolio/machine/`; each is commented at
length.

- **`machine.h`**: `machine` owns the RAM, the maps, the devices, the
  scheduler, the service floor and the processor, and **is the
  `cpu::bus`**. A memory cycle arrives at `machine::read_memory`, the
  memory map classifies the address, and it goes to RAM, a device, or
  nowhere. The processor skips the asking for the RAM below the first
  window (`memory_map::plain()`), which is nearly every access there is. `step()` is one scheduling step; `run(until)` steps until
  virtual time reaches a tick.
- **`memory_map.h`, `port_map.h`**: an address is `ram`, `rom`,
  `device` or `open_bus`; a port is a device or nothing. Unclaimed space
  reads `0xFF` and swallows writes, and the first touch of each 4 KiB
  page and each port is reported once per reset. `memory().ram()` is the
  back door for the machine's own writers (loader, BIOS setup, tests),
  bypassing device routing and the ROM refusal.
- **`device.h`**: `claims()`, `read_port`/`write_port`/`read_memory`/
  `write_memory`, `reset()`, `report_fault()`. No time on this interface
  (§4).
- **`ega.h`**: beside its bus cycles the card has read-only introspection
  (`plane_byte()`, `latches()`, `map_mask()`, the palette) and one native
  setter, `restore_latches()`: what a seam's stop, which runs at no known
  instruction, uses to leave the read path as it found it after reading
  the screen (`docs/modern-controls.md`, the selection block, #655).
  `ega::of(box.memory().owner(0xA0000))` finds the card among a
  machine's devices.
- **`service_floor.h`**: the IVT and BDA are real memory. Every provided
  vector points at a one-byte `IRET` stub in segment F000; the machine
  compares CS at each step boundary, runs the native handler when
  execution reaches a stub, and lets the CPU execute the `IRET`. A
  program that hooks a vector works by construction.
  `service_floor::reset()` is the power-on self test: it lays down the vector table, stubs and BDA, then
  programs PIT channel 0 at 18.2 Hz and the 8259's ICW sequence through
  real bus cycles, then clears the display buffer through the video
  card's own write pipeline. A missing half of that shows as a boot that
  stops making progress with nothing logged, since log-don't-fake cannot
  catch a program that never asked.
- **`platform.h`**: the seam to the hosts. **Core to host is pulled;
  host to core is pushed; nothing in core ever calls out.** The VFS is
  the one deliberate exception, and the file says why.

## 2. Adding a device

1. New header and source under `core/include/amberfolio/machine/` and
   `core/src/machine/`, one sorted line each in `core/CMakeLists.txt`.
2. Derive from `device`; return ports and memory windows from `claims()`
   (spans valid while `machine::attach()` runs).
3. For a moment in time, also derive from `scheduled` and register with
   `machine::schedule()`, a separate call from `attach()` (the two bases
   make one overload ambiguous). The PIT is attached once and scheduled
   twice, one participant per channel.
4. Refuse what you do not implement with `report_fault(at, detail)` (§5).
5. Tests under `tests/core/machine/`, through real ports and addresses.

Anything bounded is a fixed-capacity `std::array` with a documented
capacity constant and a loud failure when exhausted
(`memory_map::max_windows`, `port_map::max_ranges`,
`machine::max_devices`, `scheduler::max_participants`). **`core/` has no
allocator**: no `std::vector`, `std::map`, `<memory>` or exceptions. The
standard headers in use are `<cstdint>`, `<cstddef>`, `<array>`,
`<span>`, `<bit>`, `<compare>`, `<atomic>` and `<new>`.

## 3. Adding a service

1. Write the handler as a `service_handler`, a plain function pointer.
   State lives on `machine` (`dos()`, `input()`, `wall()`, `console()`).
2. Install it into the floor: `install_int10()`, `install_dos_services()`
   and `keyboard_service::install()` are the worked examples.
3. Report flags through the stack image: CF set on failure with the code
   in AX; `service::frame` names the offsets of the pushed IP, CS and
   FLAGS.
4. Refuse the rest: a vector serving many functions by AH refuses an
   unknown AH as loudly as an unbacked vector.
5. A service that closes a boot-log line adds its call to
   `synthetic_boot` in `tests/programs` in the same change; a handler
   that names files adds its `floor.report_file()` call and its line in
   `machine_program::file_trace`.

A handler that must let the machine run and then continue (the timer
handler chains INT 1Ch and still owes an EOI) claims a **continuation
stub**, sets IP to it, and delivers the interrupt.

**A native handler and its stub's `IRET` must not be split by an
interrupt**, or the `IRET` returns to the stub, hits the boundary test
again and runs the handler twice. `machine::step()` dispatches deadlines
*before* the CS compare, and the compare defers to
`cpu::processor::interrupt_due()`. Do not reorder those.

## 4. Virtual time

**Everything machine-visible is counted in ticks of the PIT input clock,
1,193,182 Hz** (`clock.h`); the PIT counts in that unit and the speaker's
square wave is integrated from it. **Nothing under `core/` may read host
time** (`scripts/check-host-time.sh`, in CI); that is what makes a run
replayable (`docs/replay.md`).

A step costs a fixed number of ticks under the speed governor; per-opcode
cycle counting is a non-goal. Devices do not tick, they compute: the PIT
turns a count into a formula evaluated on demand and posts its next edge
as a deadline; the renderer arms a 60 Hz frame boundary. Two properties
of `scheduled`: a handler is called with the tick it armed, not the tick
the machine reached, so re-arming from `due` cannot drift; and ties break
by registration order, fixed by wiring.

## 5. Log, don't fake: what it means here

| you are | you refuse with | the machine does |
|---|---|---|
| a device | `report_fault(at, detail)` | stops with `unimplemented_device` |
| a service handler | `stop_unimplemented_function(at)` | stops with `unimplemented_service` (nothing installed behind that vector) |
| a handler declining one request | `stop_unsupported_request(at)` | stops with `unsupported_request` (a handler ran and said no) |

**Open bus is not faking**: `0xFF` and dropped writes is the true
hardware answer, reported once per page and port. If you find yourself
inventing a private way to say no, fix the shared channel instead.

**A notice, when the honest answer is neither a stop nor a fake.** A
request the machine can honestly *record* but not honestly *perform*:
`INT 10h AH=00h AL=03h` asks for 80x25 text, which this machine has no
path for and whose output nothing will look at. The mode number goes
into the BDA, `AH=0Fh` reports it back, nothing reaches the adapter, and
the machine says so once through `notice_kind::undisplayable_video_mode`.
The test: **can you state, in the log line, precisely what did not
happen?** If yes, a notice; if the line would say "handled it somehow",
a stop.

**A driver that is not loaded is the second notice of this kind.**
`INT 33h` is the mouse driver's vector, and a machine nobody plugged a
mouse into has none (below). A PC with no mouse driver loaded has DOS's
own `IRET` behind the vector, so a call comes back with every register
as it went, and `AX=0000` after the reset is how a program learns that
no driver is there. That is what `service::mouse_vector` does then, and
`notice_kind::absent_driver_called` says it once per vector, with AL and
the caller: what did not happen is that no driver ran. It is not a
model for a service this machine *should* have. A vector is answered
this way only when the true machine, as scoped, has nothing behind it.

**The mouse** (`machine/mouse.h`, #683) is there when a host plugs one
in, `machine::pointer().plug(true)`, before the first step; a reset
leaves it where it is. It is two things in one class: the hand, which a
host moves with `machine::post_pointer()` (a pixel of the frame) and
`post_button()`, and the driver `INT 33h` then answers with, for the
functions the programs that have a mouse call:

| AX | function | this machine |
| --- | --- | --- |
| `0000h`, `0021h` | reset, software reset | `AX=FFFFh`, `BX=2`; the cursor hidden and at the middle, the hot spot at 0,0, the shape an arrow. The buttons are the hand's and are left |
| `0001h`, `0002h` | show, hide | a counter, as the driver's is: hidden as many times as it is shown before it is seen |
| `0003h` | position and buttons | `BX` bit 0 left, bit 1 right; `CX`, `DX` the position |
| `0004h` | set position | `CX`, `DX`, clamped to the range |
| `0007h`, `0008h` | the range of X, of Y | the least and the most, from `CX` and `DX`. The frame spans the range from then on, whatever its size |
| `0009h` | set the graphics cursor | `BX`, `CX` the hot spot; `ES:DX` the screen mask's sixteen words and then the cursor mask's |
| `000Ch` | the program's handler | `ES:DX` is called for the events in `CX`: bit 0 a motion, 1 and 2 the left button down and up, 3 and 4 the right. No bits, and nobody is called |
| `000Fh` | how far a motion moves it | nothing: the position is where the host's pointer is |

Any other function is `unimplemented_service` and a stop. The screen
the driver reports is 640 by 200, as a driver's is in the 320-wide
modes: X is the frame's pixel doubled, and even. **The cursor is never
in the adapter's memory.** The renderer composes it over the frame it
publishes, each pixel `(screen-mask bit ? the picture : 0) XOR
(cursor-mask bit ? 15 : 0)`, in the mode of a byte a pixel as well, where
the picture's whole byte shows through. So a seam and a hash of the planes see the
picture the program drew, and the frame a host shows, which the state's
`display` section pins, has the cursor on it. **The screen text
(`docs/hosts.md` §10) is read from under it**: the frame keeps the
rectangle the cursor took and the picture's pixels there (`frame_cover`,
`machine/platform.h`), made again with every frame and no part of the
state, so a word with the pointer resting on it reads as it does
without. The Dark Queen of Krynn never shows this cursor: it draws a
pointer into the planes and keeps the picture under it in its own memory,
which the frame's cover is filled from (`dark_queen_pointer.h`, #698) once
every pixel there is seen to be the kept one or the pointer over it. The
mouse is in the `input`
section of the state, after the keyboard, and writes nothing there
when there is none, so a machine without one hashes as it always did.
There is no motion counter and no sensitivity: the position is where the
host's pointer is.

**The program's handler is called by an interrupt**, as a mouse's own
would: line 4, which function `000Ch` opens. What happens before the
program can take it is one call, with every event since the last in `AX`,
the buttons in `BX`, the position in `CX` and `DX`, and no motion in `SI`
and `DI`. The program's registers wait on its own stack, and the handler's
far return comes back through a continuation stub (§3), which puts them
back and ends the interrupt. A range and a handler are in the state while
a program has given one, and not before.

**The refusal a reader sees** is formatted in core (`machine/report.h`)
so both hosts print the same sentence at the same step:

```
amberfolio: stop reason=unimplemented_service steps=99172 ticks=396688 frames=20 cs=F000 ip=0121 at=0B5D2
amberfolio: stop call=INT21 ah=35 al=00 ax=3500 from=0B58:0052 outcome=handled
amberfolio: stop next=INT 21h AH=35h AL=00h
```

`machine::steps()` is what "at the same step" means across two runs;
`last_service_call()` and `last_device_stop()` are kept unconditionally
(`outcome=unimplemented` is an unbacked vector, `handled` a handler that
said no); `machine::trace()` keeps the last 256 instructions, 64 service
calls and 32 naming file calls, off unless asked (`machine/trace.h`).
`next=` names the one thing to widen.

**The file line.** The DOS layer reports the naming calls (`AH=39h/3Ch/
3Dh/41h`, `4Eh` with the directory it searched, and `3Eh` because a save
has to close) after the outcome, with the canonical path:

```
amberfolio: file mkdir \SAVE handle=0000 access_denied from=0B58:1823
amberfolio: file create \SAVE\SAVGAMA.DAT handle=0006 none from=0B58:1458
amberfolio: file close \SAVE\SAVGAMA.DAT handle=0006 none from=0B58:14A8
amberfolio: file find \CURSE handle=0000 none from=0873:0143
```

Refusals are reported, including a name `canonicalize()` will not
resolve (the event carries the root and the error says why, #121). A
close carries two flags, `read_through` and `written_through`, for a
consumer of the record (the load menu opens every slot to list them and
only one open is a load); they are bookkeeping and not machine state.
The trace ring keeps the last thirty-two file events, and
`format_trace_report` renders them above the service calls.

## 6. Talking to a host

Read `platform.h`'s design essay first.

- **Frames are pulled**, with a monotonic generation counter; a slow host
  drops frames and never slows the machine.
- **`audio_timeline::render()` is the only core function callable off
  the machine thread**, by exactly one thread. The speaker's edge list and
  the Tandy chip's writes (`docs/hosts.md` §4a) are canonical machine
  state; the float samples are not. The edge list can also be
  read as an opt-in log the host drains between slices (`docs/hosts.md`
  §4).
- **Input is stamped with the machine's own clock**; a host posts only
  between `run()` calls.
- **The wall clock is a seed plus virtual time.**
- **The current directory is set by the host, before the load**
  (`dos_services::set_current_directory`, `dos.h`). Every name a program
  hands INT 21h is canonicalized against it, so a relative open
  (`GAME.OVR`, `POOL.CFG`) resolves inside it and an absolute one
  (`C:\POOLRAD\SAVGAMA.DAT`) ignores it. It must name a directory that
  exists, or the call refuses and nothing moves; the root is the default,
  and a machine left there resolves every name as before. The storefront
  copies need it: their launchers mount the copy at `C:\POOLRAD` and run
  `START` from there, and the program opens its own files by bare name.
  It is how the machine was set up, like the program it loaded: `reset()`
  goes back to it, the state hash does not carry it, and a recording names
  it in its preamble (`docs/replay.md`). AH=47h reads the current one back,
  and AH=3Bh moves the program to another, which is state while it lasts.
  Nothing else sees it — the loader builds no
  environment block and no parent PSP, so the program's own path is
  nowhere in memory.

The C ABI (`abi.h`) mirrors this for the wasm host: an opaque handle, no
structs by value, nothing the other side must free. **A symbol missing
from `-sEXPORTED_FUNCTIONS` in `hosts/web/CMakeLists.txt` silently does
not exist**; the smoke test checks the export list.

## 7. Testing

- **Unit tests** (`tests/core/machine/`) drive one device or service
  through real ports and addresses; the EGA write pipeline is the model
  for table-driven coverage.
- **Machine programs** (`tests/programs/machine_*.cpp`) are self-written
  8086 programs run through the whole machine to exit. **This apparatus
  stays free of GoogleTest** so it builds under Emscripten and
  `ctest --preset wasm` runs the interpreter. `synthetic_boot` is shaped
  like a real boot (self-unpacking, a module loaded off the filesystem
  and far-called through a relocated pointer, every service the real
  boots needed) and is extended in the same change as any new service.
  A service's own program goes in `dos_programs.cpp`, beside them:
  `machine_programs.cpp` is at the content guard's size cap, and the
  idioms both use are in `machine_idioms.h`.
- **Host smoke tests** run a program through a host headlessly.

**A hash tells you something changed; it never tells you the thing was
ever right.** Assert at least one hand-derived expectation (a named
pixel, a run length, a generation counter above zero) beside every hash
you pin. Two M2 bugs hid behind green hashes: a band 648 pixels wide
instead of 2568 (an indexed EGA register write left its value in `AL`),
and an all-black frame never composed (`scheduler::arm()` no-ops on an
unregistered participant).

```sh
cmake --preset windows-msvc          # or linux-gcc, linux-clang, macos, wasm
cmake --build --preset windows-msvc
ctest --preset windows-msvc -L unit
ctest --preset windows-msvc -L smoke
ctest --preset wasm

bash scripts/check-format.sh
bash scripts/check-tidy.sh build/windows-msvc
```

Always rebuild before `ctest`: a stale binary reports "100% tests passed"
from a build that failed.

## 8. A run of several programs

The first three games are one program each, and `load_program()` gives
that program the whole machine. Pools of Darkness is a batch file: it runs
a configuration program, leaves a sound driver resident, and hands over to
a control program that runs an animation player and the game in turn.
`machine/process.h` is the part of DOS that takes.

**An edition says which it is** (`edition::launcher`, `data/editions.json`).
`launch_program()` (`launch.h`) is what a host calls: with no launcher it is
`load_program()`; with one it starts the batch file, and the program the
host named is the one the edition, its seams and its fingerprint are about.
That program is not in memory at the start, and leaves and comes back while
the machine runs, so the seam engine is told when its image is placed and
when it goes, and a seam is `module_not_resident` in between.

**Only a run a batch file started has any of this.** In any other,
`process_table::active()` is false, each service below is the
`unimplemented_service` stop it always was, and the state has not a byte
more in it.

| service | what it does |
| --- | --- |
| `INT 21h AH=48h`, `49h`, `4Ah` | memory blocks: allocate, free, resize. DOS's own control blocks, in the machine's RAM from `resident_floor_segment` up. A chain a program has spoiled is DOS's error 7 |
| `INT 21h AX=4B00h` | load a program and run it, as a child of the caller, with a table of handles of its own that starts as the caller's: what a child closes stays open for its parent. The other subfunctions are `unsupported_request` |
| `INT 21h AH=31h`, `INT 27h` | end and stay resident |
| `INT 21h AH=4Ch`, `INT 20h` | end: the program's memory and open files go, `INT 22h` to `24h` are put back, and its parent carries on from its call |
| `INT 21h AH=4Dh` | how the last child ended, once |
| `INT 21h AH=51h`, `62h` | the segment prefix of the program running |
| `INT 11h` | the equipment word at `40:10`, which only such a run writes |
| `INT 2Fh` | nothing else is resident: every register comes back as it went, with a notice (§5) |

**The batch file** is read a line at a time, opened again for each, as
COMMAND.COM does. It knows `@`, `REM`, `ECHO`, `IF [NOT] EXIST`, `EXIT`,
the words `%1` to `%9`, and a program's name with or without its
extension; a name that is no file prints DOS's message and the next line
runs. Any other form of `IF` ends the run. `EXIT` and the end of the file
end the run too.

**The run's exit code is that of the program the host named**, as it last
ended. What the batch file runs after it does not count: `START.BAT`'s last
line takes the sound driver out of memory, and the driver ends with whatever
was in `AL`. A run that never got to the named program ends with the last
program's code.

**The mode those programs draw in** is `13h`, 320 by 200 with a byte a
pixel. The board is a VGA that spends its life being an EGA
(`machine/ega.h`): chain-4 addressing and the 256-entry DAC are asleep
until a program sets that mode or touches the DAC, and until then neither
is in the state. A seam that draws asks the board which of the two it is.

**A program may take chain-4 off again** and keep the picture, as The Dark
Queen of Krynn does: each plane is then one column in four, there are four
pages, and a whole latch is copied at a time. What says how the picture
reaches the planes, and which page shows, is the CRTC, of which this board
has four registers: the start address (`0Ch`, `0Dh`), and the two that
choose between addressing by bytes and by doublewords (`14h`, `17h`). A
combination nothing here draws is a stop; any other CRTC register is the
notice a port nobody claims gets. They are in the state while they are not
what a mode set left.
