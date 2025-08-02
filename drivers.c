#include <stdint.h>
#include <stdbool.h>

#define KEYBOARD_DATA_PORT 0x60
#define KEYBOARD_STATUS_PORT 0x64
#define SERIAL_COM1 0x3F8
#define DISK_DATA_PORT 0x1F0
#define DISK_STATUS_PORT 0x1F7

static bool keyboard_shift = false;
static bool keyboard_ctrl = false;
static bool keyboard_alt = false;

void keyboard_init() {
    outb(KEYBOARD_STATUS_PORT, 0xAE);
    outb(KEYBOARD_STATUS_PORT, 0x20);
    uint8_t status = inb(KEYBOARD_STATUS_PORT);
    status |= 2;
    status &= ~0x20;
    outb(KEYBOARD_STATUS_PORT, 0x60);
    outb(KEYBOARD_DATA_PORT, status);
}

uint8_t keyboard_read() {
    if (inb(KEYBOARD_STATUS_PORT) & 1) {
        return inb(KEYBOARD_DATA_PORT);
    }
    return 0;
}

char keyboard_scan_to_ascii(uint8_t scan_code) {
    static bool extended = false;
    
    if (scan_code == 0xE0) {
        extended = true;
        return 0;
    }
    
    if (scan_code == 0xE1) {
        return 0;
    }
    
    if (scan_code & 0x80) {
        scan_code &= 0x7F;
        switch (scan_code) {
            case 0x2A: keyboard_shift = false; break;
            case 0x36: keyboard_shift = false; break;
            case 0x1D: keyboard_ctrl = false; break;
            case 0x38: keyboard_alt = false; break;
        }
        return 0;
    }
    
    switch (scan_code) {
        case 0x2A: keyboard_shift = true; return 0;
        case 0x36: keyboard_shift = true; return 0;
        case 0x1D: keyboard_ctrl = true; return 0;
        case 0x38: keyboard_alt = true; return 0;
        case 0x1C: return '\n';
        case 0x0E: return '\b';
        case 0x39: return ' ';
        case 0x0B: return keyboard_shift ? '0' : '0';
        case 0x02: return keyboard_shift ? '!' : '1';
        case 0x03: return keyboard_shift ? '@' : '2';
        case 0x04: return keyboard_shift ? '#' : '3';
        case 0x05: return keyboard_shift ? '$' : '4';
        case 0x06: return keyboard_shift ? '%' : '5';
        case 0x07: return keyboard_shift ? '^' : '6';
        case 0x08: return keyboard_shift ? '&' : '7';
        case 0x09: return keyboard_shift ? '*' : '8';
        case 0x0A: return keyboard_shift ? '(' : '9';
        case 0x0C: return keyboard_shift ? '-' : '-';
        case 0x0D: return keyboard_shift ? '=' : '=';
        case 0x10: return keyboard_shift ? 'Q' : 'q';
        case 0x11: return keyboard_shift ? 'W' : 'w';
        case 0x12: return keyboard_shift ? 'E' : 'e';
        case 0x13: return keyboard_shift ? 'R' : 'r';
        case 0x14: return keyboard_shift ? 'T' : 't';
        case 0x15: return keyboard_shift ? 'Y' : 'y';
        case 0x16: return keyboard_shift ? 'U' : 'u';
        case 0x17: return keyboard_shift ? 'I' : 'i';
        case 0x18: return keyboard_shift ? 'O' : 'o';
        case 0x19: return keyboard_shift ? 'P' : 'p';
        case 0x1A: return keyboard_shift ? '[' : '[';
        case 0x1B: return keyboard_shift ? ']' : ']';
        case 0x1E: return keyboard_shift ? 'A' : 'a';
        case 0x1F: return keyboard_shift ? 'S' : 's';
        case 0x20: return keyboard_shift ? 'D' : 'd';
        case 0x21: return keyboard_shift ? 'F' : 'f';
        case 0x22: return keyboard_shift ? 'G' : 'g';
        case 0x23: return keyboard_shift ? 'H' : 'h';
        case 0x24: return keyboard_shift ? 'J' : 'j';
        case 0x25: return keyboard_shift ? 'K' : 'k';
        case 0x26: return keyboard_shift ? 'L' : 'l';
        case 0x27: return keyboard_shift ? ';' : ';';
        case 0x28: return keyboard_shift ? '"' : '\'';
        case 0x29: return keyboard_shift ? '~' : '`';
        case 0x2B: return keyboard_shift ? '\\' : '\\';
        case 0x2C: return keyboard_shift ? 'Z' : 'z';
        case 0x2D: return keyboard_shift ? 'X' : 'x';
        case 0x2E: return keyboard_shift ? 'C' : 'c';
        case 0x2F: return keyboard_shift ? 'V' : 'v';
        case 0x30: return keyboard_shift ? 'B' : 'b';
        case 0x31: return keyboard_shift ? 'N' : 'n';
        case 0x32: return keyboard_shift ? 'M' : 'm';
        case 0x33: return keyboard_shift ? '<' : ',';
        case 0x34: return keyboard_shift ? '>' : '.';
        case 0x35: return keyboard_shift ? '?' : '/';
        default: return 0;
    }
}

