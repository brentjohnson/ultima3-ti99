/* Resident services: these live in low expansion RAM so they can be used
 * from any bank, and may themselves switch banks to read cartridge data.
 * Keep this file small - low RAM is shared with the bank trampolines. */
#include "ti.h"
#include "assets.h"

/* ------------------------------------------------------------------ */
/* Cartridge data access                                               */

#define SELECT(b) (*(volatile u16 *)(0x6000 + ((u16)(b) << 1)) = 0)

void rom_read(u16 bank, u16 src, void *dst, u16 len) {
    u16 save = curBank;
    u8 *d = dst;
    const u8 *s = (const u8 *)src;
    SELECT(bank);
    while (len--)
        *d++ = *s++;
    SELECT(save);
}

u8 rom_byte(u16 bank, u16 addr) {
    u16 save = curBank;
    u8 v;
    SELECT(bank);
    v = *(const u8 *)addr;
    SELECT(save);
    return v;
}

u16 rom_word(u16 bank, u16 addr) {
    u16 save = curBank;
    u16 v;
    SELECT(bank);
    v = *(const u16 *)addr;
    SELECT(save);
    return v;
}

void rom_to_vdp(u16 bank, u16 src, u16 vdp, u16 len) {
    u16 save = curBank;
    SELECT(bank);
    vdp_write(vdp, (const void *)src, len);
    SELECT(save);
}

/* Copy a Pascal string out of one of the string arrays. */
void GetPString(unsigned char *dst, u16 array, u16 index) {
    const RomRes *r = &strArrays[array];
    u16 save = curBank;
    const u8 *base = (const u8 *)r->addr;
    const u8 *s;
    u16 n;
    SELECT(r->bank);
    if (index >= *(const u16 *)base) {
        dst[0] = 0;
    } else {
        s = base + ((const u16 *)base)[index + 1];
        n = *s;
        while (1) {
            *dst++ = *s++;
            if (n-- == 0)
                break;
        }
    }
    SELECT(save);
}

/* ------------------------------------------------------------------ */
/* C library pieces gcc may call                                       */

void *memcpy(void *d, const void *s, unsigned n) {
    u8 *dd = d;
    const u8 *ss = s;
    if ((((u16)dd | (u16)ss) & 1) == 0) {
        while (n >= 2) {
            *(u16 *)dd = *(const u16 *)ss;
            dd += 2;
            ss += 2;
            n -= 2;
        }
    }
    while (n--)
        *dd++ = *ss++;
    return d;
}

void *memmove(void *d, const void *s, unsigned n) {
    u8 *dd = d;
    const u8 *ss = s;
    if (dd <= ss || dd >= ss + n)
        return memcpy(d, s, n);
    dd += n;
    ss += n;
    while (n--)
        *--dd = *--ss;
    return d;
}

void *memset(void *d, int c, unsigned n) {
    u8 *dd = d;
    while (n--)
        *dd++ = c;
    return d;
}

int memcmp(const void *a, const void *b, unsigned n) {
    const u8 *x = a, *y = b;
    while (n--) {
        if (*x != *y)
            return *x - *y;
        x++;
        y++;
    }
    return 0;
}

unsigned strlen(const char *s) {
    const char *p = s;
    while (*p)
        p++;
    return p - s;
}

void BlockMove(const void *s, void *d, s32 n) {
    memmove(d, s, (unsigned)n);
}

/* ------------------------------------------------------------------ */
/* Pascal strings                                                      */

void NumToString(s32 n, unsigned char *s) {
    char buf[12];
    u8 i = 0, j;
    u32 v;
    Boolean neg = (n < 0);
    v = neg ? -n : n;
    do {
        buf[i++] = '0' + (u8)(v % 10);
        v /= 10;
    } while (v);
    j = 0;
    if (neg)
        s[++j] = '-';
    while (i)
        s[++j] = buf[--i];
    s[0] = j;
}

