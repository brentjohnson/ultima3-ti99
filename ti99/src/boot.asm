# Cartridge header and start-up code.  Lives at the start of bank 0.
#
# The console scans >6000 for the header and shows "ULTIMA III" in its
# menu.  On selection we copy the resident code and initialised data into
# expansion RAM, clear .bss and enter main() (which lives in another bank,
# reached through its trampoline).

  def _start

  byte 0xAA, 0x01, 0x00, 0x00
  data 0x0000            # power-up list
  data program_record    # program list
  data 0x0000            # DSR list
  data 0x0000            # subprogram list
program_record:
  data 0x0000
  data _start
  nstring "ULTIMA III"
  even

_start:
  limi 0
  lwpi >8300
  li   r10, >FFF8         # stack grows down from the top of high RAM

# make sure bank 0 is mapped (we are running from it)
  clr  @>6000

# reset the VDP address latch
  movb @>8802, r0

# copy resident code to low RAM
  li   r1, __RES_LMA
  ai   r1, >6000
  li   r2, __RES_START
  li   r3, __RES_END
copy1:
  c    r2, r3
  jhe  copy1d
  mov  *r1+, *r2+
  jmp  copy1
copy1d:

# copy initialised data to high RAM (it may span several banks), using
# the resident rom_read(bank, src, dst, len) now that it is in RAM
  li   r13, __DATA_BANK
  li   r14, __DATA_START
  li   r15, __DATA_END
  s    r14, r15
copy2:
  mov  r15, r15
  jeq  copy2d
  mov  r15, r4
  ci   r4, >2000
  jle  copy2a
  li   r4, >2000
copy2a:
  mov  r13, r1
  li   r2, >6000
  mov  r14, r3
  s    r4, r15
  a    r4, r14
  inc  r13
  bl   @rom_read
  jmp  copy2
copy2d:

# clear .bss
  li   r2, __BSS_START
  li   r3, __BSS_END
clr1:
  c    r2, r3
  jhe  clr1d
  clr  *r2+
  jmp  clr1
clr1d:

  bl   @__tb_main
hang:
  jmp  hang
