#include "layout.h"

.section .text.fe_fb_supply, "ax", %progbits

/* End in a taken branch. 1f is the next stream entry or the loop tail. */
.macro stream offset, next_offset, insns
    .if \insns == 16
        .rept 3
            add  w3, w1, w2
            fadd d2, d0, d1
            add  w4, w1, w2
            fadd d3, d0, d1
        .endr
        add w5, w1, w2
    .elseif \insns != 3
        .error "unsupported FB stream length"
    .endif
    add  w6, w1, w2
    fadd d4, d0, d1
    b 1f
    .rept (FB_SLOT_BYTES + \next_offset - \offset) / 4 - \insns
        nop
    .endr
1:
.endm

.macro kernel name, a, b, insns
    .balign 4096
    .global fe_fb_\name
    .type fe_fb_\name, %function
fe_fb_\name:
    mov w1, #1
    mov w2, #2
    fmov d0, #1.0
    fmov d1, #2.0
    .global fe_fb_\name\()_begin
fe_fb_\name\()_begin:
    b fe_fb_\name\()_loop
    .balign 64
    .rept \a / 4
        nop
    .endr
    .global fe_fb_\name\()_loop
fe_fb_\name\()_loop:
    .rept FB_PAIRS_PER_LAP
        stream \a, \b, \insns
        stream \b, \a, \insns
    .endr
    subs x0, x0, #1
    b.ne fe_fb_\name\()_loop
    .global fe_fb_\name\()_end
fe_fb_\name\()_end:
    ret
    .size fe_fb_\name, . - fe_fb_\name
.endm

#define EMIT(name, a, b, insns) kernel name, a, b, insns ;
FB_LAYOUTS(EMIT)

.section .note.GNU-stack, "", %progbits
