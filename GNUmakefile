
# Clear suffix list
.SUFFIXES:

# Delete the target of a failed recipe
.DELETE_ON_ERROR:

SHELL = /bin/sh
ARCH := x86_64

override IMAGE_NAME := zenithOS-$(ARCH)
override KERNEL_OUTPUT := kernel.elf
KERNEL_BUILD_DIR := kernel/build

HDD_IMAGE_SIZE := 64

override HDD_HEADS := 64
override HDD_SECTORS_PER_TRACK := 32
override HDD_CYLINDER_SECTORS := $(shell echo $$(( $(HDD_HEADS) * $(HDD_SECTORS_PER_TRACK) )))

override HDD_PART_START := $(HDD_CYLINDER_SECTORS)
override HDD_PART_SECTORS := $(shell echo $$(( ($(HDD_IMAGE_SIZE) - 2) * $(HDD_CYLINDER_SECTORS) )))
override HDD_PART_END := $(shell echo $$(( $(HDD_PART_START) + $(HDD_PART_SECTORS) - 1 )))
override HDD_PART_OFFSET := $(shell echo $$(( $(HDD_PART_START) * 512 )))

ifeq ($(ARCH), x86_64)
	override LIMINE_EFI := BOOTX64.EFI BOOTIA32.EFI
    override XORRISO_BIOS_FLAGS := \
        -b boot/limine/limine-bios-cd.bin -no-emul-boot -boot-load-size 4 -boot-info-table
	override SGDISK_FLAGS := -m 1 
else
	override XORRISO_BIOS_FLAGS :=
	override SGDISK_FLAGS :=
endif



### QEMU flags and Limine stuff ###



QEMUFLAGS := -m 2G

ifeq ($(ARCH), x86_64)
	QEMU_MACHINE := -M q35
	QEMU_CPU := 
	QEMU_DEVICES := 
#	 QEMU_DEVICES := \
#		 -device qemu-xhci \
#		 -device usb-kbd \
#		 -device usb-mouse
else
	$(error Architecture $(ARCH) not supported)
endif

override QEMUFLAGS := \
	$(QEMU_MACHINE) \
	$(QEMU_CPU) \
	$(QEMU_DEVICES) \
	$(QEMUFLAGS)

override QEMU_UEFI_FLAGS := \
	-drive if=pflash,unit=0,format=raw,file=edk2-ovmf-bins/ovmf-code-$(ARCH).fd,readonly=on


# Toolchain for building the 'limine' executable for the host
HOST_CC := cc
HOST_CFLAGS := -g -O2 -pipe
HOST_CPPFLAGS :=
HOST_LDFLAGS :=
HOST_LIBS :=



### Targets ###



.PHONY: all
all: $(IMAGE_NAME).iso

.PHONY: all-hdd
all-hdd: $(IMAGE_NAME).hdd

.PHONY: run
run: edk2-ovmf-bins
	qemu-system-$(ARCH) \
		-cdrom $(IMAGE_NAME).iso \
		$(QEMUFLAGS) \
		$(QEMU_UEFI_FLAGS)


.PHONY: run-hdd
run-hdd: edk2-ovmf-bins
	qemu-system-$(ARCH) \
		-hda $(IMAGE_NAME).hdd \
		$(QEMUFLAGS) \
		$(QEMU_UEFI_FLAGS)


ifeq ($(ARCH), x86_64)
.PHONY: run-bios
run-bios: $(IMAGE_NAME).iso
	qemu-system-$(ARCH) \
		-cdrom $(IMAGE_NAME).iso \
		-boot d \
		$(QEMUFLAGS)


run-hdd-bios: edk2-ovmf-bins
	qemu-system-$(ARCH) \
		-hda $(IMAGE_NAME).hdd \
		$(QEMUFLAGS)
endif


.PHONY: debug
debug:
	qemu-system-$(ARCH) \
		-cdrom $(IMAGE_NAME).iso \
		-monitor stdio \
		-no-shutdown \
		-no-reboot \
		$(QEMUFLAGS)


.INTERMEDIATE: edk2-ovmf-bins.tar.gz
edk2-ovmf-bins.tar.gz:
	curl --progress-bar --fail --fail-early --retry 2 -L -o $@ https://github.com/osdev0/edk2-ovmf-stable-bins/releases/latest/download/edk2-ovmf-bins.tar.gz

