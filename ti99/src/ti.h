/* TI-99/4A platform layer for the Ultima III port.
 *
 * Memory map
 *   >2000->3FFF  low expansion RAM: resident code (trampolines, VDP, helpers)
 *   >6000->7FFF  cartridge ROM window (bank switched, 8K banks)
 *   >A000->FFFF  high expansion RAM: game data, .data/.bss, stack
 *   >8300        scratchpad: workspace registers
 *
 * Banking: writing any value to >6000 + 2*n selects bank n ("378" style,
 * non-inverted).  Bank 0 holds the cartridge header and boot code.
 */
#ifndef TI_H
#define TI_H

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned long u32;
typedef signed long s32;

/* Mac-isms used throughout the original source */
typedef unsigned char Boolean;
typedef unsigned char bool;
typedef unsigned char Str255[256];
typedef unsigned char Str32[33];
typedef unsigned char *StringPtr;
#define TRUE 1
#define FALSE 0
#define true 1
#define false 0
#ifndef NULL
#define NULL ((void *)0)
#endif
#define nil NULL

/* Section placement for code that must live in RAM */
#define RESIDENT __attribute__((section(".text")))

/* ---------------------------------------------------------------- */
/* Hardware ports                                                    */
#define VDPRD   (*(volatile u8 *)0x8800)
#define VDPSTA  (*(volatile u8 *)0x8802)
#define VDPWD   (*(volatile u8 *)0x8C00)
#define VDPWA   (*(volatile u8 *)0x8C02)
#define SOUND   (*(volatile u8 *)0x8400)

/* VDP memory layout (bitmap / Graphics II mode) */
#define VDP_PAT   0x0000   /* pattern table, 3 x 2K */
#define VDP_NAME  0x1800   /* name table, 768 bytes */
#define VDP_SPRA  0x1B00   /* sprite attribute table */
#define VDP_COL   0x2000   /* colour table, 3 x 2K */
#define VDP_SPRP  0x3800   /* sprite patterns */

/* ---------------------------------------------------------------- */
/* Resident (RAM) services - see resident.c / tramp.s               */
extern u16 curBank;                     /* bank number currently mapped */
void bank_select(u16 bank);              /* resident: maps a bank (do not call from banked code!) */
void rom_read(u16 bank, u16 src, void *dst, u16 len);
u8   rom_byte(u16 bank, u16 addr);
u16  rom_word(u16 bank, u16 addr);
void rom_to_vdp(u16 bank, u16 src, u16 vdp, u16 len);

void vdp_wreg(u16 reg, u16 val);
void vdp_setw(u16 addr);
void vdp_setr(u16 addr);
void vdp_write(u16 addr, const void *src, u16 len);
void vdp_fill(u16 addr, u16 val, u16 len);
void vdp_read(u16 addr, void *dst, u16 len);

void *memcpy(void *d, const void *s, unsigned n);
void *memset(void *d, int c, unsigned n);
void *memmove(void *d, const void *s, unsigned n);
int memcmp(const void *a, const void *b, unsigned n);
unsigned strlen(const char *s);

/* Timing */
extern volatile u16 gTicks;
u16  TickCount(void);                   /* polls the VDP frame flag */
void WaitTick(void);                    /* waits for the next frame */
void ThreadSleepTicks(s16 n);
void Delay(s16 n, void *unused);

/* Keyboard */
u8   kb_scan(void);                     /* returns key code or 0 (no debounce) */
u8   kb_ready(void);                    /* a key is queued */
u8   kb_get(void);                      /* returns a newly pressed key or 0 (with repeat) */
void kb_flush(void);
void kb_poll(void);
void kb_norepeat(void);

/* Random numbers */
u16  Random(void);
void SeedRandom(u16 s);
void kb_init(void);
void platform_init(void);

/* Pascal string helpers (resident so literals in any bank may be passed) */
void NumToString(s32 n, unsigned char *s);
void StringToNum(const unsigned char *s, s32 *n);
Boolean EqualString(const unsigned char *a, const unsigned char *b, u16 c, u16 d);
void BlockMove(const void *s, void *d, s32 n);
#define BlockMoveData BlockMove
void AddString(unsigned char *str1, const unsigned char *str2);
void PCopy(unsigned char *dst, const unsigned char *src);   /* copy pascal string */

/* String tables (resident) */
void GetPString(unsigned char *dst, u16 array, u16 index);
#define GetPascalStringFromArrayByIndex(dst, arr, idx) GetPString((dst), (arr), (idx))

/* Sound */
void PlaySfx(u16 which);
void sound_update(void);
void sound_off(void);
void music_update(void);
extern u8 gMusicOn;
extern u8 gSoundOn;

#endif
