
# This is a modified version of GNUmakefile provided in the limine-c-template repository:
# https://github.com/Limine-Bootloader/limine-c-template/blob/trunk/kernel/GNUmakefile

# Clear suffix list
.SUFFIXES:

# Delete the target of a failed recipe
.DELETE_ON_ERROR:

SHELL = /bin/sh
ARCH := x86_64

# Directory when object files will be generated
BUILD_DIR := build

# General include directory for C header files
INCLUDE_DIR := include

# Name of final executable
override OUTPUT := kernel.elf

# Change PREFIX if the cross compiler is in another directory
PREFIX := /usr/local/cross
TOOLCHAIN_PREFIX := $(ARCH)-elf-

CC := $(PREFIX)/bin/$(TOOLCHAIN_PREFIX)gcc
LD := $(PREFIX)/bin/$(TOOLCHAIN_PREFIX)ld
AS := $(PREFIX)/bin/$(TOOLCHAIN_PREFIX)as
AR := $(PREFIX)/bin/$(TOOLCHAIN_PREFIX)ar
STRIP := $(PREFIX)/bin/$(TOOLCHAIN_PREFIX)strip

ifeq ($(filter $(ARCH), x86_64),)
	$(error Architecture $(ARCH) not supported)
endif

# C flags
CFLAGS := -g -O2 -pipe

# C preprocessor flags
CPPFLAGS :=

# Linker flags
LDFLAGS :=

ifeq ($(ARCH), x86_64)
	NASMFLAGS := -g
endif

