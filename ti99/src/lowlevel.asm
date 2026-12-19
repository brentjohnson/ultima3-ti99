# Low level helpers (resident in RAM).

  def kb_read_col, kb_init
  def vdp_setw, vdp_setr, vdp_write, vdp_fill, vdp_read, vdp_wreg
  def memcpy, memset, glyph_blit, map_names, xlat

# void glyph_blit(u16 a, const u8 *g, u16 sh, u16 mask)
# Merges an 8-row glyph (g, one byte a row) shifted right by sh (0-7) into
# the bitmap pattern bytes at VDP address a: the bits in mask's high byte
# are replaced in the cell at a; if mask's low byte is not 0, those bits
# are replaced in the next cell (a + 8) too.
glyph_blit:
  mov  r3, r0                # shift count (SRL r5,0 takes it from r0)
  li   r6, gbuf
  li   r8, >8800
# read the cell(s)
  swpb r1
  movb r1, @>8C02
  swpb r1
  movb r1, @>8C02
  li   r7, 8
  mov  r4, r5
  andi r5, >00FF
  jeq  gb_r1
  li   r7, 16                # two cells: 16 bytes in a row
gb_r1:
  movb *r8, *r6+
  dec  r7
  jne  gb_r1
# merge
  li   r6, gbuf
  mov  r4, r7
  swpb r7                    # low mask byte, in the high byte
  andi r7, >FF00             # 0 when there is no second cell
  li   r12, 8
gb_m:
  movb *r2+, r5
  andi r5, >FF00
  mov  r0, r0
  jeq  gb_m1
  srl  r5, 0
gb_m1:
  szcb r4, *r6
  socb r5, *r6
  mov  r7, r7
  jeq  gb_m2
  swpb r5
  szcb r7, @8(r6)
  socb r5, @8(r6)
gb_m2:
  inc  r6
  dec  r12
  jne  gb_m
# write back
  ori  r1, >4000
  swpb r1
  movb r1, @>8C02
  swpb r1
  movb r1, @>8C02
  li   r8, >8C00
  li   r6, gbuf
  li   r12, 8
  mov  r7, r7
  jeq  gb_w
  li   r12, 16
gb_w:
  movb *r6+, *r8
  dec  r12
  jne  gb_w
  b    *r11

gbuf:
  bss  16

# void map_names(u16 a, const u8 *slots, const u8 *names)
# Writes one row of 11 map tiles to the name table at VDP address a: two
# screen rows of 22 names, name = names[slot] (+1 for the right half,
# +32 for the lower half).
map_names:
  li   r8, >8C00
  ori  r1, >4000
  clr  r0                    # 0, then >2000 for the lower row
mn_row:
  swpb r1
  movb r1, @>8C02
  swpb r1
  movb r1, @>8C02
  mov  r2, r4
  li   r6, 11
  clr  r5
mn_t:
  movb *r4+, r5
  swpb r5
  a    r3, r5
  movb *r5, r7
  ab   r0, r7
  movb r7, *r8
  ai   r7, >0100
  movb r7, *r8
  clr  r5
  dec  r6
  jne  mn_t
  mov  r0, r0
  jne  mn_done
  li   r0, >2000
  ai   r1, 32
  jmp  mn_row
mn_done:
  b    *r11

# void xlat(u8 *dst, const u8 *src, const u8 *tab, u16 n)
# dst[i] = tab[src[i]] for n bytes (n > 0); dst may be src.
xlat:
xl_loop:
  movb *r2+, r6
  srl  r6, 8
  a    r3, r6
  movb *r6, *r1+
  dec  r4
  jne  xl_loop
  b    *r11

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
  li   r1, >8800
  mov  r3, r4
  andi r4, 7
  srl  r3, 3
  jeq  vr_rest
vr_loop8:
  movb *r1, *r2+
  movb *r1, *r2+
  movb *r1, *r2+
  movb *r1, *r2+
  movb *r1, *r2+
  movb *r1, *r2+
  movb *r1, *r2+
  movb *r1, *r2+
  dec  r3
  jne  vr_loop8
vr_rest:
  mov  r4, r4
  jeq  vr_done
vr_loop:
  movb *r1, *r2+
  dec  r4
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
