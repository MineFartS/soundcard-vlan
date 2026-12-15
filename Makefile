# MineFartS/soundcard-vlan
# Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
# SPDX-License-Identifier: MIT

CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -I.

.PHONY: all clean

all: soundcard-vlan

soundcard-vlan: main.cpp
	g++ $(CXXFLAGS) $< -o $@ -ldl -lpthread -lm

clean:
	rm -f soundcard-vlan
