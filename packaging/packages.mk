# Targets for players and packages. The Makefile takes them in with one line:   -include packaging/packages.mk
# (docs/packages.md). Nothing here builds anything for passing on: a built program holds the game's code.

# A fresh clone has no disassembly yet: `make pc window` then makes it first (python3 and the ROM are enough,
# no assembler). Only when the file is missing: nothing is regenerated behind anybody's back.
build/disasm.json:
	$(MAKE) disasm

# The program for Windows, on Linux or WSL with MinGW-w64: build/win/dkc1.exe
windows:
	packaging/build.sh --windows

# Every C file in git through the compiler, without a ROM (also what the workflow on GitHub runs)
compile-check:
	packaging/compile_check.sh $(PC_CC)

# Is anything of the ROM in the files git would take?
rom-check:
	$(PY) packaging/rom_check.py $(BASEROM) $$(git ls-files --cached --others --exclude-standard)
.PHONY: windows compile-check rom-check
