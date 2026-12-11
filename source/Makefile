CROSS_COMPILE ?= riscv64-linux-gnu-
QEMU ?= qemu-system-riscv64
CPUS ?= 3
PANIC_TEST ?= 0
VM_FAULT_TEST ?= 0
FS_DEMO ?= 1
SHELL_DEMO ?= 0
FILE_DEMO ?= $(FS_DEMO)
PAGING_DEMO ?= 1
ANON_LIMIT ?= 3
PAGING_FAULT_TEST ?= 0
GDB_PORT ?= 1234
QEMU_CPU ?= rv64,sstc=true

CC := $(CROSS_COMPILE)gcc
OBJCOPY := $(CROSS_COMPILE)objcopy
BUILD := ../build
KERNEL := $(BUILD)/kernel.elf
DISK ?= $(BUILD)/disk.img
QEMU_DISK = -global virtio-mmio.force-legacy=false \
    -drive if=none,id=cortex-disk,format=raw,cache=writethrough,file="$(DISK)" \
    -device virtio-blk-device,drive=cortex-disk

OBJECTS := $(BUILD)/entry.o $(BUILD)/machine_start.o $(BUILD)/init.o \
    $(BUILD)/uart.o $(BUILD)/panic.o $(BUILD)/trap_entry.o $(BUILD)/trap.o \
    $(BUILD)/page_allocator.o $(BUILD)/address_space.o $(BUILD)/pager.o \
    $(BUILD)/user_runtime.o $(BUILD)/embedded_image.o $(BUILD)/syscall.o \
    $(BUILD)/smp.o $(BUILD)/sync.o $(BUILD)/virtio_blk.o $(BUILD)/swap.o \
    $(BUILD)/disk_test.o $(BUILD)/cortexfs.o $(BUILD)/filesystem_test.o \
    $(BUILD)/selftest.o $(BUILD)/trap_test.o $(BUILD)/page_test.o \
    $(BUILD)/file_syscall.o $(BUILD)/shell.o $(BUILD)/elf_loader.o

USER_OBJECTS := $(BUILD)/embedded_workload.o
ifneq ($(PAGING_DEMO),0)
USER_OBJECTS += $(BUILD)/paging_workload.o
endif
ifneq ($(FILE_DEMO),0)
USER_OBJECTS += $(BUILD)/file_workload.o
endif

ARCH_FLAGS := -march=rv64imac_zicsr_zifencei -mabi=lp64 -mcmodel=medany -mno-relax
CFLAGS := -I. -std=c11 -O2 -g -Wall -Wextra -ffreestanding -fno-pie \
    -fno-stack-protector -fno-asynchronous-unwind-tables -msmall-data-limit=0
ASFLAGS := -I. -g
LDFLAGS := -nostdlib -static -no-pie -Wl,--build-id=none,--no-relax \
    -T arch/riscv64/kernel.ld

.PHONY: all disk qemu qemu-gdb disk-app
.DELETE_ON_ERROR:

all: $(KERNEL) disk

disk: | $(BUILD)
	test -e "$(DISK)" || python3 -c 'import sys; open(sys.argv[1], "xb").truncate(8 * 1024 * 1024)' "$(DISK)"

$(BUILD):
	mkdir -p $@

$(BUILD)/entry.o: arch/riscv64/entry.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(ASFLAGS) -c $< -o $@

$(BUILD)/machine_start.o: arch/riscv64/machine_start.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(ASFLAGS) -c $< -o $@

$(BUILD)/trap_entry.o: arch/riscv64/trap_entry.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(ASFLAGS) -c $< -o $@

$(BUILD)/init.o: kernel/init.c kernel/panic.h kernel/trap.h kernel/user_runtime.h \
                 kernel/smp.h kernel/shell.h drivers/uart.h drivers/virtio_blk.h \
                 mm/page_allocator.h mm/address_space.h selftest/selftest.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) \
		-DCORTEX_PANIC_TEST=$(PANIC_TEST) -DCORTEX_VM_FAULT_TEST=$(VM_FAULT_TEST) \
		-DCORTEX_FS_DEMO=$(FS_DEMO) -DCORTEX_SHELL_DEMO=$(SHELL_DEMO) -c $< -o $@

$(BUILD)/panic.o: kernel/panic.c kernel/panic.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/uart.o: drivers/uart.c drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/trap.o: kernel/trap.c kernel/trap.h kernel/panic.h kernel/shell.h \
                 kernel/syscall.h kernel/user_runtime.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/page_allocator.o: mm/page_allocator.c mm/page_allocator.h kernel/panic.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/address_space.o: mm/address_space.c mm/address_space.h mm/page_allocator.h \
                         mm/pager.h drivers/virtio_blk.h kernel/panic.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/pager.o: mm/pager.c mm/pager.h mm/address_space.h mm/page_allocator.h \
                  mm/swap.h kernel/panic.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -DVM_ANON_RESIDENT_LIMIT=$(ANON_LIMIT) -c $< -o $@

