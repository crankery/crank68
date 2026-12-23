PYTHON ?= python3
VASM ?= ../../tools/bin/vasm6800_oldstyle
SREC_CAT ?= srec_cat
FLEX_IMAGE ?= ../../build/system/flex2.dsk
SESSION_IMAGE ?= build/msbasic-session.dsk
MKIMAGE := ../../os/flex2/tools/mkimage.py
SESSION_TOOLS := ../../tools/session_flex.py

.PHONY: all session verify-syntax check test-flex clean
all: MSBASIC.CMD

MSBASIC.CMD: build/msbasic.bin package.py $(MKIMAGE)
	$(PYTHON) -B package.py command $< $@

build/msbasic.bin: c68basic.s Makefile
	mkdir -p build
	$(VASM) -Fbin -L build/msbasic.lst -o $@ $<

session: MSBASIC.CMD package.py $(MKIMAGE) $(SESSION_TOOLS)
	$(PYTHON) -B package.py refresh "$(FLEX_IMAGE)" "$(SESSION_IMAGE)"

# The check target uses a separate image so its fixture starts with a fresh drive 1.
build/flex2.dsk: $(FLEX_IMAGE) MSBASIC.CMD package.py $(MKIMAGE)
	$(PYTHON) -B package.py session $< $@

verify-syntax: build/basic680_syntax.bin build/mits_raw.bin
	cmp $^

build/basic680_syntax.bin: basic680.s Makefile
	mkdir -p build
	$(VASM) -Fbin -L build/basic680_syntax.lst -o $@ $<

build/mits_raw.bin: mits_raw_bin.srec Makefile
	mkdir -p build
	$(SREC_CAT) $< -Motorola -o $@ -binary

FLEX_TESTS := ../../os/flex2/tests
EMU_SRC := ../../emu/src
FLEX_TEST_SRC := $(wildcard $(EMU_SRC)/cpu/*.cpp $(EMU_SRC)/gen/*.g.cpp) \
	$(addprefix $(EMU_SRC)/util/,symbols.cpp logging.cpp logBuffer.cpp)
FLEX_TEST_HEADERS := $(wildcard $(EMU_SRC)/cpu/*.h $(EMU_SRC)/gen/*.g.h $(EMU_SRC)/util/*.h)

test-flex: check

check: build/flex2.dsk build/flex-io-test
	build/flex-io-test

build/flex-io-test: flex-io-test.cpp $(FLEX_TESTS)/flex_harness.h $(FLEX_TEST_SRC) $(FLEX_TEST_HEADERS) Makefile
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -O2 -I$(EMU_SRC) -I$(FLEX_TESTS) flex-io-test.cpp $(FLEX_TEST_SRC) -o $@

clean:
	rm -f MSBASIC.CMD build/msbasic.bin build/msbasic.lst \
		build/basic680_syntax.bin build/basic680_syntax.lst \
		build/mits_raw.bin build/flex2.dsk build/flex-io-test