void serial_init() {
    outb(SERIAL_COM1 + 1, 0x00);
    outb(SERIAL_COM1 + 3, 0x80);
    outb(SERIAL_COM1 + 0, 0x03);
    outb(SERIAL_COM1 + 1, 0x00);
    outb(SERIAL_COM1 + 3, 0x03);
    outb(SERIAL_COM1 + 2, 0xC7);
    outb(SERIAL_COM1 + 4, 0x0B);
}

bool serial_received() {
    return inb(SERIAL_COM1 + 5) & 1;
}

char serial_read() {
    while (!serial_received());
    return inb(SERIAL_COM1);
}

bool serial_transmit_empty() {
    return inb(SERIAL_COM1 + 5) & 0x20;
}

void serial_write(char c) {
    while (!serial_transmit_empty());
    outb(SERIAL_COM1, c);
}

void serial_write_string(const char* str) {
    for (int i = 0; str[i] != '\0'; i++) {
        serial_write(str[i]);
    }
}

void disk_init() {
    outb(DISK_STATUS_PORT, 0);
    outb(DISK_STATUS_PORT, 0xE0);
    outb(DISK_STATUS_PORT, 0);
}

bool disk_ready() {
    return (inb(DISK_STATUS_PORT) & 0x40) != 0;
}

void disk_read_sector(uint32_t lba, uint8_t* buffer) {
    while (!disk_ready());
    
    outb(DISK_STATUS_PORT, 0xE0 | ((lba >> 24) & 0x0F));
    outb(DISK_STATUS_PORT, 1);
    outb(DISK_STATUS_PORT, lba & 0xFF);
    outb(DISK_STATUS_PORT, (lba >> 8) & 0xFF);
    outb(DISK_STATUS_PORT, (lba >> 16) & 0xFF);
    outb(DISK_STATUS_PORT, 0x20);
    
    while (!disk_ready());
    
    for (int i = 0; i < 256; i++) {
        uint16_t data = inw(DISK_DATA_PORT);
        buffer[i * 2] = data & 0xFF;
        buffer[i * 2 + 1] = (data >> 8) & 0xFF;
    }
}

void disk_write_sector(uint32_t lba, const uint8_t* buffer) {
    while (!disk_ready());
    
    outb(DISK_STATUS_PORT, 0xE0 | ((lba >> 24) & 0x0F));
    outb(DISK_STATUS_PORT, 1);
    outb(DISK_STATUS_PORT, lba & 0xFF);
    outb(DISK_STATUS_PORT, (lba >> 8) & 0xFF);
    outb(DISK_STATUS_PORT, (lba >> 16) & 0xFF);
    outb(DISK_STATUS_PORT, 0x30);
    
    while (!disk_ready());
    
    for (int i = 0; i < 256; i++) {
        uint16_t data = buffer[i * 2] | (buffer[i * 2 + 1] << 8);
        outw(DISK_DATA_PORT, data);
    }
}

static uint8_t network_buffer[1500];
static uint32_t network_buffer_size = 0;

void network_init() {
    network_buffer_size = 0;
}

void network_send_packet(const uint8_t* data, uint32_t size) {
    if (size > 1500) return;
    
    serial_write_string("NET: Sending packet\n");
    for (uint32_t i = 0; i < size; i++) {
        serial_write(data[i]);
    }
}

void network_receive_packet(uint8_t* buffer, uint32_t* size) {
    if (network_buffer_size > 0) {
        memcpy(buffer, network_buffer, network_buffer_size);
        *size = network_buffer_size;
        network_buffer_size = 0;
    } else {
        *size = 0;
    }
}

void network_process_interrupt() {
    if (serial_received()) {
        char c = serial_read();
        if (network_buffer_size < 1500) {
            network_buffer[network_buffer_size++] = c;
        }
    }
}

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void outw(uint16_t port, uint16_t value) {
    __asm__ volatile ("outw %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint16_t inw(uint16_t port) {
    uint16_t ret;
    __asm__ volatile ("inw %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
} 