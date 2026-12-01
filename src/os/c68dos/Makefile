PYTHON ?= python3
TOOLS := ../../tools/bin
VASM := $(TOOLS)/vasm6800_std
BIOS_DIR := ../../hw/roms/c68bios
EMU_DIR := ../../emu
Z68_DIR := ../../apps/z68
Z68_SOURCES := $(wildcard $(Z68_DIR)/*.s $(Z68_DIR)/*/*.s)
STORY := $(Z68_DIR)/stories/ZORK1.DAT
TCP_PORT ?= 6800

.PHONY: all image rom emulator run test
all: rom image

rom: | $(VASM)
	$(MAKE) -C $(BIOS_DIR) all

emulator:
	$(MAKE) -C $(EMU_DIR) all

image: build/c68fs.img

build/z68: $(Z68_SOURCES) abi.inc Makefile | $(VASM)
	@mkdir -p $(@D)
	$(VASM) -DC68DOS=1 -I. -I$(Z68_DIR)/hardware -I$(Z68_DIR)/app -I$(Z68_DIR)/z -Fbin -L build/z68.lst -o $@ $(Z68_DIR)/z68.s

build/c68fs.img: build/z68 $(STORY) c68fs.py Makefile
	$(PYTHON) c68fs.py format $@.tmp --force
	$(PYTHON) c68fs.py mkdir $@.tmp /bin
	$(PYTHON) c68fs.py mkdir $@.tmp /games
	$(PYTHON) c68fs.py put $@.tmp build/z68 /bin/z68
	$(PYTHON) c68fs.py put $@.tmp $(STORY) /games/zork1.z3
	$(PYTHON) c68fs.py check $@.tmp
	mv $@.tmp $@

run: all emulator
	cp build/c68fs.img build/session.img
	cd build && ../../../emu/build/bin/emu --load ../../../hw/roms/c68bios/c68.rom@E000 --sram-image session.img --tcp-console $(TCP_PORT)

build/probe: tests/probe.s abi.inc | $(VASM)
	@mkdir -p $(@D)
	$(VASM) -I. -Fbin -o $@ $<

test: all emulator build/probe
	$(PYTHON) tests/boot.py $(EMU_DIR)/build/bin/emu $(BIOS_DIR)/c68.rom build/c68fs.img build/probe

$(VASM):
	$(MAKE) -C ../../tools