ifeq ($(wildcard $(CC)), )
	$(error $(CC) doesn't exist. Make sure you have a cross compiler)
endif



### Macros to manage flags ###



# Check if CFLAGS enables LTO, decided by the last -flto or -fno-lto.
override CFLAGS_HAS_LTO := $(shell ! printf '%s\n' $(CFLAGS) | grep -E '^-f(no-)?lto(=|$$)' | tail -n 1 | grep -q '^-flto'; echo $$?)

# The name of a flag, up to any "=", with the dashes after the first made
# optional, as compilers leave the value out or spell the flag differently.
override FLAG_NAME = -$(subst -,-?,$(patsubst -%,%,$(firstword $(subst =, ,$(1)))))

# Look for a diagnostic naming the flag, in the untranslated C locale. The
# name has to stand on its own, as "-pie" would otherwise be found inside
# a complaint about "-no-pie".
override FLAG_IS_NAMED = grep -qE '(error|warning|note):.*[^[:alnum:]]($(call FLAG_NAME,$(1))$(if $(2),|$(call FLAG_NAME,$(2))))([^-[:alnum:]]|$$)'

# Check if the compiler supports a flag when linking, linking nothing.
override CC_HAS_LINK_FLAG = $(shell LC_ALL=C $(CC) $(CFLAGS) $(LDFLAGS) $(1) -Wl,--version 2>&1 >/dev/null | $(call FLAG_IS_NAMED,$(1),$(2)); echo $$?)

# Check if the linker supports a flag by searching its help, as older GNU
# ld take unknown flags for different ones (-no-pie for -n -o -pie).
override LD_HAS_FLAG = $(shell ! LC_ALL=C $(CC) $(CFLAGS) $(LDFLAGS) -Wl,--help 2>/dev/null | grep -qE '(^|[[:space:]])-?$(1)([[:space:],=[]|$$)'; echo $$?)



### Flags setup ###



override CFLAGS += \
	-Wall \
	-Wextra \
	-Wpedantic \
	-std=gnu23 \
	-ffreestanding \
	-fno-asynchronous-unwind-tables \
    -fno-unwind-tables \
	-fno-common \
	-fno-strict-aliasing \
	-fno-stack-protector \
	-fno-stack-check \
	-fno-lto \
	-fno-PIC \
	-ffunction-sections \
	-fdata-sections \
	-fexec-charset=cp437 \
	-masm=intel

override CPPFLAGS := \
	-nostdinc \
	-I $(INCLUDE_DIR) \
	-I uACPI/include \
	-I limine/limine-protocol/include \
	-isystem freestnd-c-hdrs-0bsd/include \
	$(CPPFLAGS) \
	-MD \
	-MP

ifeq ($(ARCH), x86_64)
	override NASMFLAGS := \
		$(patsubst -g, -g -F dwarf, $(NASMFLAGS)) \
		-i . \
		-Wall
endif

override LDFLAGS := \
	-nostdlib \
	-static \
	-z max-page-size=0x1000 \
	-z common-page-size=0x1000 \
	-z noexecstack \
	--gc-sections \
	-T arch/$(ARCH)/linker.lds \
	--build-id=sha1 \
	$(LDFLAGS)

# Flags specific to an architecture
ifeq ($(ARCH), x86_64)
	override CFLAGS += \
		-m64 \
		-march=x86-64 \
		-mabi=sysv \
		-mno-80387 \
		-mno-red-zone \
		-mcmodel=kernel

	override LDFLAGS += \
		-m elf_x86_64

	override NASMFLAGS := \
		-f elf64 \
		$(NASMFLAGS)
endif

ifeq ($(call CC_HAS_COMPILE_FLAG,-fno-stack-clash-protection),1)
    override CFLAGS += \
        -fno-stack-clash-protection
endif

# Architecture specific checks
ifeq ($(ARCH),x86_64)
    ifeq ($(call CC_HAS_COMPILE_FLAG,-fcf-protection=none),1)
        override CFLAGS += \
            -fcf-protection=none
    endif
    # GCC needs this flag for interrupt handlers and Clang below 3.9 has
    # no name for it, where only a long double could reach the x87.
    ifeq ($(call CC_HAS_COMPILE_FLAG,-mno-80387),1)
        override CFLAGS += \
            -mno-80387
    endif
endif

# Some compilers link static PIEs even when asked for -static, so pass
# them -no-pie when linking if they support it.
ifeq ($(call CC_HAS_LINK_FLAG,-no-pie),1)
    override LDFLAGS += \
        -no-pie
endif



### File management ###



# Get all files to be compiled minus architecture specific files and clean up the result
# * Note to self: the first -path doesn't exclude the second one!!!
override ALL_FILES := $(shell find -L . \( \
		-path "*/arch" -o \
		-path "arch" -o \
		-path "*/$(BUILD_DIR)" -o \
		-path "$(BUILD_DIR)" -o \
		-path "*/freestnd-c-hdrs-0bsd" -o \
		-path "freestnd-c-hdrs-0bsd" -o \
		-path "*/uACPI" -o \
		-path "uACPI" -o \
		-path "*/limine/limine-protocol" \
		-path "limine/limine-protocol" \) -prune \
	-o -type f -print 2>/dev/null | sed "s|^\./||" | LC_ALL=C sort -u)

# Add architecture specific files, uACPI sources
override ALL_FILES += $(shell find -L arch/$(ARCH) uACPI/source -type f 2>/dev/null | sed "s|^\./||" | LC_ALL=C sort -u)

# Filter by file type
override C_FILES := $(filter %.c, $(ALL_FILES))
override AS_FILES := $(filter %.S, $(ALL_FILES))
ifeq ($(ARCH), x86_64)
	override NASM_FILES := $(filter %.asm, $(ALL_FILES))
endif

# We only append .o so we can set specific compilation rules to distinct file types
override OBJ := $(addprefix $(BUILD_DIR)/obj-$(ARCH)/, $(C_FILES:.c=.c.o) $(AS_FILES:.S=.S.o))
override HEADER_DEPS := $(addprefix $(BUILD_DIR)/obj-$(ARCH)/, $(C_FILES:.c=.c.d) $(AS_FILES:.S=.S.d))
ifeq ($(ARCH), x86_64)
	override OBJ += $(addprefix $(BUILD_DIR)/obj-$(ARCH)/, $(NASM_FILES:.asm=.asm.o))
	override HEADER_DEPS += $(addprefix $(BUILD_DIR)/obj-$(ARCH)/, $(NASM_FILES:.asm=.asm.d))
endif

# Get all needed directories
override ALL_OBJ_DIRS := $(sort $(dir $(OBJ))) $(BUILD_DIR)/bin-$(ARCH)



### Targets and compilation rules ###



.PHONY: all
all: $(BUILD_DIR)/bin-$(ARCH)/$(OUTPUT)

.PHONY: createObjDirs
createObjDirs: $(ALL_OBJ_DIRS)

-include $(HEADER_DEPS)

$(ALL_OBJ_DIRS): GNUmakefile | getDeps
	mkdir -p "$@"

$(BUILD_DIR)/bin-$(ARCH)/$(OUTPUT): GNUmakefile arch/$(ARCH)/linker.lds $(OBJ)
	$(LD) $(LDFLAGS) $(OBJ) -o $@

# The compiler may emit calls to the memory functions and the compiler
# runtime that LTO does not account for, so never build those with LTO.
$(BUILD_DIR)/obj-$(ARCH)/string.c.o $(BUILD_DIR)/obj-$(ARCH)/freestanding-lgrt/src/freestanding-lgrt.c.o: override CFLAGS += -fno-lto

# Compilation rules for *.c files
$(BUILD_DIR)/obj-$(ARCH)/%.c.o: %.c GNUmakefile | createObjDirs
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Compilation rules for *.S files.
$(BUILD_DIR)/obj-$(ARCH)/%.S.o: %.S GNUmakefile | createObjDirs
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# https://www.nasm.us/docs/3.02/nasm02.html#section-2.1.8
ifeq ($(ARCH), x86_64)
# Compilation rules for *.asm (nasm) files.
$(BUILD_DIR)/obj-$(ARCH)/%.asm.o: %.asm GNUmakefile | createObjDirs
	nasm $(NASMFLAGS) -MD $(@:.o=.d) -MP $< -o $@
endif

# Code that gets executed before enabling SSE mustn't use SIMD instructions
# $(BUILD_DIR)/obj-$(ARCH)/arch/$(ARCH)/gdt.c.o: CFLAGS += -mgeneral-regs-only -mno-mmx -mno-sse -mno-sse2 -mskip-rax-setup
# $(BUILD_DIR)/obj-$(ARCH)/arch/$(ARCH)/idt.c.o: CFLAGS += -mgeneral-regs-only -mno-mmx -mno-sse -mno-sse2 -mskip-rax-setup

.PHONY: getDeps
getDeps:
	@test -d limine/limine-protocol || \
		git clone --depth 1 https://github.com/Limine-Bootloader/limine-protocol.git ./limine/limine-protocol

	@test -d freestnd-c-hdrs-0bsd || \
		git clone --depth 1 https://github.com/osdev0/freestnd-c-hdrs-0bsd.git ./freestnd-c-hdrs-0bsd
	
	@test -d freestanding-lgrt || \
		git clone --depth 1 https://github.com/osdev0/freestanding-lgrt.git ./freestanding-lgrt
	
	@test -d uACPI || \
		git clone --depth 1 https://github.com/uACPI/uACPI.git ./uACPI
	
	@test -f include/graphics/nanoprintf.h || \
		curl --progress-bar --fail --fail-early --retry 2 -L \
		https://raw.githubusercontent.com/charlesnicholson/nanoprintf/main/nanoprintf.h \
        -o include/graphics/nanoprintf.h


.PHONY: clean
clean:
	rm -rf $(BUILD_DIR)/bin-$(ARCH) $(BUILD_DIR)/obj-$(ARCH)


.PHONY: distclean
distclean:
	rm -rf bin-* obj-* .cache \
	limine/limine-protocol \
	freestnd-c-hdrs-0bsd \
	freestanding-lgrt \
	graphics/include/nanoprintf.h
