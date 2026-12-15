# MineFartS/soundcard-vlan
# Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
# SPDX-License-Identifier: MIT

CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -I.

ifeq ($(OS),Windows_NT)
    TARGET  := soundcard-vlan.exe
	LDFLAGS := -liphlpapi -lws2_32 -lpthread -lm
    CLEAN   := if exist $(TARGET) del /q $(TARGET)
else
    TARGET  := soundcard-vlan
    LDFLAGS := -ldl -lpthread -lm
    CLEAN   := rm -f $(TARGET)
endif

.PHONY: all clean

all: $(TARGET)

$(TARGET): main.cpp
	g++ $(CXXFLAGS) $< -o $@ $(LDFLAGS)

clean:
	$(CLEAN)