edk2-ovmf-bins: edk2-ovmf-bins.tar.gz
	rm -rf edk2-ovmf-bins
	gunzip < edk2-ovmf-bins.tar.gz | tar -xf -

# Limine stuff
limine-binary/limine:
	rm -rf $@
	curl --progress-bar --fail --fail-early --retry 2 -L -o limine-binary.tar.gz https://github.com/Limine-Bootloader/Limine/releases/latest/download/limine-binary.tar.gz
	gunzip < limine-binary.tar.gz | tar -xf -
	$(MAKE) -C limine-binary \
		CC="$(HOST_CC)" \
		CFLAGS="$(HOST_CFLAGS)" \
		CPPFLAGS="$(HOST_CPPFLAGS)" \
		LDFLAGS="$(HOST_LDFLAGS)" \
		LIBS="$(HOST_LIBS)"


.PHONY: getKernelDeps
getKernelDeps:
	$(MAKE) -C kernel getDeps

.PHONY: kernel
kernel: getKernelDeps
	$(MAKE) -C kernel


$(IMAGE_NAME).iso: limine-binary/limine kernel
	rm -rf isoRoot
	mkdir -p isoRoot/boot/limine
	cp $(KERNEL_BUILD_DIR)/bin-$(ARCH)/$(KERNEL_OUTPUT) isoRoot/boot
	cp limine.conf limine-binary/limine-uefi-cd.bin isoRoot/boot/limine

ifeq ($(ARCH), x86_64)
	cp limine-binary/limine-bios.sys limine-binary/limine-bios-cd.bin isoRoot/boot/limine/
endif

	mkdir -p isoRoot/EFI/BOOT
	cp $(addprefix limine-binary/, $(LIMINE_EFI)) isoRoot/EFI/BOOT/
	xorriso -as mkisofs -R -r -J $(XORRISO_BIOS_FLAGS) \
		-hfsplus -apm-block-size 2048 \
		--efi-boot boot/limine/limine-uefi-cd.bin \
		-efi-boot-part --efi-boot-image --protective-msdos-label \
		isoRoot -o $(IMAGE_NAME).iso

ifeq ($(ARCH), x86_64)
	./limine-binary/limine bios-install $(IMAGE_NAME).iso
endif

	rm -rf isoRoot


$(IMAGE_NAME).hdd: limine-binary/limine kernel
	rm -f $(IMAGE_NAME).hdd
	dd if=/dev/null bs=1024k seek=$(HDD_IMAGE_SIZE) of=$(IMAGE_NAME).hdd
	PATH=$$PATH:/usr/sbin:/sbin sgdisk $(IMAGE_NAME).hdd -n 1:$(HDD_PART_START):$(HDD_PART_END) -t 1:ef00 $(SGDISK_FLAGS)

ifeq ($(ARCH), x86_64)
	./limine-binary/limine bios-install $(IMAGE_NAME).hdd
endif

	mformat -i $(IMAGE_NAME).hdd@@$(HDD_PART_OFFSET) -T $(HDD_PART_SECTORS) -h $(HDD_HEADS) -s $(HDD_SECTORS_PER_TRACK) ::
	mmd -i $(IMAGE_NAME).hdd@@$(HDD_PART_OFFSET) ::/EFI ::/EFI/BOOT ::/boot ::/boot/limine
	mcopy -i $(IMAGE_NAME).hdd@@$(HDD_PART_OFFSET) $(KERNEL_BUILD_DIR)/bin-$(ARCH)/$(KERNEL_OUTPUT) ::/boot
	mcopy -i $(IMAGE_NAME).hdd@@$(HDD_PART_OFFSET) limine.conf ::/boot/limine

ifeq ($(ARCH), x86_64)
	mcopy -i $(IMAGE_NAME).hdd@@$(HDD_PART_OFFSET) limine-binary/limine-bios.sys ::/boot/limine
endif

	mcopy -i $(IMAGE_NAME).hdd@@$(HDD_PART_OFFSET) $(addprefix limine-binary/, $(LIMINE_EFI)) ::/EFI/BOOT


.PHONY: clean
clean:
	$(MAKE) -C kernel clean
	rm -rf isoRoot $(IMAGE_NAME).iso $(IMAGE_NAME).hdd


.PHONY: distclean
distclean:
	$(MAKE) -C kernel distclean
	rm -rf isoRoot *.iso *.hdd \
	limine-binary limine-binary.tar.gz \
	edk2-ovmf-bins edk2-ovmf.bins.tar.gz