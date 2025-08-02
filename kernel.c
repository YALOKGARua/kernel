#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>

#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define MAX_PROCESSES 64
#define MAX_FILES 256
#define HEAP_SIZE 1024 * 1024
#define PAGE_SIZE 4096

typedef struct {
    uint32_t eax, ebx, ecx, edx, esi, edi, ebp, esp;
    uint32_t eip, eflags;
    uint32_t cs, ds, es, fs, gs, ss;
} registers_t;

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

typedef struct {
    uint32_t inode;
    char name[64];
    uint32_t size;
    uint32_t type;
    uint32_t permissions;
    uint32_t owner;
    uint32_t group;
    uint64_t created;
    uint64_t modified;
    uint64_t accessed;
    uint32_t blocks[256];
    uint32_t block_count;
} file_t;

typedef struct {
    uint32_t id;
    char name[32];
    uint32_t type;
    uint32_t base_addr;
    uint32_t size;
    uint32_t irq;
    bool enabled;
    void (*init)(void);
    void (*read)(uint32_t addr, void* buffer, uint32_t size);
    void (*write)(uint32_t addr, const void* buffer, uint32_t size);
    void (*interrupt_handler)(void);
} device_t;

typedef struct {
    uint32_t id;
    char name[32];
    uint32_t type;
    uint32_t flags;
    uint32_t mtu;
    uint32_t speed;
    uint32_t mac_addr[6];
    uint32_t ip_addr;
    uint32_t netmask;
    uint32_t gateway;
    uint32_t dns[4];
    bool up;
    void (*send)(const void* data, uint32_t size);
    void (*receive)(void* buffer, uint32_t size);
} network_interface_t;

typedef struct {
    uint32_t id;
    char name[32];
    uint32_t type;
    uint32_t size;
    uint32_t used;
    uint32_t free;
    uint32_t block_size;
    uint32_t inode_count;
    uint32_t free_inodes;
    uint32_t mount_point;
    void (*read_block)(uint32_t block, void* buffer);
    void (*write_block)(uint32_t block, const void* buffer);
    void (*format)(void);
} filesystem_t;

typedef struct {
    uint32_t id;
    char name[32];
    uint32_t type;
    uint32_t size;
    uint32_t used;
    uint32_t free;
    uint32_t block_size;
    uint32_t inode_count;
    uint32_t free_inodes;
    uint32_t mount_point;
    void (*read_block)(uint32_t block, void* buffer);
    void (*write_block)(uint32_t block, const void* buffer);
    void (*format)(void);
} memory_manager_t;

static uint16_t* const VGA_MEMORY = (uint16_t*)0xB8000;
static uint8_t terminal_color = 0x0F;
static uint16_t* terminal_buffer = VGA_MEMORY;
static size_t terminal_row = 0;
static size_t terminal_column = 0;

static process_t processes[MAX_PROCESSES];
static uint32_t process_count = 0;
static uint32_t current_process = 0;

static file_t files[MAX_FILES];
static uint32_t file_count = 0;

static device_t devices[32];
static uint32_t device_count = 0;

static network_interface_t network_interfaces[8];
static uint32_t network_count = 0;

static filesystem_t filesystems[8];
static uint32_t filesystem_count = 0;

static memory_manager_t memory_manager;
static uint8_t heap[HEAP_SIZE];
static uint32_t heap_used = 0;

static uint32_t system_uptime = 0;
static uint32_t cpu_usage = 0;
static uint32_t memory_usage = 0;

void terminal_initialize() {
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            const size_t index = y * VGA_WIDTH + x;
            terminal_buffer[index] = (uint16_t)' ' | (uint16_t)terminal_color << 8;
        }
    }
}

void terminal_putchar(char c) {
    if (c == '\n') {
        terminal_column = 0;
        if (++terminal_row == VGA_HEIGHT) {
            terminal_row = 0;
        }
        return;
    }
    
    const size_t index = terminal_row * VGA_WIDTH + terminal_column;
    terminal_buffer[index] = (uint16_t)c | (uint16_t)terminal_color << 8;
    
    if (++terminal_column == VGA_WIDTH) {
        terminal_column = 0;
        if (++terminal_row == VGA_HEIGHT) {
            terminal_row = 0;
        }
    }
}

void terminal_write(const char* str) {
    for (size_t i = 0; str[i] != '\0'; i++) {
        terminal_putchar(str[i]);
    }
}

void terminal_clear() {
    terminal_row = 0;
    terminal_column = 0;
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            const size_t index = y * VGA_WIDTH + x;
            terminal_buffer[index] = (uint16_t)' ' | (uint16_t)terminal_color << 8;
        }
    }
}

void terminal_set_color(uint8_t color) {
    terminal_color = color;
}

void memory_initialize() {
    memory_manager.id = 1;
    strcpy(memory_manager.name, "System Memory Manager");
    memory_manager.type = 1;
    memory_manager.size = HEAP_SIZE;
    memory_manager.used = 0;
    memory_manager.free = HEAP_SIZE;
    memory_manager.block_size = PAGE_SIZE;
    memory_manager.inode_count = HEAP_SIZE / PAGE_SIZE;
    memory_manager.free_inodes = HEAP_SIZE / PAGE_SIZE;
    memory_manager.mount_point = 0;
}

