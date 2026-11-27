.PHONY: all clean install

all:

	@if ! command -v cmake >/dev/null 2>&1; then \
		sudo apt-get update && sudo apt-get install -y \
			cmake \
			build-essential \
			libasound2-dev \
			libudev-dev \
			linux-headers-$(shell uname -r); \
	fi
	
	mkdir -p build
	cmake -S . -B build
	cmake --build build -- -j$(shell nproc)

install:
	sudo cmake --install build

clean:
	rm -rf build
	$(MAKE) -C tncattach clean || true
	rm -f tncattach/libtncattach.a
	$(MAKE) -C tty0tty clean || true
