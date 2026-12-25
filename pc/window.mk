# The window program (docs/frontend.md): everything of the headless one but main.o, plus the front end on SDL2. Included by the Makefile.
SDL_CONFIG ?= sdl2-config
WIN_SRC    := $(filter-out $(PC_COMMON),$(notdir $(basename $(wildcard $(foreach p,sdl_*.c ui_*.c settings.c rewind.c window.c,$(PCB)/s/pc/src/$(p))))))
WIN_OBJ    := $(WIN_SRC:%=$(PCB)/obj/%.o)
$(WIN_OBJ): PC_INC += $(shell $(SDL_CONFIG) --cflags) -Wextra -Wno-missing-field-initializers
$(PCB)/dkc1: $(foreach o,$(GEN) $(PC_COMMON) $(PC_LAKE) $(C_AREAS:%=c_%),$(PCB)/obj/$(o).o) $(WIN_OBJ)
	$(PC_CC) -o $@ $^ $(PC_LDFLAGS) $(shell $(SDL_CONFIG) --libs) -lm
.PHONY: window
window: $(PCB)/dkc1
