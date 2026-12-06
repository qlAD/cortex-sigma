CROSS_COMPILE ?= riscv64-linux-gnu-
QEMU ?= qemu-system-riscv64
CPUS ?= 1

CC := $(CROSS_COMPILE)gcc
BUILD := ../build
KERNEL := $(BUILD)/kernel.elf
OBJECTS := $(BUILD)/entry.o $(BUILD)/mstart.o $(BUILD)/main.o \
	$(BUILD)/uart.o

ARCH_FLAGS := -march=rv64imac_zicsr -mabi=lp64 -mcmodel=medany -mno-relax
CFLAGS := -std=c11 -O2 -g -Wall -Wextra -ffreestanding -fno-pie \
	-fno-stack-protector -fno-asynchronous-unwind-tables -msmall-data-limit=0
LDFLAGS := -nostdlib -static -no-pie -Wl,--build-id=none,--no-relax -T linker.ld

.PHONY: all qemu
.DELETE_ON_ERROR:

all: $(KERNEL)

$(BUILD):
	mkdir -p $@

$(BUILD)/entry.o: boot/entry.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) -g -c $< -o $@

$(BUILD)/mstart.o: boot/mstart.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) -g -c $< -o $@

$(BUILD)/main.o: kernel/main.c kernel/boot.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/uart.o: drivers/uart.c drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(KERNEL): $(OBJECTS) linker.ld
	$(CC) $(ARCH_FLAGS) $(LDFLAGS) $(OBJECTS) -o $@

qemu: $(KERNEL)
	$(QEMU) -machine virt -bios none -kernel $(KERNEL) \
		-m 128M -smp $(CPUS) -nographic