void StringToNum(const unsigned char *s, s32 *n) {
    s32 v = 0;
    u8 i = 1;
    Boolean neg = FALSE;
    if (s[0] && s[1] == '-') {
        neg = TRUE;
        i++;
    }
    for (; i <= s[0]; i++) {
        if (s[i] >= '0' && s[i] <= '9')
            v = v * 10 + (s[i] - '0');
    }
    *n = neg ? -v : v;
}

static u8 upc(u16 c) {
    return (c >= 'a' && c <= 'z') ? c - 32 : c;
}

Boolean EqualString(const unsigned char *a, const unsigned char *b, u16 caseSens, u16 diacSens) {
    u8 i;
    (void)diacSens;
    if (a[0] != b[0])
        return FALSE;
    for (i = 1; i <= a[0]; i++) {
        if (caseSens ? (a[i] != b[i]) : (upc(a[i]) != upc(b[i])))
            return FALSE;
    }
    return TRUE;
}

void AddString(unsigned char *str1, const unsigned char *str2) {
    u8 i;
    for (i = 1; i <= str2[0] && str1[0] < 255; i++)
        str1[++str1[0]] = str2[i];
}

void PCopy(unsigned char *dst, const unsigned char *src) {
    memcpy(dst, src, src[0] + 1);
}

/* ------------------------------------------------------------------ */
/* Random numbers (xorshift)                                           */

static u16 rngState = 0xACE1;

u16 Random(void) {
    u16 x = rngState;
    x ^= x << 7;
    x ^= x >> 9;
    x ^= x << 8;
    rngState = x;
    return x;
}

void SeedRandom(u16 s) {
    rngState = s ? s : 0xACE1;
}

/* ------------------------------------------------------------------ */
/* Timing: interrupts stay off; the VDP frame flag is polled.          */

volatile u16 gTicks;
void kb_poll(void);

#ifdef PROF
/* Poll-gap profiler: the longest stretch between two TickCount calls, in
   9901 timer counts (21.3us), with the return addresses and banks that
   began and ended it. */
void tmr_init(void);
u16 tmr_read(void);
extern u16 curBank;
u16 profMax, profFrom, profFromBank, profTo, profToBank;
static u16 profPrev, profPrevRA, profPrevBank, profOn;
void prof_reset(void) {
    tmr_init();
    profPrev = tmr_read();
    profMax = 0;
    profOn = 1;
}
static void prof_hit(u16 ra) {
    u16 now = tmr_read(), d;
    d = (profPrev - now) & 0x3FFF;
    if (profOn && d > profMax) {
        profMax = d;
        profFrom = profPrevRA;
        profFromBank = profPrevBank;
        profTo = ra;
        profToBank = curBank;
    }
    profPrev = now;
    profPrevRA = ra;
    profPrevBank = curBank;
}
#endif

