BUILD_DIR := build
MODS := $(patsubst packages/%/mod.toml,%,$(wildcard packages/*/mod.toml))

ifeq ($(strip $(MOD)),)

all: $(MODS)

$(MODS):
	$(MAKE) MOD=$@

list:
	@echo $(MODS)

clean:
	rm -rf $(BUILD_DIR)/packages

.PHONY: all list clean $(MODS)

else

ifeq ($(filter $(MOD),$(MODS)),)
$(error Unknown mod "$(MOD)". Available mods: $(MODS))
endif

MOD_DIR := packages/$(MOD)
TARGET := $(BUILD_DIR)/$(MOD_DIR)/mod.elf

.DEFAULT_GOAL := package

ifeq ($(OS),Windows_NT)
    LLVM_PREFIX :=
    RECOMP_MOD_TOOL ?= RecompModTool.exe
else
    RECOMP_MOD_TOOL ?= ./RecompModTool
    ifeq ($(shell uname),Darwin)
        LLVM_PREFIX := $(shell brew --prefix llvm@18 2>/dev/null)
    endif
endif

ifeq ($(origin CC),default)
    CC := $(if $(LLVM_PREFIX),$(LLVM_PREFIX)/bin/)clang
endif
ifeq ($(origin LD),default)
    LD := $(if $(LLVM_PREFIX),$(LLVM_PREFIX)/bin/)ld.lld
endif

LDSCRIPT := mod.ld
CFLAGS := -target mips -mips2 -mabi=32 -O2 -G0 -mno-abicalls -mno-odd-spreg -mno-check-zero-division \
			-fomit-frame-pointer -ffast-math -fno-unsafe-math-optimizations -fno-builtin-memset \
			-Wall -Wextra -Wno-incompatible-library-redeclaration -Wno-unused-parameter -Wno-unknown-pragmas -Wno-unused-variable \
			-Wno-missing-braces -Wno-unsupported-floating-point-opt -Werror=section
CPPFLAGS := -nostdinc -D_LANGUAGE_C -DMIPS -DGBI_DOWHILE -DF3DEX_GBI -DF3D_OLD -DTARGET_N64 -I include \
			-I mk64/include -I mk64/src -I mk64/include/libc
LDFLAGS := -nostdlib -T $(LDSCRIPT) -Map $(BUILD_DIR)/$(MOD_DIR)/mod.map --unresolved-symbols=ignore-all --emit-relocs -e 0 --no-nmagic

rwildcard = $(foreach d,$(wildcard $1*),$(call rwildcard,$d/,$2) $(filter $(subst *,%,$2),$d))
C_SRCS := $(call rwildcard,$(MOD_DIR)/src/,*.c)
C_OBJS := $(addprefix $(BUILD_DIR)/,$(C_SRCS:.c=.o))
C_DEPS := $(C_OBJS:.o=.d)

all: package

package no-post-build: $(TARGET)
	$(RECOMP_MOD_TOOL) $(MOD_DIR)/mod.toml $(BUILD_DIR)/$(MOD_DIR)

elf: $(TARGET)

$(TARGET): $(C_OBJS) $(LDSCRIPT)
	$(LD) $(C_OBJS) $(LDFLAGS) -o $@

$(BUILD_DIR)/%.o: %.c
ifeq ($(OS),Windows_NT)
	if not exist "$(subst /,\,$(@D))" mkdir "$(subst /,\,$(@D))"
else
	mkdir -p "$(@D)"
endif
	$(CC) $(CFLAGS) $(CPPFLAGS) $< -MMD -MF $(@:.o=.d) -c -o $@

clean:
	rm -rf "$(BUILD_DIR)/$(MOD_DIR)"

-include $(C_DEPS)

.PHONY: all package no-post-build elf clean

endif
