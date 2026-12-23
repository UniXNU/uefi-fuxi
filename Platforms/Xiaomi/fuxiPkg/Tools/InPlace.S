// SPDX-License-Identifier: BSD-2-Clause-Patent
// Linux arm64 Image containing the fuxi firmware volume in place.
.text
.global _Head
_Head:
  adr x1, _Payload
  b _Start
  .quad 0, IMAGE_BYTES, 0xa, 0, 0, 0
  .ascii "ARM\x64"
  .long 0
_Start:
  ldr x5, =FD_BASE
  cmp x1, x5
  b.ne _Reject
  cbz x0, _Reject
  tst x0, #7
  b.ne _Reject
  ldr w2, [x0]
  rev w2, w2
  ldr w3, =0xd00dfeed
  cmp w2, w3
  b.ne _Reject
  ldr w2, [x0,#4]
  rev w2, w2
  cmp w2, #40
  b.lo _Reject
  cmp w2, #0x200, lsl #12
  b.hi _Reject
  adds x2, x0, x2
  b.cs _Reject
  adr x3, _Head
  cmp x2, x3
  b.ls _Check
  ldr x4, =IMAGE_BYTES
  add x3, x3, x4
  cmp x0, x3
  b.lo _Reject
_Check:
  mov x7, x1
  ldr x8, =FD_SIZE
  add x8, x8, x1
  ldr w9, =0x811c9dc5
  ldr w10, =0x01000193
1:ldrb w11,[x7],#1
  eor w9,w9,w11
  mul w9,w9,w10
  cmp x7,x8
  b.lo 1b
  ldr w11, =FD_CHECKSUM
  cmp w9,w11
  b.ne _Reject
  // Record optional embedded UNXNFAT1 payload right after SILICIUM_UEFI.fd
  // into the 24-byte mailbox at 0xA70FF000 for UniXNURamDiskDxe.
  ldr x12, =0xA70FF000
  mov x13, xzr
  str x13, [x12]
  str x13, [x12, #8]
  str x13, [x12, #16]
  mov x14, x8
  ldr x15, [x14]
  ldr x16, =0x315441464E584E55
  cmp x15, x16
  b.ne _NoEmbeddedRd
  ldr w17, [x14, #20]
  cbz w17, _NoEmbeddedRd
  cmp w17, #1024
  b.hi _NoEmbeddedRd
  sub w17, w17, #1
  add x15, x14, #24
  add x15, x15, x17, lsl #3
  ldr w16, [x15]
  ldr w17, [x15, #4]
  add x16, x16, x17
  add x16, x16, #4095
  bic x16, x16, #4095
  ldr x15, =0x314B44524E584E55
  str x15, [x12]
  str x14, [x12, #8]
  str x16, [x12, #16]
_NoEmbeddedRd:
  dc cvac, x12
  dsb sy
  // Publish the FD bytes before entering the FV reset vector.
  dsb sy
  mrs x9,ctr_el0
  ubfx x9,x9,#16,#4
  mov x10,#4
  lsl x9,x10,x9
  sub x10,x9,#1
  bic x7,x5,x10
2:dc cvac,x7
  add x7,x7,x9
  cmp x7,x8
  b.lo 2b
  dsb sy
  ic iallu
  dsb sy
  isb
  br x5
_Reject:
  ldr w0,=0x84000009
  smc #0
3:wfe
  b 3b
.ltorg
.org 4096
_Payload:
