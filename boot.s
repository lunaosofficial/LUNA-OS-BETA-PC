.set ALIGN,    1<<0
.set MEMINFO,  1<<1
.set VIDMODE,  1<<2
.set FLAGS,    ALIGN | MEMINFO | VIDMODE
.set MAGIC,    0x1BADB002
.set CHECKSUM, -(MAGIC + FLAGS)

.section .multiboot
.align 4
.long MAGIC
.long FLAGS
.long CHECKSUM
.long 0, 0, 0, 0, 0
.long 0       /* 0 = Modalita' Grafica Lineare (Pixel) */
.long 800     /* Larghezza 800 pixel */
.long 600     /* Altezza 600 pixel */
.long 32      /* 32 bit True Color (16 milioni di colori) */

.section .bss
.align 16
stack_bottom:
.skip 32768
stack_top:

.section .text
.global _start
.type _start, @function
_start:
    mov $stack_top, %esp
    push %ebx
    push %eax
    call kernel_main
    cli
1:  hlt
    jmp 1b
