PYTHON ?= python3
VASM ?= ../../tools/bin/vasm6800_std
FLEX_IMAGE ?= ../../build/system/flex2.dsk

.PHONY: all session
all: SCW.CMD

SCW.CMD: build/scw.bin build_scw.py ../../os/flex2/tools/mkimage.py
	$(PYTHON) -B build_scw.py command $< $@

build/scw.bin: scw.s build/level.inc
	$(VASM) -Ibuild -Fbin -o $@ $<

build/level.inc: level.txt build_scw.py
	mkdir -p build
	$(PYTHON) -B build_scw.py level $< $@

session: build/scw-session.dsk

build/scw-session.dsk: $(FLEX_IMAGE) SCW.CMD build_scw.py ../../os/flex2/tools/mkimage.py
	$(PYTHON) -B build_scw.py session $(FLEX_IMAGE) $@
