# Uso: make            -> F411 Debug
#      make MCU=f722   -> F722 Debug
#      make MCU=f722 TYPE=release
MCU  ?= f411
TYPE ?= debug
PRESET = $(MCU)-$(TYPE)

all: configure
	cmake --build --preset $(PRESET)

configure:
	cmake --preset $(PRESET)
	cp build/$(PRESET)/compile_commands.json .

clean:
	rm -rf build

.PHONY: all configure clean
