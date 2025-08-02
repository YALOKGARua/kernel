[org 0x7c00]
[bits 16]

mov ax, 0x0000
mov ds, ax
mov es, ax
mov ss, ax
mov sp, 0x7c00

mov si, loading_msg
call print_string

mov ah, 0x02
mov al, 15
mov ch, 0
mov cl, 2
mov dh, 0
mov dl, 0x80
mov bx, 0x1000
int 0x13

jc disk_error

mov si, success_msg
call print_string

lgdt [gdt_descriptor]

cli
mov eax, cr0
or eax, 1
mov cr0, eax

jmp 0x08:protected_mode

[bits 32]
protected_mode:
mov ax, 0x10
mov ds, ax
mov es, ax
mov fs, ax
mov gs, ax
mov ss, ax

mov esp, 0x90000

mov eax, 0x1000
jmp eax

print_string:
lodsb
or al, al
jz done
mov ah, 0x0e
int 0x10
jmp print_string
done:
ret

disk_error:
mov si, error_msg
call print_string
jmp $

loading_msg db 'Loading Advanced Kernel...', 0x0d, 0x0a, 0
success_msg db 'Kernel loaded successfully!', 0x0d, 0x0a, 0
error_msg db 'Disk read error!', 0x0d, 0x0a, 0

gdt_start:
dd 0
dd 0

gdt_code:
dw 0xffff
dw 0x0000
db 0x00
db 10011010b
db 11001111b
db 0x00

gdt_data:
dw 0xffff
dw 0x0000
db 0x00
db 10010010b
db 11001111b
db 0x00

gdt_end:

gdt_descriptor:
dw gdt_end - gdt_start - 1
dd gdt_start

times 510-($-$$) db 0
dw 0xaa55 