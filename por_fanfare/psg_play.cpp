// SPDX-License-Identifier: AGPL-3.0-only
//
// Play a stream of writes to the Tandy 1000's sound chip through the emulator's own model of it
// (amberfolio's core/src/machine/psg.cpp, compiled in unchanged) and write what it sounds like as a
// mono 48 kHz WAV: each sample is the chip's output box-filtered over the sample, before any gain,
// which is what the emulator's --dump writes.
//
//   psg_play WRITES.txt OUT.wav
//
// WRITES.txt holds one write a line, "TICK BYTE": the PIT tick (1,193,182 a second) and the byte
// written to the port, in decimal, in order. A last line "end TICK" says where the sound stops.
//
// Build: compile this file with core/src/machine/psg.cpp as C++23, with
// core/include on the include path. It is not part of the project's build.

#define _CRT_SECURE_NO_WARNINGS

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "amberfolio/machine/psg.h"

using amberfolio::machine::pit_input_hz;
using amberfolio::machine::psg_synth;
using amberfolio::machine::ticks;

namespace {

void put32(std::FILE* f, std::uint32_t v) {
  for (int i = 0; i < 4; ++i)
    std::fputc(static_cast<int>((v >> (8 * i)) & 0xFF), f);
}

void put16(std::FILE* f, std::uint16_t v) {
  std::fputc(v & 0xFF, f);
  std::fputc((v >> 8) & 0xFF, f);
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 3) {
    std::fprintf(stderr, "usage: psg_play WRITES.txt OUT.wav\n");
    return 2;
  }
  std::ifstream in(argv[1]);
  std::vector<std::pair<ticks, std::uint8_t>> writes;
  ticks end = 0;
  std::string word;
  while (in >> word) {
    if (word == "end") {
      in >> end;
      break;
    }
    unsigned value = 0;
    in >> value;
    writes.emplace_back(std::stoull(word), static_cast<std::uint8_t>(value));
  }
  if (end == 0) {
    std::fprintf(stderr, "%s: no end line\n", argv[1]);
    return 1;
  }

  constexpr std::uint32_t rate = 48000;
  const std::uint64_t samples = end * rate / pit_input_hz;
  std::vector<std::int16_t> pcm;
  pcm.reserve(samples);
  psg_synth chip;
  std::size_t next = 0;
  ticks pos = 0;
  double peak = 0.0;
  for (std::uint64_t i = 0; i < samples; ++i) {
    const ticks stop = (i + 1) * pit_input_hz / rate;
    const ticks start = pos;
    double total = 0.0;
    while (pos < stop) {
      while (next < writes.size() && writes[next].first <= pos)
        chip.write(writes[next++].second);
      ticks until = stop;
      if (next < writes.size() && writes[next].first < until)
        until = writes[next].first;
      total += chip.run(until - pos);
      pos = until;
    }
    const double level = total / (3.0 * static_cast<double>(stop - start));
    if (level > peak) peak = level;
    const long s = static_cast<long>(level * 32767.0 + 0.5);
    pcm.push_back(static_cast<std::int16_t>(s > 32767 ? 32767 : s));
  }

  std::FILE* f = std::fopen(argv[2], "wb");
  if (f == nullptr) {
    std::perror(argv[2]);
    return 1;
  }
  const auto bytes = static_cast<std::uint32_t>(pcm.size() * 2);
  std::fwrite("RIFF", 1, 4, f);
  put32(f, 36 + bytes);
  std::fwrite("WAVEfmt ", 1, 8, f);
  put32(f, 16);
  put16(f, 1);  // PCM
  put16(f, 1);  // mono: the Tandy's chip has one output
  put32(f, rate);
  put32(f, rate * 2);
  put16(f, 2);
  put16(f, 16);
  std::fwrite("data", 1, 4, f);
  put32(f, bytes);
  std::fwrite(pcm.data(), 2, pcm.size(), f);
  std::fclose(f);
  std::printf("%s: %zu writes, %llu samples, peak %.3f of full scale\n",
              argv[2], writes.size(), static_cast<unsigned long long>(samples),
              peak);
  return 0;
}
