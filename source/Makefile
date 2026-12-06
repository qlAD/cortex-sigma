CROSS_COMPILE ?= riscv64-linux-gnu-
QEMU ?= qemu-system-riscv64
CPUS ?= 1
PANIC_TEST ?= 0
VM_FAULT_TEST ?= 0
GDB_PORT ?= 1234
QEMU_CPU ?= rv64,sstc=true

CC := $(CROSS_COMPILE)gcc
BUILD := ../build
KERNEL := $(BUILD)/kernel.elf
OBJECTS := $(BUILD)/entry.o $(BUILD)/mstart.o $(BUILD)/main.o \
    $(BUILD)/uart.o $(BUILD)/panic.o $(BUILD)/trap_entry.o $(BUILD)/trap.o \
    $(BUILD)/page.o $(BUILD)/vm.o

ARCH_FLAGS := -march=rv64imac_zicsr -mabi=lp64 -mcmodel=medany -mno-relax
CFLAGS := -std=c11 -O2 -g -Wall -Wextra -ffreestanding -fno-pie \
    -fno-stack-protector -fno-asynchronous-unwind-tables -msmall-data-limit=0
LDFLAGS := -nostdlib -static -no-pie -Wl,--build-id=none,--no-relax -T linker.ld

.PHONY: all qemu qemu-gdb
.DELETE_ON_ERROR:

all: $(KERNEL)

$(BUILD):
	mkdir -p $@

$(BUILD)/entry.o: boot/entry.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) -g -c $< -o $@

$(BUILD)/mstart.o: boot/mstart.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) -g -c $< -o $@

$(BUILD)/main.o: kernel/main.c kernel/boot.h kernel/panic.h drivers/uart.h kernel/trap.h \
                 mm/page.h mm/vm.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) \
		-DCORTEX_PANIC_TEST=$(PANIC_TEST) \
		-DCORTEX_VM_FAULT_TEST=$(VM_FAULT_TEST) \
		-c $< -o $@

$(BUILD)/panic.o: kernel/panic.c kernel/panic.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/uart.o: drivers/uart.c drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/trap_entry.o: kernel/trap_entry.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) -g -c $< -o $@

$(BUILD)/trap.o: kernel/trap.c kernel/trap.h kernel/panic.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/page.o: mm/page.c mm/page.h kernel/panic.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/vm.o: mm/vm.c mm/vm.h mm/page.h kernel/panic.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(KERNEL): $(OBJECTS) linker.ld
	$(CC) $(ARCH_FLAGS) $(LDFLAGS) $(OBJECTS) -o $@

qemu: $(KERNEL)
	$(QEMU) -machine virt -cpu $(QEMU_CPU) -bios none -kernel $(KERNEL) \
		-m 128M -smp $(CPUS) -nographic

qemu-gdb: $(KERNEL)
	$(QEMU) -machine virt -cpu $(QEMU_CPU) -bios none -kernel $(KERNEL) \
		-m 128M -smp $(CPUS) -nographic -S -gdb tcp:127.0.0.1:$(GDB_PORT)