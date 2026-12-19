# Low level helpers (resident in RAM).

  def kb_read_col, kb_init
  def vdp_setw, vdp_setr, vdp_write, vdp_fill, vdp_read, vdp_wreg
  def memcpy, memset

# void *memcpy(void *d, const void *s, unsigned n) -- words when both are even
memcpy:
  mov  r1, r5
  mov  r3, r3
  jeq  mc_done
  mov  r1, r0
  soc  r2, r0
  andi r0, 1
  jne  mc_bytes
  mov  r3, r6
  srl  r6, 1
  jeq  mc_tail
mc_words:
  mov  *r2+, *r5+
  dec  r6
  jne  mc_words
mc_tail:
  andi r3, 1
  jeq  mc_done
  movb *r2, *r5
  jmp  mc_done
mc_bytes:
  movb *r2+, *r5+
  dec  r3
  jne  mc_bytes
mc_done:
  b    *r11

# void *memset(void *d, int c, unsigned n)
memset:
  mov  r1, r5
  mov  r3, r3
  jeq  ms_done
  andi r2, >FF
  mov  r2, r4
  swpb r4
  soc  r2, r4
  mov  r1, r0
  andi r0, 1
  jeq  ms_even
  movb r4, *r5+
  dec  r3
ms_even:
  mov  r3, r6
  srl  r6, 1
  jeq  ms_tail
ms_words:
  mov  r4, *r5+
  dec  r6
  jne  ms_words
ms_tail:
  andi r3, 1
  jeq  ms_done
  movb r4, *r5
ms_done:
  b    *r11

# u16 kb_read_col(u16 col) -- returns the 8 row lines (1 = pressed)
kb_read_col:
  li   r12, >0024
  swpb r1
  ldcr r1, 3
  src  r12, 7            # tiny settle delay (r12 rotated and restored below)
  src  r12, 9
  li   r12, >0006
  clr  r1
  stcr r1, 8
  inv  r1
  srl  r1, 8
  b    *r11

# keep alpha lock out of the way
kb_init:
  li   r12, >002A
  sbo  0
  b    *r11

# void vdp_setw(u16 addr)
vdp_setw:
  ori  r1, >4000
  swpb r1
  movb r1, @>8C02
  swpb r1
  movb r1, @>8C02
  b    *r11

# void vdp_setr(u16 addr)
vdp_setr:
  swpb r1
  movb r1, @>8C02
  swpb r1
  movb r1, @>8C02
  b    *r11

# void vdp_wreg(u8 reg, u8 val)  -- byte arguments arrive zero-extended
# in the low byte (the compiler is configured to promote them)
vdp_wreg:
  swpb r2
  movb r2, @>8C02
  swpb r1
  ori  r1, >8000
  movb r1, @>8C02
  b    *r11

# void vdp_write(u16 addr, const void *src, u16 len)
# (eight bytes a pass: the loop overhead was most of the time per byte)
vdp_write:
  ori  r1, >4000
  swpb r1
  movb r1, @>8C02
  swpb r1
  movb r1, @>8C02
  li   r1, >8C00
  mov  r3, r4
  andi r4, 7
  srl  r3, 3
  jeq  vw_rest
vw_loop8:
  movb *r2+, *r1
  movb *r2+, *r1
  movb *r2+, *r1
  movb *r2+, *r1
  movb *r2+, *r1
  movb *r2+, *r1
  movb *r2+, *r1
  movb *r2+, *r1
  dec  r3
  jne  vw_loop8
vw_rest:
  mov  r4, r4
  jeq  vw_done
vw_loop:
  movb *r2+, *r1
  dec  r4
  jne  vw_loop
vw_done:
  b    *r11

# void vdp_fill(u16 addr, u8 val, u16 len)
vdp_fill:
  swpb r2
  ori  r1, >4000
  swpb r1
  movb r1, @>8C02
  swpb r1
  movb r1, @>8C02
  li   r1, >8C00
  mov  r3, r4
  andi r4, 7
  srl  r3, 3
  jeq  vf_rest
vf_loop8:
  movb r2, *r1
  movb r2, *r1
  movb r2, *r1
  movb r2, *r1
  movb r2, *r1
  movb r2, *r1
  movb r2, *r1
  movb r2, *r1
  dec  r3
  jne  vf_loop8
vf_rest:
  mov  r4, r4
  jeq  vf_done
vf_loop:
  movb r2, *r1
  dec  r4
  jne  vf_loop
vf_done:
  b    *r11

# void vdp_read(u16 addr, void *dst, u16 len)
vdp_read:
  swpb r1
  movb r1, @>8C02
  swpb r1
  movb r1, @>8C02
  mov  r3, r3
  jeq  vr_done
  li   r1, >8800
vr_loop:
  movb *r1, *r2+
  dec  r3
  jne  vr_loop
vr_done:
  b    *r11

# TMS9901 timer, used only by the PROF build's poll-gap profiler.
  def tmr_init, tmr_read
tmr_init:
  clr  r12
  sbo  0                 # clock mode
  li   r1, >3FFF
  inct r12
  ldcr r1, 14            # bits 1-14: reload value
  dect r12
  sbz  0                 # back to interrupt mode, timer runs
  b    *r11

# u16 tmr_read(void) -- 14-bit down counter, 21.3us per count
tmr_read:
  clr  r12
  sbo  0
  stcr r1, 15
  sbz  0
  srl  r1, 1
  andi r1, >3FFF
  b    *r11
