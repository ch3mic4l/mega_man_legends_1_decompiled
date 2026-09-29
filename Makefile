# Mega Man Legends decompilation. See README.md and docs/PLAN.md.

VERSION  ?= us
VENV_PYTHON ?= $(HOME)/.pyenv/versions/3.14.3/bin/python3
PYTHON   := .venv/bin/python
DISK_DIR := disks/$(VERSION)
CHD      := $(DISK_DIR)/MEGAMAN_LEGENDS.chd
BIN      := $(DISK_DIR)/MML.bin
CUE      := $(DISK_DIR)/MML.cue
EXTRACT  := extract/$(VERSION)
# ninja jobs: the units are small (cc1/as/ld), but the machine has frozen under -j24 builds before
JOBS     ?= 8

.DEFAULT_GOAL := all
.PHONY: all configure disc check clean help setup maspsx-patch tools extract verify hygiene redux

help:
	@echo "make           configure.py (extracts overlay payloads, unpacks the archives, runs splat if needed, writes"
	@echo "               build.ninja) + ninja -j$(JOBS): build/$(VERSION)/{SLUS_006.03,ROCK_NEO.EXE}, the 44 overlay payloads"
	@echo "               build/$(VERSION)/ovl/*.bin and the 205 archives build/$(VERSION)/disc/CDDATA/DAT/*.BIN"
	@echo "make disc      build, then write the 2 EXEs + 205 archives into a copy of $(BIN): build/$(VERSION)/MML.{bin,cue}"
	@echo "               (EDC/ECC regenerated; ~10 s, writes ~0.5 GB, so it is not part of plain make)"
	@echo "make check     make disc, then sha1sum -c config/check.$(VERSION).sha1 and the rebuilt image's BIN + track 1 SHA-1"
	@echo "               against config/disc.$(VERSION).yaml (byte-identical rebuild; prints failures only)"
	@echo "make clean     remove build/$(VERSION), build.ninja and the ninja logs (keeps asm/)"
	@echo "make setup     git hooks, submodules (+ maspsx patches), Python venv with pinned tools"
	@echo "make maspsx-patch  apply tools/maspsx-patches/*.patch to the maspsx submodule (idempotent)"
	@echo "make tools     download pinned compilers/objdiff into bin/, build dumpsxiso/mkpsxiso"
	@echo "make extract   CHD -> BIN/CUE, verify hashes, extract the disc's files into $(EXTRACT)/disc"
	@echo "make verify    re-check the disc image and extracted files"
	@echo "make hygiene   check every tracked file against docs/legal.md"
	@echo "make redux     build PCSX-Redux + OpenBIOS from source into bin/ (30-60 min, needs apt"
	@echo "               packages; tools/build_redux.sh, pins in tools/redux.lock; see docs/emulator.md)"

all: configure
	ninja -j$(JOBS)

configure:
	$(PYTHON) configure.py --version $(VERSION)

disc: all
	ninja -j$(JOBS) disc

# --quiet: only the files that differ are named ("<path>: FAILED"); a pass is one summary line each.
# The image check hashes the rebuilt BIN and its first track_sectors sectors; a mismatch names the
# differing sectors and the files holding them.
check: disc
	@rc=0; \
	sha1sum -c --quiet config/check.$(VERSION).sha1 \
		&& echo "make check: all $$(grep -c . config/check.$(VERSION).sha1) files byte-identical (EXEs, payloads, archives)" || rc=1; \
	$(PYTHON) tools/disc/verify.py --version $(VERSION) --bin build/$(VERSION)/MML.bin --quiet || rc=1; \
	exit $$rc

clean:
	rm -rf build/$(VERSION) build.ninja .ninja_log .ninja_deps

setup:
	git config core.hooksPath .githooks
	tools/maspsx-patch.sh revert
	git submodule update --init --recursive
	tools/maspsx-patch.sh apply
	$(VENV_PYTHON) -m venv .venv
	$(PYTHON) -m pip install -q --upgrade pip
	$(PYTHON) -m pip install -q -r requirements.txt

maspsx-patch:
	tools/maspsx-patch.sh apply

tools:
	python3 tools/fetch.py
	cmake -S tools/mkpsxiso -B bin/.build/mkpsxiso -DCMAKE_BUILD_TYPE=Release > /dev/null
	cmake --build bin/.build/mkpsxiso -j > /dev/null
	cp bin/.build/mkpsxiso/dumpsxiso bin/.build/mkpsxiso/mkpsxiso bin/

extract: $(BIN)
	$(PYTHON) tools/disc/verify.py --version $(VERSION)
	bin/dumpsxiso -q -l -x $(EXTRACT)/disc -s $(EXTRACT)/disc.xml $(CUE)
	$(PYTHON) tools/disc/verify.py --version $(VERSION) --files

$(BIN): $(CHD)
	chdman extractcd -i $(CHD) -o $(CUE) -ob $(BIN)

verify:
	$(PYTHON) tools/disc/verify.py --version $(VERSION) --files

hygiene:
	python3 tools/check_hygiene.py --all

redux:
	tools/build_redux.sh