$(BUILD)/embedded_workload.o: user/embedded_workload.S abi/syscall.h abi/user_layout.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(ASFLAGS) -DCORTEX_PAGING_DEMO=$(PAGING_DEMO) \
		-DCORTEX_FILE_DEMO=$(FILE_DEMO) -c $< -o $@

$(BUILD)/file_workload.o: user/file_workload.c abi/syscall.h abi/user_layout.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -DCORTEX_PAGING_DEMO=$(PAGING_DEMO) -c $< -o $@

$(BUILD)/paging_workload.o: user/paging_workload.S abi/user_layout.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(ASFLAGS) -DCORTEX_PAGING_FAULT_TEST=$(PAGING_FAULT_TEST) -c $< -o $@

$(BUILD)/user.elf: $(USER_OBJECTS) user/user.ld
	$(CC) $(ARCH_FLAGS) -nostdlib -static -no-pie \
		-Wl,--build-id=none,--no-relax -T user/user.ld $(USER_OBJECTS) -o $@

$(BUILD)/user.bin: $(BUILD)/user.elf
	$(OBJCOPY) -O binary --only-section=.text $< $@

$(BUILD)/embedded_image.o: user/embedded_image.S $(BUILD)/user.bin
	$(CC) $(ARCH_FLAGS) $(ASFLAGS) -DUSER_IMAGE='"$(BUILD)/user.bin"' -c $< -o $@

$(BUILD)/user_runtime.o: kernel/user_runtime.c kernel/user_runtime.h kernel/file_syscall.h \
                         kernel/trap.h kernel/panic.h abi/syscall.h abi/user_layout.h \
                         fs/cortexfs.h mm/page_allocator.h mm/address_space.h mm/pager.h \
                         mm/swap.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -DCORTEX_PAGING_DEMO=$(PAGING_DEMO) \
		-DCORTEX_FILE_DEMO=$(FILE_DEMO) -DVM_ANON_RESIDENT_LIMIT=$(ANON_LIMIT) -c $< -o $@

$(BUILD)/syscall.o: kernel/syscall.c kernel/syscall.h kernel/trap.h \
                    kernel/user_runtime.h abi/syscall.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/file_syscall.o: kernel/file_syscall.c kernel/file_syscall.h abi/syscall.h \
                         fs/cortexfs.h mm/address_space.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/smp.o: kernel/smp.c kernel/smp.h kernel/panic.h kernel/trap.h \
                kernel/sync.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -DCORTEX_BOOT_HARTS=$(CPUS) -c $< -o $@

$(BUILD)/sync.o: kernel/sync.c kernel/sync.h kernel/panic.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/virtio_blk.o: drivers/virtio_blk.c drivers/virtio_blk.h kernel/panic.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/swap.o: mm/swap.c mm/swap.h mm/page_allocator.h abi/disk_layout.h \
                 drivers/virtio_blk.h kernel/panic.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/disk_test.o: selftest/disk_test.c selftest/selftest.h kernel/panic.h \
                      drivers/uart.h mm/swap.h mm/page_allocator.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/cortexfs.o: fs/cortexfs.c fs/cortexfs.h abi/disk_layout.h drivers/virtio_blk.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/filesystem_test.o: selftest/filesystem_test.c selftest/selftest.h \
                            kernel/panic.h drivers/uart.h fs/cortexfs.h \
                            mm/page_allocator.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/selftest.o: selftest/selftest.c selftest/selftest.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/trap_test.o: selftest/trap_test.c selftest/selftest.h kernel/trap.h \
                      kernel/panic.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/page_test.o: selftest/page_test.c selftest/selftest.h mm/page_allocator.h \
                      kernel/panic.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/shell.o: kernel/shell.c kernel/shell.h kernel/elf_loader.h kernel/panic.h \
                  kernel/trap.h abi/syscall.h drivers/uart.h fs/cortexfs.h \
                  mm/address_space.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/elf_loader.o: kernel/elf_loader.c kernel/elf_loader.h fs/cortexfs.h \
                       mm/page_allocator.h mm/address_space.h abi/user_layout.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(KERNEL): $(OBJECTS) arch/riscv64/kernel.ld
	$(CC) $(ARCH_FLAGS) $(LDFLAGS) $(OBJECTS) -o $@

qemu: $(KERNEL) disk
	$(QEMU) -machine virt -cpu $(QEMU_CPU) -bios none -kernel $(KERNEL) \
		-m 128M -smp $(CPUS) -nographic $(QEMU_DISK)

qemu-gdb: $(KERNEL) disk
	$(QEMU) -machine virt -cpu $(QEMU_CPU) -bios none -kernel $(KERNEL) \
		-m 128M -smp $(CPUS) -nographic $(QEMU_DISK) -S -gdb tcp:127.0.0.1:$(GDB_PORT)

disk-app: $(BUILD)/disk-app.elf

$(BUILD)/disk_app.o: user/disk_app.S abi/syscall.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(ASFLAGS) -c $< -o $@

$(BUILD)/disk-app.elf: $(BUILD)/disk_app.o user/disk_app.ld
	$(CC) $(ARCH_FLAGS) -nostdlib -static -no-pie \
		-Wl,--build-id=none,--no-relax -T user/disk_app.ld $< -o $@
