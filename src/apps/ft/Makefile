PYTHON ?= python3
VASM ?= ../../tools/bin/vasm6800_std
FLEX_IMAGE ?= ../../build/system/flex2.dsk
SOUND_BOARD_REV ?= 1
ifneq ($(SOUND_BOARD_REV),1)
ifneq ($(SOUND_BOARD_REV),2)
$(error SOUND_BOARD_REV must be 1 or 2)
endif
endif
MKIMAGE := ../../os/flex2/tools/mkimage.py
SOUND_STAMP := build/sound-rev-$(SOUND_BOARD_REV)
SESSION_STAMP := build/session-sound-rev-$(SOUND_BOARD_REV)
SOUND_REBUILD := $(if $(wildcard $(SOUND_STAMP)),,sound-revision-changed)
SESSION_REBUILD := $(if $(wildcard $(SESSION_STAMP)),,sound-revision-changed)

.PHONY: all session sound-revision-changed
all: FT.CMD

FT.CMD: build/ft.bin package.py $(MKIMAGE) $(SOUND_REBUILD)
	$(PYTHON) -B package.py command $< $@

build/ft.bin: ft.s dancer_player.inc build/duet.inc build/dancer_data.inc Makefile $(SOUND_REBUILD)
	mkdir -p build
	$(VASM) -Ibuild -DSOUND_BOARD_REV=$(SOUND_BOARD_REV) -Fbin -L build/ft.lst -o $@ $<
	rm -f build/sound-rev-1 build/sound-rev-2
	touch $(SOUND_STAMP)

build/duet.inc: korob_duet.py
	mkdir -p build
	$(PYTHON) -B $< --vasm $@

build/dancer_data.inc: DANCE10.BIN dance_flex.py
	mkdir -p build
	$(PYTHON) -B dance_flex.py $< $@

session: build/ft-session.dsk

build/ft-session.dsk: $(FLEX_IMAGE) FT.CMD package.py $(MKIMAGE) $(SOUND_REBUILD) $(SESSION_REBUILD)
	$(PYTHON) -B package.py session $(FLEX_IMAGE) $@
	rm -f build/session-sound-rev-1 build/session-sound-rev-2
	touch $(SESSION_STAMP)
