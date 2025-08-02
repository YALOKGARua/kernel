# Kernel OS

A comprehensive operating system kernel with multiple subsystems including process management, memory management, file system, device drivers, networking, and interrupt handling.

## Features

### Core Systems
- **Process Management**: Multi-tasking with priority scheduling
- **Memory Management**: Dynamic heap allocation and memory tracking
- **File System**: Inode-based file system with permissions
- **Device Drivers**: Keyboard, serial, disk, and network interfaces
- **Interrupt Handling**: Complete IDT setup with IRQ management
- **Terminal System**: VGA text mode with color support

### Advanced Features
- **Network Stack**: Basic networking with packet handling
- **Device Abstraction**: Unified device driver interface
- **Process Hierarchy**: Parent-child process relationships
- **System Monitoring**: Real-time CPU and memory usage tracking
- **Error Handling**: Exception handling and fault recovery

## Building

### Requirements
- GCC (32-bit support)
- NASM assembler
- Make
- QEMU (for testing)

### Build Commands
```bash
make all          # Build complete OS image
make clean        # Clean build files
make run          # Run in QEMU
make debug        # Run with debugger
```

## Architecture

### Memory Layout
- 0x0000-0x7C00: Bootloader
- 0x7C00-0x7DFF: Boot sector
- 0x1000-0x8FFF: Kernel code
- 0x90000-0x9FFFF: Stack
- 0xA0000-0x1FFFFF: Heap (1MB)

### Process Structure
```c
typedef struct {
    uint32_t id;
    char name[32];
    registers_t registers;
    uint32_t priority;
    uint32_t state;
    uint32_t stack_base;
    uint32_t stack_size;
    uint32_t heap_base;
    uint32_t heap_size;
    uint32_t parent_id;
    uint32_t children[16];
    uint32_t child_count;
} process_t;
```

### File System
- Inode-based design
- Support for 256 files
- Permission system
- Block-based storage
- Timestamp tracking

### Device Drivers
- **Keyboard**: PS/2 keyboard with scan code conversion
- **Serial**: UART communication
- **Disk**: ATA/IDE disk access
- **Network**: Basic packet handling

## Usage

### Running the OS
```bash
make run
```

### Debug Mode
```bash
make debug
```

### System Information
The kernel displays system information every 5 seconds:
- Uptime
- CPU usage
- Memory usage
- Process count
- File count
- Device count
- Network interface count
- Heap usage

## Development

### Adding New Features
1. **Device Drivers**: Implement in `drivers.c`
2. **System Calls**: Add to kernel.c
3. **Interrupt Handlers**: Modify `interrupts.c`
4. **File System**: Extend file operations in kernel.c

### Debugging
- Use QEMU debug mode: `make debug`
- Connect with GDB: `gdb -x gdb-script`
- Monitor serial output for debugging

## Technical Details

### Interrupt Vector Table
- 32 exception handlers (0-31)
- 16 IRQ handlers (32-47)
- PIC remapping for proper IRQ handling

### Memory Management
- Simple heap allocator
- Memory usage tracking
- Process memory isolation
- Stack and heap per process

### Process Scheduling
- Round-robin scheduling
- Priority-based selection
- Process state management
- Context switching preparation

## License

This project is open source and available under the MIT License.

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Test thoroughly
5. Submit a pull request

## Future Enhancements

- Virtual memory management
- Multi-threading support
- Advanced file systems (ext2, FAT)
- TCP/IP stack
- GUI support
- Sound drivers
- USB support
- Real-time scheduling 