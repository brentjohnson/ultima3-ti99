# Minimal DSRLNK for level 3 file I/O (resident).
#
# u16 dsr_call(u16 pab)  -- pab = VDP address of the PAB.
# Returns 0 on success, otherwise the error code (1..7) or 8 when no
# device answered.  The PAB name must be "DSKn.FILE" style.

  def dsr_call

dsr_call:
  mov  r11, @dsr_ret
  mov  r13, @dsr_s13
  mov  r14, @dsr_s14
  mov  r15, @dsr_s15
  mov  r1, @dsr_pab
# name length byte is at pab+9; name follows
  mov  r1, r2
  ai   r2, 9
  mov  r2, @>8356          # pointer to name length
  swpb r2
  movb r2, @>8C02
  swpb r2
  movb r2, @>8C02
  nop
  movb @>8800, r3          # name length
  srl  r3, 8
# copy the device name (up to '.') to dsr_name
  li   r4, dsr_name
  clr  r5                  # device name length
  clr  r6                  # movb only sets the high byte: keep the low one 0
dsr_n1:
  movb @>8800, r6
  ci   r6, >2E00           # '.'
  jeq  dsr_n2
  ci   r5, 7               # device names are at most 7 characters
  jeq  dsr_n2
  movb r6, *r4+
  inc  r5
  dec  r3
  jne  dsr_n1
dsr_n2:
  mov  r5, @>8354
  mov  r5, @dsr_nlen
  mov  @>8356, r0
  a    r5, r0
  inc  r0
  mov  r0, @>8356          # points at the '.' (after the device name)
  li   r12, >1000
dsr_cru:
  sbo  0
  li   r0, >AA00
  cb   @>4000, r0
  jne  dsr_next
  mov  @>4008, r7          # device list
dsr_ent:
  mov  r7, r7
  jeq  dsr_next
  mov  r7, r8
  ai   r8, 4
  movb *r8+, r9            # entry name length
  srl  r9, 8
  c    r9, @dsr_nlen
  jne  dsr_skip
  li   r4, dsr_name
  mov  r9, r15
dsr_cmp:
  cb   *r8+, *r4+
  jne  dsr_skip
  dec  r15
  jne  dsr_cmp
# found: call it from the GPL workspace
  mov  @2(r7), @dsr_addr
  mov  r12, @dsr_cruv
  mov  r7, @dsr_ent_s
  mov  r12, @>83D0
  mov  r7, @>83D2
  lwpi >83E0
  mov  @dsr_cruv, r12
  mov  @dsr_addr, r9
  bl   *r9
  jmp  dsr_nohandle        # not handled: try the next entry
# handled
  lwpi >8300
  sbz  0
  jmp  dsr_status
dsr_nohandle:
  lwpi >8300
  mov  @dsr_cruv, r12
  mov  @dsr_ent_s, r7
dsr_skip:
  mov  *r7, r7
  jmp  dsr_ent
dsr_next:
  sbz  0
  ai   r12, >100
  ci   r12, >2000
  jl   dsr_cru
  li   r1, 8
  jmp  dsr_out
dsr_status:
  mov  @dsr_pab, r1
  inc  r1
  swpb r1
  movb r1, @>8C02
  swpb r1
  movb r1, @>8C02
  nop
  movb @>8800, r1
  srl  r1, 13
dsr_out:
  mov  @dsr_s13, r13
  mov  @dsr_s14, r14
  mov  @dsr_s15, r15
  mov  @dsr_ret, r11
  b    *r11

  dseg
dsr_ret   data 0
dsr_s13   data 0
dsr_s14   data 0
dsr_s15   data 0
dsr_pab   data 0
dsr_nlen  data 0
dsr_addr  data 0
dsr_cruv  data 0
dsr_ent_s data 0
dsr_name  bss 8
  even
