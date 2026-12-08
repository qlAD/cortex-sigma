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
OBJECTS := $(BUILD)/entry.o $(BUILD)/mstart.o $(BUILD)/main.o \
    $(BUILD)/uart.o $(BUILD)/panic.o $(BUILD)/trap_entry.o $(BUILD)/trap.o \
    $(BUILD)/page.o $(BUILD)/vm.o $(BUILD)/user.o $(BUILD)/user_image.o \
    $(BUILD)/smp.o $(BUILD)/sync.o $(BUILD)/virtio_blk.o $(BUILD)/swap.o $(BUILD)/disk_test.o \
    $(BUILD)/fs.o $(BUILD)/fs_test.o $(BUILD)/file_syscall.o $(BUILD)/shell.o $(BUILD)/elf_load.o
USER_OBJECTS := $(BUILD)/hello.o
ifneq ($(PAGING_DEMO),0)
USER_OBJECTS += $(BUILD)/paging.o
endif
ifneq ($(FILE_DEMO),0)
USER_OBJECTS += $(BUILD)/file_test.o
endif

ARCH_FLAGS := -march=rv64imac_zicsr_zifencei -mabi=lp64 -mcmodel=medany -mno-relax
CFLAGS := -std=c11 -O2 -g -Wall -Wextra -ffreestanding -fno-pie \
    -fno-stack-protector -fno-asynchronous-unwind-tables -msmall-data-limit=0
LDFLAGS := -nostdlib -static -no-pie -Wl,--build-id=none,--no-relax -T linker.ld

.PHONY: all disk qemu qemu-gdb
.DELETE_ON_ERROR:

all: $(KERNEL) disk

disk: | $(BUILD)
	test -e "$(DISK)" || python3 -c 'import sys; open(sys.argv[1], "xb").truncate(8 * 1024 * 1024)' "$(DISK)"

$(BUILD):
	mkdir -p $@

$(BUILD)/entry.o: boot/entry.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) -g -c $< -o $@

$(BUILD)/mstart.o: boot/mstart.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) -g -c $< -o $@

$(BUILD)/main.o: kernel/main.c kernel/boot.h kernel/panic.h drivers/uart.h kernel/trap.h \
                 mm/page.h mm/vm.h kernel/user.h kernel/smp.h drivers/virtio_blk.h \
                 kernel/disk_test.h kernel/fs_test.h kernel/shell.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) \
		-DCORTEX_PANIC_TEST=$(PANIC_TEST) \
		-DCORTEX_VM_FAULT_TEST=$(VM_FAULT_TEST) \
		-DCORTEX_FS_DEMO=$(FS_DEMO) -DCORTEX_SHELL_DEMO=$(SHELL_DEMO) \
		-c $< -o $@

$(BUILD)/panic.o: kernel/panic.c kernel/panic.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/uart.o: drivers/uart.c drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/trap_entry.o: kernel/trap_entry.S | $(BUILD)
	$(CC) $(ARCH_FLAGS) -g -c $< -o $@

$(BUILD)/trap.o: kernel/trap.c kernel/trap.h kernel/panic.h drivers/uart.h kernel/user.h kernel/shell.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/page.o: mm/page.c mm/page.h kernel/panic.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/vm.o: mm/vm.c mm/vm.h mm/page.h mm/swap.h kernel/panic.h \
               abi/user_layout.h abi/disk_layout.h drivers/virtio_blk.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -DVM_ANON_RESIDENT_LIMIT=$(ANON_LIMIT) -c $< -o $@

$(BUILD)/hello.o: user/hello.S abi/syscall.h abi/user_layout.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) -DCORTEX_PAGING_DEMO=$(PAGING_DEMO) -DCORTEX_FILE_DEMO=$(FILE_DEMO) -g -c $< -o $@

$(BUILD)/file_test.o: user/file_test.c abi/syscall.h abi/user_layout.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -DCORTEX_PAGING_DEMO=$(PAGING_DEMO) -c $< -o $@

$(BUILD)/paging.o: user/paging.S abi/user_layout.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) -DCORTEX_PAGING_FAULT_TEST=$(PAGING_FAULT_TEST) -g -c $< -o $@

