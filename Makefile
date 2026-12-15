# MineFartS/soundcard-vlan
# Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
# SPDX-License-Identifier: MIT

CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wno-unknown-pragmas -I.

ifeq ($(OS),Windows_NT)
    TARGET  := soundcard-vlan.exe
    RES_OBJ := wintun_res.o 
	LDFLAGS := -liphlpapi -lws2_32 -lpthread -lm
    CLEAN   := if exist $(TARGET) del /q $(TARGET) && if exist $(RES_OBJ) del /q $(RES_OBJ)
else
    TARGET  := soundcard-vlan
    LDFLAGS := -ldl -lpthread -lm
    RES_OBJ :=
    CLEAN   := rm -f $(TARGET)
endif

.PHONY: all clean

all: $(TARGET)

wintun_res.o: resource.rc
	windres $< -O coff -o $@

$(TARGET): src/main.cpp $(RES_OBJ)
	g++ $(CXXFLAGS) $< $(RES_OBJ) -o $@ $(LDFLAGS)

clean:
	$(CLEAN)

