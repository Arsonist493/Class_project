section .multiboot_header
align 8
header_start:
    dd 0xe85250d6                ; Multiboot2 sihirli sayısı
    dd 0                         ; Mimari: 0 (x86 korumalı mod)
    dd header_end - header_start ; Başlık uzunluğu
    dd 0x100000000 - (0xe85250d6 + 0 + (header_end - header_start)) ; Checksum

    ; Bitiş etiketi
    dw 0
    dw 0
    dd 8
header_end:

global start
extern kernel_main

section .text
bits 32
start:
    mov esp, stack_top

    ; 1. Sayfa tablolarını (Paging) kur (İlk 2 MB belleği birebir eşle)
    mov eax, page_table_l3
    or eax, 0b11                 ; Present + Writable
    mov [page_table_l4], eax

    mov eax, page_table_l2
    or eax, 0b11
    mov [page_table_l3], eax

    mov eax, 0b10000011          ; Present + Writable + Huge Page (2 MB)
    mov [page_table_l2], eax

    ; 2. PAE (Physical Address Extension) özelliğini aç
    mov eax, cr4
    or eax, 1 << 5
    mov cr4, eax

    ; 3. PML4 tablo adresini CR3 register'ına yükle
    mov eax, page_table_l4
    mov cr3, eax

    ; 4. EFER MSR üzerinden 64-bit Long Mode'u aktif et
    mov ecx, 0xC0000080
    rdmsr
    or eax, 1 << 8
    wrmsr

    ; 5. Paging'i aktif et (CR0)
    mov eax, cr0
    or eax, 1 << 31
    mov cr0, eax

    ; 6. 64-bit GDT yükle ve 64-bit koda atla
    lgdt [gdt64.pointer]
    jmp gdt64.code:long_mode_start

bits 64
long_mode_start:
    ; Segment register'larını sıfırla
    mov ax, 0
    mov ss, ax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; C dilindeki çekirdeğe geçiş yap
    call kernel_main

.halt:
    cli
    hlt
    jmp .halt

section .bss
align 4096
page_table_l4:
    resb 4096
page_table_l3:
    resb 4096
page_table_l2:
    resb 4096
stack_bottom:
    resb 16384                   ; 16 KB Stack alanı
stack_top:

section .rodata
gdt64:
    dq 0                         ; Null descriptor
.code: equ $ - gdt64
    dq (1 << 43) | (1 << 44) | (1 << 47) | (1 << 53) ; 64-bit Code Segment
.pointer:
    dw $ - gdt64 - 1
    dq gdt64