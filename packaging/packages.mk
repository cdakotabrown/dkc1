# Targets for players and packages. The Makefile takes them in with one line:   -include packaging/packages.mk
# (docs/packages.md). Everything goes into build/; nothing is uploaded.

# A fresh clone has no disassembly yet: `make pc window` then makes it first (python3 and the ROM are enough,
# no assembler). Only when the file is missing: nothing is regenerated behind anybody's back.
build/disasm.json:
	$(MAKE) disasm

# The program for Windows, on Linux or WSL with MinGW-w64: build/win/dkc1.exe
windows:
	packaging/build.sh --windows

# The packages for players, checked for leaks and played on both systems: build/dist/
packages:
	$(PY) packaging/make_packages.py
# The leak check of the finished packages alone; its own test, with a planted leak of each kind
leak-check:
	$(PY) packaging/leak_check.py build/dist/dkc1-linux.tar.gz build/dist/dkc1-windows.zip
leak-check-plants:
	$(PY) packaging/leak_check.py --plant build/dist/dkc1-linux.tar.gz
# Every file that git would take: the ROM's contents in any form, tables, private things, licences
audit:
	$(PY) packaging/audit.py

# Every C file in git through the compiler, without a ROM (also what the workflow on GitHub runs)
compile-check:
	packaging/compile_check.sh $(PC_CC)

# Is anything of the ROM in the files git would take?
rom-check:
	$(PY) packaging/rom_check.py $(BASEROM) $$(git ls-files --cached --others --exclude-standard)
.PHONY: windows compile-check rom-check packages leak-check leak-check-plants audit
