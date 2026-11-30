// SPDX-License-Identifier: AGPL-3.0-only
//
// A program that asks for the host's crash report and then writes
// through a null pointer (#654). `run-crash-report.cmake` runs it and
// reads what it said on the way out: the one way to check a report that
// only a dying process writes.

#include "crash_report.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
  // No dialog on a machine that would show one: this process is meant to
  // die, and nobody is there to press the button.
  SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
#endif
  amberfolio::sdl::install_crash_report();
  int* volatile nowhere = nullptr;
  *nowhere = 1;
  return 0;
}