#ifdef PROF
/* TickCount passes its return address on to the C body */
__asm__("\tdef TickCount\nTickCount\n\tmov r11, r1\n\tb @TickCount_c\n");
u16 TickCount_c(u16 ra) {
    prof_hit(ra);
#else
u16 TickCount(void) {
#endif
    if (VDPSTA & 0x80) {
        gTicks++;
        sound_update();
        music_update();
        kb_poll();
    }
    return gTicks;
}

void WaitTick(void) {
    u16 t = gTicks;
    while (TickCount() == t)
        ;
}

void ThreadSleepTicks(s16 n) {
    while (n-- > 0)
        WaitTick();
}

void Delay(s16 n, void *unused) {
    (void)unused;
    ThreadSleepTicks(n);
}

/* ------------------------------------------------------------------ */
/* Keyboard                                                            */

u16 kb_read_col(u16 col);

/* rows 0..7 for columns 0..5 */
static const u8 kbMap[6][8] = {
    {'=', ' ', 13, 0, 0, 0, 0, 0},
    {'.', 'L', 'O', '9', '2', 'S', 'W', 'X'},
    {',', 'K', 'I', '8', '3', 'D', 'E', 'C'},
    {'M', 'J', 'U', '7', '4', 'F', 'R', 'V'},
    {'N', 'H', 'Y', '6', '5', 'G', 'T', 'B'},
    {'/', ';', 'P', '0', '1', 'A', 'Q', 'Z'},
};

static u8 fctnKey(u16 k) {
    switch (k) {
        case 'E': return 30;     /* up */
        case 'X': return 31;     /* down */
        case 'S': return 28;     /* left */
        case 'D': return 29;     /* right */
        case '9': return 27;     /* BACK = escape */
        case '3': return 8;      /* ERASE */
        case '1': return 8;      /* DEL */
        case '=': return 27;     /* QUIT is intercepted: treat as escape */
    }
    return 0;
}

static u8 shiftKey(u16 k) {
    switch (k) {
        case '1': return '!';
        case '2': return '@';
        case '3': return '#';
        case '4': return '$';
        case '5': return '%';
        case '6': return '^';
        case '7': return '&';
        case '8': return '*';
        case '9': return '(';
        case '0': return ')';
        case '=': return '+';
        case '/': return '-';
        case ';': return ':';
        case '.': return '>';
        case ',': return '<';
    }
    return k;
}

u8 kb_scan(void) {
    u8 c, r, bits, k = 0;
    u8 mods = (u8)kb_read_col(0);
    for (c = 0; c < 6 && !k; c++) {
        bits = (c == 0) ? (mods & 0x07) : (u8)kb_read_col(c);
        if (!bits)
            continue;
        for (r = 0; r < 8; r++) {
            if (bits & (1 << r)) {
                k = kbMap[c][r];
                if (k)
                    break;
            }
        }
    }
    if (!k)
        return 0;
    if (mods & 0x10)            /* FCTN */
        return fctnKey(k);
    if (mods & 0x40) {          /* CTRL */
        if (k >= 'A' && k <= 'Z')
            return k - 64;
        return 0;
    }
    if (mods & 0x20)            /* SHIFT */
        return shiftKey(k);
    return k;
}

static u8 kbLast;
#ifdef PROF
u16 kbQueued, kbOverflow, kbDirect, kbFromQ;
#endif
static u16 kbTime;

/* Keys seen while the game is busy wait here (FIFO of 15). */
static u8 kbQueue[16];
static u16 kbHead, kbTail;

/* Latch a newly pressed key so that a short press made while the game is
   busy (drawing) is not lost.  Called from TickCount once per frame. */
void kb_poll(void) {
    u8 k = kb_scan();
    if (!k) {
        kbLast = 0;
        return;
    }
    if (k != kbLast) {
        kbLast = k;
        kbTime = gTicks + 24;
        if (((kbTail + 1) & 15) != kbHead) {
            kbQueue[kbTail] = k;
            kbTail = (kbTail + 1) & 15;
        }
#ifdef PROF
        else
            kbOverflow++;
        kbQueued++;
#endif
    }
}

/* a key is waiting in the queue */
u8 kb_ready(void) {
    return kbHead != kbTail;
}

u8 kb_get(void) {
    u8 k;
    u16 t;
    if (kbHead != kbTail) {
        k = kbQueue[kbHead];
        kbHead = (kbHead + 1) & 15;
#ifdef PROF
        kbFromQ++;
#endif
        return k;
    }
    k = kb_scan();
    t = TickCount();
    if (kbHead != kbTail)       /* TickCount just latched it */
        return kb_get();
    if (!k) {
        kbLast = 0;
        return 0;
    }
    if (k != kbLast) {
        kbLast = k;
        kbTime = t + 24;        /* initial repeat delay */
#ifdef PROF
        kbDirect++;
#endif
        return k;
    }
    if ((s16)(t - kbTime) >= 0) {
        kbTime = t + 5;
        return k;
    }
    return 0;
}

/* A held key waits the initial delay again before repeating. */
void kb_norepeat(void) {
    kbTime = TickCount() + 24;
}

void kb_flush(void) {
    u16 n = 0;
    kbHead = kbTail = 0;
    while (kb_scan() && n < 2000) {
        TickCount();
        n++;
    }
    kbLast = 0;
}
