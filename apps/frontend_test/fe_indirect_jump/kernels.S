#include "jump.h"

.section .text.fe_indirect_jump, "ax", %progbits
.balign 4096
.global fe_ij_run
.type fe_ij_run, %function
/* x0 = jump count (> 0), x1 = JUMP_PERIOD one-byte target indices. */
fe_ij_run:
    adr x4, fe_ij_targets
    mov w3, wzr
    mov w5, #JUMP_SEED
.global fe_ij_begin
fe_ij_begin:
    b .Ldispatch
    .balign 32
.Ldispatch:
    ldrb w6, [x1, x3]
    add w3, w3, #1
    and w3, w3, #(JUMP_PERIOD - 1)
    add x9, x4, x6, lsl #4
.global fe_ij_branch
fe_ij_branch:
    br x9
.Lnext:
    subs x0, x0, #1
.global fe_ij_loop_branch
fe_ij_loop_branch:
    b.ne .Ldispatch
.global fe_ij_end
fe_ij_end:
    mov w0, w5
    ret

/* Four 16-byte slots in one 64-byte cache line. The immediate records
 * the target actually executed in the returned, order-sensitive digest. */
.balign 64
.global fe_ij_targets
fe_ij_targets:
.irp tag, 1, 2, 3, 4
    add w5, w5, w5, lsl #5
    add w5, w5, #\tag
    b .Lnext
    nop
.endr
.size fe_ij_run, . - fe_ij_run
.section .note.GNU-stack, "", %progbits
