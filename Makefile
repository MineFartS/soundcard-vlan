# MineFartS/soundcard-vlan
# Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
# SPDX-License-Identifier: MIT

INCLUDES := -I. -Itncattach

CFLAGS   := -O2 -Wall -Wextra $(INCLUDES)

CXXFLAGS := -std=c++17 -O2 -Wall -Wextra $(INCLUDES)

# Object files
OBJS     := build/main.o \
            build/TAP.o \
            build/KISS.o \
            build/miniaudio.o

.PHONY: all clean

all: soundcard-vlan

# Link C and C++ object files with g++
soundcard-vlan: $(OBJS)
	g++ $(OBJS) -o $@ -ldl -lpthread -lm

# Compile main C++ source
build/main.o: main.cpp nix.hpp miniaudio/miniaudio.h | build
	g++ $(CXXFLAGS) -c $< -o $@

# Compile tncattach C sources
build/TAP.o: tncattach/TAP.c tncattach/TAP.h tncattach/Constants.h | build
	gcc $(CFLAGS) -c $< -o $@

build/KISS.o: tncattach/KISS.c tncattach/KISS.h tncattach/Serial.h tncattach/Constants.h | build
	gcc $(CFLAGS) -c $< -o $@

# Compile miniaudio as a dedicated C translation unit
build/miniaudio.o: miniaudio/miniaudio.h | build
	gcc $(CFLAGS) -x c -DMINIAUDIO_IMPLEMENTATION -c $< -o $@

build:
	mkdir -p build

clean:
	rm -rf build soundcard-vlan
