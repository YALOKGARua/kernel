CC = gcc
ASM = nasm
LD = ld
CFLAGS = -m32 -fno-pie -fno-stack-protector -nostdlib -nostdinc -fno-builtin -fno-pic -mno-red-zone
LDFLAGS = -m elf_i386 -T linker.ld
ASMFLAGS = -f elf32

KERNEL_OBJ = kernel.o
BOOTLOADER_BIN = bootloader.bin
KERNEL_BIN = kernel.bin
OS_IMG = os.img

all: $(OS_IMG)

$(BOOTLOADER_BIN): bootloader.asm
	$(ASM) -f bin -o $@ $<

$(KERNEL_BIN): $(KERNEL_OBJ)
	$(LD) $(LDFLAGS) -o $@ $^

kernel.o: kernel.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(OS_IMG): $(BOOTLOADER_BIN) $(KERNEL_BIN)
	dd if=/dev/zero of=$@ bs=512 count=2880
	dd if=$(BOOTLOADER_BIN) of=$@ conv=notrunc
	dd if=$(KERNEL_BIN) of=$@ conv=notrunc seek=1

clean:
	rm -f *.o *.bin *.img

run: $(OS_IMG)
	qemu-system-i386 -fda $< -m 64

debug: $(OS_IMG)
	qemu-system-i386 -fda $< -m 64 -s -S

.PHONY: all clean run debug 