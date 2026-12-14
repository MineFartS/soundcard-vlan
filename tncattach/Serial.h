/*
 * Serial.h (Shim)
 *
 * This file is a compatibility shim for unmodified `tncattach/KISS.c`.
 * Original `KISS.c` includes "Serial.h" solely for the POSIX `write()`
 * declaration, as serial port I/O has been replaced by an in-memory
 * socketpair and audio modem bridge in `main.cpp` / `nix.hpp`.
 */

#pragma once

#include <unistd.h>

