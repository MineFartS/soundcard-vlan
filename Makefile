# MineFartS/soundcard-vlan
# Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
# SPDX-License-Identifier: MIT

CXXFLAGS := 

.PHONY: all clean

all: soundcard-vlan

soundcard-vlan: src/main.cpp
	g++ \
	-std=c++20 -O2 \
	-Wall -Wextra -Wno-unknown-pragmas \
	-I. $< -o $@ -ldl -lpthread -lm

clean:
	rm -f soundcard-vlan
