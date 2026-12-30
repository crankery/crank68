VASM := ../../tools/bin/vasm6800_std
EMU := ../../emu
FLEX := ../../os/flex2
FLEX_IMAGE := $(FLEX)/build/flex2.dsk
C68BIOS := ../../hw/roms/c68bios
BIOS_ROM := $(C68BIOS)/c68.rom
GALLERY := assets/W68-Gallery
WIZARDRY_II_DISKS := W68/disks/wizardry-ii/Boot.dsk W68/disks/wizardry-ii/Scenario.dsk
GALLERY_FILES := $(wildcard $(GALLERY)/[0-9][0-9]-*.txt) $(GALLERY)

.PHONY: all test market training fighter dungeon forward encounter party-test hgr-store ansi probe run run-tcp wizardry-ii test-ii run-ii run-ii-tcp clean
TCP_PORT ?= 6800
TRACE ?= 0
EMU_TRACE = $(if $(filter 1,$(TRACE)),--trace,)
all: build/w68.bin build/wiz-test.dsk

build/spell-translations.inc: assets/spell-translations.csv asm/combat-spells.inc scripts/pack_spell_translations.py
	mkdir -p build
	python3 scripts/pack_spell_translations.py $@

build/w68.bin: w68.s $(wildcard asm/*.inc) assets/splash.txt build/spell-translations.inc
	mkdir -p build
	$(VASM) -maxerrors=0 -Fbin -L build/w68.lst -o $@ $<

# The shared FLEX build may have last been configured for SD or EEPROM boot.
# Both Wiz disks boot from SRAM drive 0 and load the game from SRAM drive 1.
.PHONY: check-flex-image
$(FLEX_IMAGE): check-flex-image
	$(MAKE) -C $(FLEX) image DRIVE_LAYOUT=sram-first

build/wiz-test.dsk: build/w68.bin $(wildcard W68/extracted/*.bin) W68/extracted/WIZARDRY.CODE W68/extracted/SCENARIO.DATA W68/extracted/SCENARIO.MESGS scripts/package.py scripts/pack_message_text.py scripts/extract_display_text.py W68/wizdis.py $(GALLERY_FILES) $(FLEX_IMAGE)
	python3 -B scripts/package.py

wizardry-ii: build/ii/wiz-test.dsk

build/ii/w68.bin: w68.s $(wildcard asm/*.inc) assets/splash.txt build/spell-translations.inc
	mkdir -p build/ii
	$(VASM) -D WIZARDRY_II=1 -maxerrors=0 -Fbin -L build/ii/w68.lst -o $@ $<

build/ii/wiz-test.dsk: build/ii/w68.bin $(WIZARDRY_II_DISKS) scripts/package.py W68/w68.py W68/wizdisk.py W68/wizdis.py $(GALLERY_FILES) $(FLEX_IMAGE)
	python3 -B scripts/package.py --scenario 2

test-ii: wizardry-ii build/prompt-test
	python3 tests/verify_wizardry_ii.py

build/prompt-test: tests/prompt_test.cpp build/w68.bin
	c++ -std=c++17 -O2 -I$(EMU)/src tests/prompt_test.cpp $(wildcard $(EMU)/src/cpu/*.cpp) $(wildcard $(EMU)/src/gen/*.g.cpp) $(EMU)/src/util/symbols.cpp $(EMU)/src/util/logging.cpp $(EMU)/src/util/logBuffer.cpp -o $@

test: build/wiz-test.dsk build/prompt-test
	./build/prompt-test
	python3 W68/trace.py prompt --compare build/prompt.csv
	python3 tests/verify_screen.py

market: build/wiz-test.dsk build/prompt-test
	./build/prompt-test market
	python3 W68/trace.py market --compare build/market.csv
	python3 tests/verify_screen.py market

training: build/wiz-test.dsk build/prompt-test
	./build/prompt-test training
	python3 W68/trace.py training --compare build/training.csv
	python3 tests/verify_screen.py training

fighter: build/wiz-test.dsk build/prompt-test
	./build/prompt-test fighter
	python3 W68/trace.py fighter --compare build/fighter.csv
	python3 tests/verify_screen.py fighter

dungeon: build/wiz-test.dsk build/prompt-test probe
	./build/prompt-test dungeon
	python3 tests/verify_c68_dungeon.py dungeon

forward: build/wiz-test.dsk build/prompt-test probe
	./build/prompt-test forward
	python3 tests/verify_c68_dungeon.py forward

encounter: build/wiz-test.dsk build/prompt-test
	python3 tests/dungeon_probe.py --any-wait --keys 'ETDAVE~Y~~AA++++++++^AY*ROSTER~L~GADAVE~~~EMLNWWWWWWWWRWWWRWWWWK' --out build/encounter-probe
	./build/prompt-test encounter
	python3 tests/verify_c68_dungeon.py encounter
	./build/prompt-test encounter-ansi

party-test: build/wiz-test.dsk build/prompt-test
	python3 tests/verify_party.py
	./build/prompt-test hgr-store

hgr-store: build/wiz-test.dsk build/prompt-test
	./build/prompt-test hgr-store

ansi: build/wiz-test.dsk build/prompt-test probe
	./build/prompt-test splash
	python3 tests/verify_splash.py
	python3 tests/dungeon_probe.py --move W --out build/dungeon-w
	python3 tests/dungeon_probe.py --move WW --out build/dungeon-ww
	./build/prompt-test ansi
	python3 tests/verify_ansi.py
	./build/prompt-test ansi-repeat
	python3 tests/verify_repeat_move.py
	./build/prompt-test ansi-stairs
	python3 tests/verify_stairs.py
	./build/prompt-test explore-ansi E
	python3 tests/verify_castle_ansi.py

probe:
	python3 tests/dungeon_probe.py
	python3 tests/dungeon_probe.py --move F --out build/dungeon-forward
	python3 tests/verify_dungeon_probe.py

$(BIOS_ROM): $(wildcard $(C68BIOS)/*.s) $(C68BIOS)/c68.ln $(C68BIOS)/tools/build_tag.py
	$(MAKE) -C $(C68BIOS) all

run: build/wiz-test.dsk $(BIOS_ROM)
	image=$$(python3 scripts/session.py --prepare) && $(EMU)/build/bin/emu --load $(BIOS_ROM)@E000 --sram-image "$$image" $(EMU_TRACE)

run-tcp: build/wiz-test.dsk $(BIOS_ROM)
	image=$$(python3 scripts/session.py --recover) && $(EMU)/build/bin/emu --load $(BIOS_ROM)@E000 --sram-image "$$image" --tcp-console $(TCP_PORT) $(EMU_TRACE)

run-ii: wizardry-ii $(BIOS_ROM)
	image=$$(python3 scripts/session.py --scenario 2 --prepare) && $(EMU)/build/bin/emu --load $(BIOS_ROM)@E000 --sram-image "$$image" $(EMU_TRACE)

run-ii-tcp: wizardry-ii $(BIOS_ROM)
	image=$$(python3 scripts/session.py --scenario 2 --prepare) && $(EMU)/build/bin/emu --load $(BIOS_ROM)@E000 --sram-image "$$image" --tcp-console $(TCP_PORT) $(EMU_TRACE)

clean:
	@for dir in build build/ii; do \
	    if [ -d "$$dir" ]; then find "$$dir" -mindepth 1 -maxdepth 1 ! -name '*.dsk' ! -name ii -exec rm -rf {} +; fi; \
	done
	rm -f build/flex2.dsk build/wiz-test.dsk build/party-test.dsk build/party-restart-test.dsk build/explore-disk.dsk build/explore-ansi-disk.dsk
	rm -f build/ii/flex2.dsk build/ii/wiz-test.dsk build/ii/explore-disk.dsk build/ii/explore-ansi-disk.dsk build/ii/party-test.dsk