void* memory_allocate(uint32_t size) {
    if (heap_used + size > HEAP_SIZE) {
        return NULL;
    }
    
    void* ptr = &heap[heap_used];
    heap_used += size;
    memory_manager.used += size;
    memory_manager.free -= size;
    
    return ptr;
}

void memory_free(void* ptr) {
    if (ptr >= heap && ptr < heap + HEAP_SIZE) {
        uint32_t offset = (uint8_t*)ptr - heap;
        if (offset < heap_used) {
            heap_used = offset;
            memory_manager.used = heap_used;
            memory_manager.free = HEAP_SIZE - heap_used;
        }
    }
}

void process_initialize() {
    process_count = 0;
    current_process = 0;
    
    for (uint32_t i = 0; i < MAX_PROCESSES; i++) {
        processes[i].id = 0;
        processes[i].state = 0;
        processes[i].priority = 0;
        processes[i].child_count = 0;
    }
}

uint32_t process_create(const char* name, uint32_t priority) {
    if (process_count >= MAX_PROCESSES) {
        return 0;
    }
    
    process_t* process = &processes[process_count];
    process->id = process_count + 1;
    strcpy(process->name, name);
    process->priority = priority;
    process->state = 1;
    process->stack_base = (uint32_t)memory_allocate(8192);
    process->stack_size = 8192;
    process->heap_base = (uint32_t)memory_allocate(4096);
    process->heap_size = 4096;
    process->parent_id = current_process;
    process->child_count = 0;
    
    if (current_process > 0) {
        process_t* parent = &processes[current_process - 1];
        if (parent->child_count < 16) {
            parent->children[parent->child_count++] = process->id;
        }
    }
    
    process_count++;
    return process->id;
}

void process_schedule() {
    if (process_count == 0) {
        return;
    }
    
    uint32_t next_process = (current_process + 1) % process_count;
    if (processes[next_process].state == 1) {
        current_process = next_process;
    }
}

void process_kill(uint32_t process_id) {
    for (uint32_t i = 0; i < process_count; i++) {
        if (processes[i].id == process_id) {
            processes[i].state = 0;
            memory_free((void*)processes[i].stack_base);
            memory_free((void*)processes[i].heap_base);
            break;
        }
    }
}

void filesystem_initialize() {
    filesystem_count = 0;
    file_count = 0;
    
    for (uint32_t i = 0; i < MAX_FILES; i++) {
        files[i].inode = 0;
        files[i].size = 0;
        files[i].type = 0;
        files[i].permissions = 0;
        files[i].owner = 0;
        files[i].group = 0;
        files[i].created = 0;
        files[i].modified = 0;
        files[i].accessed = 0;
        files[i].block_count = 0;
    }
}

uint32_t file_create(const char* name, uint32_t type, uint32_t permissions) {
    if (file_count >= MAX_FILES) {
        return 0;
    }
    
    file_t* file = &files[file_count];
    file->inode = file_count + 1;
    strcpy(file->name, name);
    file->size = 0;
    file->type = type;
    file->permissions = permissions;
    file->owner = current_process;
    file->group = 1;
    file->created = system_uptime;
    file->modified = system_uptime;
    file->accessed = system_uptime;
    file->block_count = 0;
    
    file_count++;
    return file->inode;
}

void file_write(uint32_t inode, const void* data, uint32_t size) {
    for (uint32_t i = 0; i < file_count; i++) {
        if (files[i].inode == inode) {
            if (files[i].block_count < 256) {
                files[i].blocks[files[i].block_count++] = (uint32_t)memory_allocate(size);
                memcpy((void*)files[i].blocks[files[i].block_count - 1], data, size);
                files[i].size += size;
                files[i].modified = system_uptime;
            }
            break;
        }
    }
}

void* file_read(uint32_t inode) {
    for (uint32_t i = 0; i < file_count; i++) {
        if (files[i].inode == inode) {
            if (files[i].block_count > 0) {
                return (void*)files[i].blocks[0];
            }
        }
    }
    return NULL;
}

void device_initialize() {
    device_count = 0;
    
    for (uint32_t i = 0; i < 32; i++) {
        devices[i].id = 0;
        devices[i].enabled = false;
        devices[i].init = NULL;
        devices[i].read = NULL;
        devices[i].write = NULL;
        devices[i].interrupt_handler = NULL;
    }
}

uint32_t device_register(const char* name, uint32_t type, uint32_t base_addr, uint32_t size, uint32_t irq) {
    if (device_count >= 32) {
        return 0;
    }
    
    device_t* device = &devices[device_count];
    device->id = device_count + 1;
    strcpy(device->name, name);
    device->type = type;
    device->base_addr = base_addr;
    device->size = size;
    device->irq = irq;
    device->enabled = false;
    device->init = NULL;
    device->read = NULL;
    device->write = NULL;
    device->interrupt_handler = NULL;
    
    device_count++;
    return device->id;
}