$(BUILD)/user.elf: $(USER_OBJECTS) user/user.ld
	$(CC) $(ARCH_FLAGS) -nostdlib -static -no-pie \
	-Wl,--build-id=none,--no-relax -T user/user.ld $(USER_OBJECTS) -o $@

$(BUILD)/user.bin: $(BUILD)/user.elf
	$(OBJCOPY) -O binary --only-section=.text $< $@

$(BUILD)/user_image.o: kernel/user_image.S $(BUILD)/user.bin
	$(CC) $(ARCH_FLAGS) -DUSER_IMAGE='"$(BUILD)/user.bin"' -c $< -o $@

$(BUILD)/user.o: kernel/user.c kernel/user.h kernel/file_syscall.h kernel/trap.h kernel/panic.h \
	abi/syscall.h abi/user_layout.h abi/disk_layout.h drivers/uart.h drivers/virtio_blk.h \
	fs/fs.h mm/page.h mm/vm.h mm/swap.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -DCORTEX_PAGING_DEMO=$(PAGING_DEMO) \
		-DCORTEX_FILE_DEMO=$(FILE_DEMO) -DVM_ANON_RESIDENT_LIMIT=$(ANON_LIMIT) -c $< -o $@

$(BUILD)/file_syscall.o: kernel/file_syscall.c kernel/file_syscall.h abi/syscall.h \
                         fs/fs.h mm/vm.h abi/user_layout.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/smp.o: kernel/smp.c kernel/smp.h kernel/panic.h kernel/trap.h drivers/uart.h kernel/sync.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -DCORTEX_BOOT_HARTS=$(CPUS) -c $< -o $@

$(BUILD)/sync.o: kernel/sync.c kernel/sync.h kernel/panic.h drivers/uart.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/virtio_blk.o: drivers/virtio_blk.c drivers/virtio_blk.h kernel/panic.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/swap.o: mm/swap.c mm/swap.h mm/page.h abi/disk_layout.h drivers/virtio_blk.h kernel/panic.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/disk_test.o: kernel/disk_test.c kernel/disk_test.h kernel/panic.h drivers/uart.h \
                     mm/swap.h mm/page.h abi/disk_layout.h drivers/virtio_blk.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/fs.o: fs/fs.c fs/fs.h abi/disk_layout.h drivers/virtio_blk.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/fs_test.o: kernel/fs_test.c kernel/fs_test.h kernel/panic.h drivers/uart.h fs/fs.h mm/page.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(KERNEL): $(OBJECTS) linker.ld
	$(CC) $(ARCH_FLAGS) $(LDFLAGS) $(OBJECTS) -o $@

qemu: $(KERNEL) disk
	$(QEMU) -machine virt -cpu $(QEMU_CPU) -bios none -kernel $(KERNEL) \
		-m 128M -smp $(CPUS) -nographic $(QEMU_DISK)

qemu-gdb: $(KERNEL) disk
	$(QEMU) -machine virt -cpu $(QEMU_CPU) -bios none -kernel $(KERNEL) \
		-m 128M -smp $(CPUS) -nographic $(QEMU_DISK) -S -gdb tcp:127.0.0.1:$(GDB_PORT)

.PHONY: shell-app
shell-app: $(BUILD)/shell-app.elf

$(BUILD)/disk_app.o: user/disk_app.S abi/syscall.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) -c $< -o $@

$(BUILD)/shell-app.elf: $(BUILD)/disk_app.o user/disk_app.ld
	$(CC) $(ARCH_FLAGS) -nostdlib -static -no-pie \
		-Wl,--build-id=none,--no-relax -T user/disk_app.ld $< -o $@

$(BUILD)/shell.o: kernel/shell.c kernel/shell.h kernel/elf_load.h kernel/panic.h \
                   kernel/trap.h abi/syscall.h drivers/uart.h fs/fs.h mm/vm.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/elf_load.o: kernel/elf_load.c kernel/elf_load.h fs/fs.h \
                      mm/page.h mm/vm.h abi/user_layout.h | $(BUILD)
	$(CC) $(ARCH_FLAGS) $(CFLAGS) -c $< -o $@