void device_enable(uint32_t device_id) {
    for (uint32_t i = 0; i < device_count; i++) {
        if (devices[i].id == device_id) {
            devices[i].enabled = true;
            if (devices[i].init) {
                devices[i].init();
            }
            break;
        }
    }
}

void network_initialize() {
    network_count = 0;
    
    for (uint32_t i = 0; i < 8; i++) {
        network_interfaces[i].id = 0;
        network_interfaces[i].up = false;
        network_interfaces[i].send = NULL;
        network_interfaces[i].receive = NULL;
    }
}

uint32_t network_register(const char* name, uint32_t type, uint32_t mtu, uint32_t speed) {
    if (network_count >= 8) {
        return 0;
    }
    
    network_interface_t* interface = &network_interfaces[network_count];
    interface->id = network_count + 1;
    strcpy(interface->name, name);
    interface->type = type;
    interface->flags = 0;
    interface->mtu = mtu;
    interface->speed = speed;
    interface->mac_addr[0] = 0x00;
    interface->mac_addr[1] = 0x11;
    interface->mac_addr[2] = 0x22;
    interface->mac_addr[3] = 0x33;
    interface->mac_addr[4] = 0x44;
    interface->mac_addr[5] = 0x55;
    interface->ip_addr = 0;
    interface->netmask = 0;
    interface->gateway = 0;
    interface->dns[0] = 0;
    interface->dns[1] = 0;
    interface->dns[2] = 0;
    interface->dns[3] = 0;
    interface->up = false;
    interface->send = NULL;
    interface->receive = NULL;
    
    network_count++;
    return interface->id;
}

void network_configure(uint32_t interface_id, uint32_t ip_addr, uint32_t netmask, uint32_t gateway) {
    for (uint32_t i = 0; i < network_count; i++) {
        if (network_interfaces[i].id == interface_id) {
            network_interfaces[i].ip_addr = ip_addr;
            network_interfaces[i].netmask = netmask;
            network_interfaces[i].gateway = gateway;
            network_interfaces[i].up = true;
            break;
        }
    }
}

void system_timer() {
    system_uptime++;
    
    if (system_uptime % 100 == 0) {
        process_schedule();
    }
    
    if (system_uptime % 1000 == 0) {
        cpu_usage = (cpu_usage + 1) % 100;
        memory_usage = (memory_usage + 1) % 100;
    }
}

void system_info() {
    char buffer[256];
    
    terminal_clear();
    terminal_write("=== System Information ===\n");
    
    sprintf(buffer, "Uptime: %u seconds\n", system_uptime);
    terminal_write(buffer);
    
    sprintf(buffer, "CPU Usage: %u%%\n", cpu_usage);
    terminal_write(buffer);
    
    sprintf(buffer, "Memory Usage: %u%%\n", memory_usage);
    terminal_write(buffer);
    
    sprintf(buffer, "Processes: %u/%u\n", process_count, MAX_PROCESSES);
    terminal_write(buffer);
    
    sprintf(buffer, "Files: %u/%u\n", file_count, MAX_FILES);
    terminal_write(buffer);
    
    sprintf(buffer, "Devices: %u/32\n", device_count);
    terminal_write(buffer);
    
    sprintf(buffer, "Network Interfaces: %u/8\n", network_count);
    terminal_write(buffer);
    
    sprintf(buffer, "Heap Used: %u/%u bytes\n", heap_used, HEAP_SIZE);
    terminal_write(buffer);
}

void kernel_main() {
    terminal_initialize();
    terminal_write("Initializing Advanced Kernel...\n");
    
    memory_initialize();
    terminal_write("Memory Manager initialized\n");
    
    process_initialize();
    terminal_write("Process Manager initialized\n");
    
    filesystem_initialize();
    terminal_write("File System initialized\n");
    
    device_initialize();
    terminal_write("Device Manager initialized\n");
    
    network_initialize();
    terminal_write("Network Manager initialized\n");
    
    uint32_t init_process = process_create("init", 1);
    uint32_t shell_process = process_create("shell", 2);
    uint32_t network_process = process_create("network", 3);
    
    device_register("serial", 1, 0x3F8, 8, 4);
    device_register("keyboard", 2, 0x60, 1, 1);
    device_register("mouse", 3, 0x60, 1, 12);
    device_register("disk", 4, 0x1F0, 8, 14);
    
    network_register("eth0", 1, 1500, 100000000);
    network_configure(1, 0xC0A80102, 0xFFFFFF00, 0xC0A80101);
    
    file_create("/etc/passwd", 1, 0644);
    file_create("/etc/hosts", 1, 0644);
    file_create("/var/log/system.log", 1, 0644);
    
    terminal_write("Kernel initialization complete!\n");
    terminal_write("Type 'info' for system information\n");
    
    while (true) {
        system_timer();
        
        if (system_uptime % 5000 == 0) {
            system_info();
        }
    }
} 