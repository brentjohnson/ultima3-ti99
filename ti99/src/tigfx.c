/* TI-99/4A display layer.
 *
 * Graphics II ("bitmap") mode.  Pattern table >0000, colour table >2000,
 * name table >1800.  Normally the name table is the identity (cell n uses
 * pattern n of its screen third), which makes the screen a plain 256x192
 * bitmap.
 *
 * In tile mode the 176x176 map area (cells 0-21, rows 0-21) is instead
 * drawn from a per-third cache of 16x16 tiles: each slot owns four
 * patterns, and the name table points at the slot holding the wanted
 * frame.  Redrawing the map then costs only name table writes plus a
 * pattern upload for frames that are not cached yet, and animating a
 * tile (water, flags...) updates one slot per third instead of every
 * position.
 */
#include "tigfx.h"
#include "assets.h"

u8 gMapMode;
u8 gTextLayout;
u8 gTextColor = 0xF1;

static u8 font[96 * 8];
void init_ram_frames(void);

/* ------------------------------------------------------------------ */

static const u8 vdpRegs[8] = {
    0x02,   /* R0: bitmap mode */
    0xE2,   /* R1: 16K, display on, no interrupt, 16x16 sprites */
    0x06,   /* R2: name table >1800 */
    0xFF,   /* R3: colour table >2000 (bitmap: 8K) */
    0x03,   /* R4: pattern table >0000 (bitmap) */
    0x36,   /* R5: sprite attributes >1B00 */
    0x07,   /* R6: sprite patterns >3800 */
    0x01,   /* R7: black border */
};

void gfx_blank(u16 on) {
    vdp_wreg(1, on ? 0xA2 : 0xE2);
}

/* The message window (screen rows 17-23, columns 22-31) scrolls by
   rotating which pattern rows its screen rows show: logical row 17 + i
   is drawn with the patterns and colours of row 17 + (i + msgRot) % 7.
   Text goes through glyph_at, which follows the rotation; anything else
   that draws there first calls msg_normalize to put the rows back. */
static u8 msgRot;

static void msg_names(void) {
    u8 buf[10];
    u16 i, c, phys = msgRot;
    for (i = 0; i < 7; i++) {
        u8 base = (u8)(((17 + phys) & 7) << 5) + 22;
        for (c = 0; c < 10; c++)
            buf[c] = base + c;
        vdp_write(VDP_NAME + ((17 + i) << 5) + 22, buf, 10);
        if (++phys == 7)
            phys = 0;
    }
}

static u16 msg_row(u16 row) {
    u16 p = row - 17 + msgRot;
    return 17 + (p >= 7 ? p - 7 : p);
}

static void msg_normalize(void) {
    u8 tp[80], tc[80], b[80];
    u16 j, k, n, src;
    if (!msgRot)
        return;
    /* the rotation is one cycle of all 7 rows: row j takes row j + rot */
    j = 0;
    vdp_read((17 << 8) + 22 * 8, tp, 80);
    vdp_read(VDP_COL + (17 << 8) + 22 * 8, tc, 80);
    for (n = 0; n < 6; n++) {
        k = j + msgRot;
        if (k >= 7)
            k -= 7;
        src = ((17 + k) << 8) + 22 * 8;
        vdp_read(src, b, 80);
        vdp_write(((17 + j) << 8) + 22 * 8, b, 80);
        vdp_read(VDP_COL + src, b, 80);
        vdp_write(VDP_COL + ((17 + j) << 8) + 22 * 8, b, 80);
        j = k;
        TickCount();
    }
    vdp_write(((17 + j) << 8) + 22 * 8, tp, 80);
    vdp_write(VDP_COL + ((17 + j) << 8) + 22 * 8, tc, 80);
    msgRot = 0;
    msg_names();
}

static void names_identity(void) {
    u16 i;
    vdp_setw(VDP_NAME);
    for (i = 0; i < 768; i++)
        VDPWD = (u8)i;
    msgRot = 0;
}

/* What is drawn in the side panel (game layout, x >= 24): character and
   colour per text cell, so that reprinting unchanged text costs nothing.
   0xFF marks a cell whose pixels are unknown. */
static u8 shCh[24 * 16], shCol[24 * 16];

/* What the two status rows under the map (game frame y 0 and 23, screen
   rows 22 and 23) show, by 8-pixel column, so the moon phases and wind
   are only redrawn when they change. */
static u8 botCh[2 * 24], botCol[2 * 24];

/* Goes up whenever side panel cells are forgotten, so callers that keep
   their own copy of panel text know to draw it all again. */
u16 gPanelGen;
static u8 sPanelOwn;    /* set while txt_panel_str draws */

void txt_shadow_reset(void) {
    gPanelGen++;
    memset(shCh, 0xFF, sizeof(shCh));
    memset(botCh, 0xFF, sizeof(botCh));
}

/* Screen rows r0..r1 were drawn over by something other than the text. */
static void bot_dirty(u16 r0, u16 r1) {
    if (r1 < 22 || r0 > 23)
        return;
    if (r0 <= 22)
        memset(botCh, 0xFF, 24);
    if (r1 >= 23)
        memset(botCh + 24, 0xFF, 24);
}

/* Pixels of character rows r0..r1 (inclusive) changed behind our back. */
static void shadow_rows(u16 px1, u16 r0, u16 r1) {
    bot_dirty(r0, r1);
    if (msgRot && r1 >= 17 && px1 > 176)
        msg_normalize();
    if (px1 < 176)
        return;
    if (r1 > 23)
        r1 = 23;
    gPanelGen++;
    while (r0 <= r1) {
        memset(shCh + (r0 << 4), 0xFF, 16);
        r0++;
    }
}

void gfx_cls(void) {
    txt_shadow_reset();
    gfx_blank(TRUE);
    {
        u16 i;
        for (i = 0; i < 0x1800; i += 0x400) {
            TickCount();
            vdp_fill(VDP_PAT + i, 0, 0x400);
            vdp_fill(VDP_COL + i, 0xF1, 0x400);
        }
    }
    names_identity();
    gMapMode = 0;
    gfx_blank(FALSE);
}

void gfx_init(void) {
    u8 i;
    i = VDPSTA;                 /* resets the address latch */
    for (i = 0; i < 8; i++)
        vdp_wreg(i, vdpRegs[i]);
    gfx_blank(TRUE);
    vdp_setw(VDP_SPRA);
    VDPWD = 0xD0;               /* no sprites */
    rom_read(FONT_BANK, FONT_ADDR, font, sizeof(font));
    init_ram_frames();
    gfx_cls();
}

/* ------------------------------------------------------------------ */
/* Tile cache                                                          */

#define NSLOT 44
static u8 slotFrame[3][NSLOT];         /* frame held, 0xFF = none */
static u8 slotRef[3][NSLOT];
static u8 frameSlot[3][192];           /* slot holding frame, 0xFF = none */
static u8 posSlot[121];
static u8 posFrame[121];
static const u8 nslots[3] = {44, 44, 33};

/* RAM copies of frames that are modified at run time */
#define NRAMF 8
static u8 ramFrameId[NRAMF];
static u8 ramFrame[NRAMF][64];

static void cache_reset(void) {
    memset(slotFrame, 0xFF, sizeof(slotFrame));
    memset(slotRef, 0, sizeof(slotRef));
    memset(frameSlot, 0xFF, sizeof(frameSlot));
    memset(posSlot, 0xFF, sizeof(posSlot));
    memset(posFrame, 0xFF, sizeof(posFrame));
}

static u8 *ram_frame(u16 frame) {
    u8 i;
    for (i = 0; i < NRAMF; i++)
        if (ramFrameId[i] == frame)
            return ramFrame[i];
    return NULL;
}

static u8 *ram_frame_make(u16 frame) {
    u8 i;
    u8 *p = ram_frame(frame);
    if (p)
        return p;
    for (i = 0; i < NRAMF; i++) {
        if (ramFrameId[i] == 0xFF) {
            ramFrameId[i] = frame;
            rom_read(TILE_BANK0 + (frame >> 6), 0x6000 + ((u16)(frame & 63) << 6), ramFrame[i], 64);
            return ramFrame[i];
        }
    }
    return NULL;
}

static u16 slot_pat_addr(u16 third, u16 slot, u16 bottom) {
    u8 rp = slot / 11, col = slot - rp * 11;
    return ((u16)third << 11) + ((u16)((rp * 2 + bottom) * 32 + col * 2) << 3);
}

static void slot_load(u16 third, u16 slot, u16 frame) {
    u16 top = slot_pat_addr(third, slot, 0);
    u16 bot = top + 256;
    u8 *r = ram_frame(frame);
#ifdef PROF
    { extern u16 profLoads; profLoads++; }  /* '=' shows tile pattern loads */
#endif
    TickCount();
    if (r) {
        vdp_write(top, r, 16);
        vdp_write(bot, r + 16, 16);
        vdp_write(top + VDP_COL, r + 32, 16);
        vdp_write(bot + VDP_COL, r + 48, 16);
    } else {
        u8 bank = TILE_BANK0 + (frame >> 6);
        u16 a = 0x6000 + ((u16)(frame & 63) << 6);
        rom_to_vdp(bank, a, top, 16);
        rom_to_vdp(bank, a + 16, bot, 16);
        rom_to_vdp(bank, a + 32, top + VDP_COL, 16);
        rom_to_vdp(bank, a + 48, bot + VDP_COL, 16);
    }
}

static void pos_names(u16 pos, u16 third, u16 slot) {
    u8 ty = pos / 11, tx = pos - ty * 11;
    u8 rp = slot / 11, col = slot - rp * 11;
    u8 n = (rp * 2) * 32 + col * 2;
    u16 a = VDP_NAME + ((u16)ty << 6) + (tx << 1);
    vdp_setw(a);
    VDPWD = n;
    VDPWD = n + 1;
    vdp_setw(a + 32);
    VDPWD = n + 32;
    VDPWD = n + 33;
    (void)third;
}

/* name of a slot's top-left pattern: row pair slot/11, column slot mod 11 */
static const u8 slotName[44] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 64, 66, 68, 70, 72, 74, 76, 78, 80, 82, 84, 128, 130, 132, 134, 136, 138, 140, 142, 144, 146, 148, 192, 194, 196, 198, 200, 202, 204, 206, 208, 210, 212};

/* frames wanted by the redraw in progress (map_draw_frames): frame f is
   wanted while sNeeded is set and sNeedGen[f] == sGen */
static u8 sNeeded, sGen, sNeedGen[192];

/* find (or load) a slot for frame in third; returns slot */
static u8 slot_get(u16 third, u16 frame) {
    u8 s = frameSlot[third][frame];
    u8 i, n;
    if (s != 0xFF)
        return s;
    n = nslots[third];
    for (i = 0; i < n; i++) {
        /* a free slot, but not one holding a frame this redraw still needs */
        if (slotRef[third][i] == 0 &&
            (!sNeeded || slotFrame[third][i] == 0xFF || sNeedGen[slotFrame[third][i]] != sGen))
            break;
    }
    if (i == n) {
        for (i = 0; i < n; i++)
            if (slotRef[third][i] == 0)
                break;
        if (i == n)
            i = 0;  /* cannot happen: there are as many slots as positions */
    }
    if (slotFrame[third][i] != 0xFF)
        frameSlot[third][slotFrame[third][i]] = 0xFF;
    slotFrame[third][i] = frame;
    frameSlot[third][frame] = i;
    slot_load(third, i, frame);
    return i;
}

void map_put_frame(u16 pos, u16 frame) {
    u8 third = (pos / 11) >> 2;
    u8 s;
    if (!gMapMode)
        return;
    if (posFrame[pos] == frame)
        return;
    if (posSlot[pos] != 0xFF)
        slotRef[third][posSlot[pos]]--;
    s = slot_get(third, frame);
    slotRef[third][s]++;
    posSlot[pos] = s;
    posFrame[pos] = frame;
    pos_names(pos, third, s);
}

void map_names(u16 a, const u8 *slots, const u8 *names);   /* lowlevel.asm */

void map_draw_frames(const u8 *frames) {
    u16 pos, third, first, last, ty, ty1, end;
    u16 changed;    /* bit ty: tile row ty has a new slot somewhere */
    u8 s;
    u8 *ref;
    if (!gMapMode)
        return;
    for (third = 0; third < 3; third++) {
        TickCount();
        first = third * 44;
        last = (third == 2) ? 121 : first + 44;
        ref = slotRef[third];
        /* release positions whose frame changes */
        for (pos = first; pos < last; pos++) {
            s = posSlot[pos];
            if (s != 0xFF && posFrame[pos] != frames[pos]) {
                ref[s]--;
                posSlot[pos] = 0xFF;
            }
        }
        TickCount();
        /* mark the frames this third needs, so slot_get keeps them */
        if (++sGen == 0) {
            memset(sNeedGen, 0, sizeof(sNeedGen));
            sGen = 1;
        }
        for (pos = first; pos < last; pos++)
            sNeedGen[frames[pos]] = sGen;
        /* give the released (and never drawn) positions a slot */
        sNeeded = 1;
        changed = 0;
        ty1 = third * 4 + 4;
        if (ty1 > 11)
            ty1 = 11;
        pos = first;
        for (ty = third * 4; ty < ty1; ty++) {
            for (end = pos + 11; pos < end; pos++) {
                if (posSlot[pos] == 0xFF) {
                    s = slot_get(third, frames[pos]);
                    ref[s]++;
                    posSlot[pos] = s;
                    posFrame[pos] = frames[pos];
                    changed |= 1 << ty;
                }
            }
        }
        sNeeded = 0;
        /* names, for the tile rows that changed */
        for (ty = third * 4; ty < ty1; ty++)
            if (changed & (1 << ty))
                map_names(VDP_NAME + (ty << 6), posSlot + ty * 11, slotName);
    }
}

void frame_changed(u16 frame) {
    u8 t, s;
    if (!gMapMode)
        return;
    for (t = 0; t < 3; t++) {
        TickCount();
        s = frameSlot[t][frame];
        if (s != 0xFF)
            slot_load(t, s, frame);
    }
}

void frame_scroll(u16 frame, s16 amount) {
    u8 *p = ram_frame_make(frame);
    u8 rows[2][16];
    u8 i, y, src;
    TickCount();
    if (!p)
        return;
    /* unpack 16 rows of (left,right) pattern and colour */
    for (y = 0; y < 16; y++) {
        u8 q = (y < 8) ? y : y + 8;
        rows[0][y] = p[q];
        rows[1][y] = p[q + 8];
    }
    {
        u8 tmp[4][16];
        for (y = 0; y < 16; y++) {
            src = (u8)(y - amount) & 15;
            u8 q = (src < 8) ? src : src + 8;
            tmp[0][y] = rows[0][src];
            tmp[1][y] = rows[1][src];
            tmp[2][y] = p[32 + q];
            tmp[3][y] = p[40 + q];
        }
        for (y = 0; y < 16; y++) {
            u8 q = (y < 8) ? y : y + 8;
            p[q] = tmp[0][y];
            p[q + 8] = tmp[1][y];
            p[32 + q] = tmp[2][y];
            p[40 + q] = tmp[3][y];
        }
    }
    (void)i;
    frame_changed(frame);
}

void frame_override(u16 frame, u16 srcf) {
    u8 *p = ram_frame_make(frame);
    u8 *s = ram_frame(srcf);
    if (!p)
        return;
    if (s)
        memcpy(p, s, 64);
    else
        rom_read(TILE_BANK0 + (srcf >> 6), 0x6000 + ((u16)(srcf & 63) << 6), p, 64);
    frame_changed(frame);
}

/* draw a 16x16 frame at cell (cx, cy) of an identity-named area */
void tile_blit(u16 cx, u16 cy, u16 frame) {
    u16 top = ((u16)cy << 8) + ((u16)cx << 3);
    u16 bot = top + 256;
    u8 *r = ram_frame(frame);
    TickCount();     /* keep the clock, sound and keyboard latch going */
    bot_dirty(cy, cy + 1);
    if (msgRot && cy + 1 >= 17 && cx + 1 >= 22)
        msg_normalize();
    if (r) {
        vdp_write(top, r, 16);
        vdp_write(bot, r + 16, 16);
        vdp_write(top + VDP_COL, r + 32, 16);
        vdp_write(bot + VDP_COL, r + 48, 16);
    } else {
        u8 bank = TILE_BANK0 + (frame >> 6);
        u16 a = 0x6000 + ((u16)(frame & 63) << 6);
        rom_to_vdp(bank, a, top, 16);
        rom_to_vdp(bank, a + 16, bot, 16);
        rom_to_vdp(bank, a + 32, top + VDP_COL, 16);
        rom_to_vdp(bank, a + 48, bot + VDP_COL, 16);
    }
}

Boolean frame_is_ram(u16 frame) {
    return ram_frame(frame) != NULL;
}

void map_tile_mode(void) {
    u8 i;
    if (gMapMode)
        return;
    gMapMode = 1;
    cache_reset();
    /* point everything at a blank state: load black into colours */
    for (i = 0; i < 22; i++)
        vdp_fill(VDP_COL + ((u16)i << 8), 0x11, 176);
}

void map_bitmap_mode(void) {
    u8 r;
    u8 buf[22];
    u8 c;
    gMapMode = 0;
    for (r = 0; r < 22; r++) {
        vdp_fill(((u16)r << 8), 0, 176);
        vdp_fill(VDP_COL + ((u16)r << 8), 0xF1, 176);
        for (c = 0; c < 22; c++)
            buf[c] = ((r & 7) << 5) + c;
        vdp_write(VDP_NAME + ((u16)r << 5), buf, 22);
    }
}

void map_invert(void) {
    u8 r, i;
    u8 buf[176];
    for (r = 0; r < 22; r++) {
        u16 a = VDP_COL + ((u16)r << 8);
        vdp_read(a, buf, 176);
        for (i = 0; i < 176; i++)
            buf[i] = (buf[i] << 4) | (buf[i] >> 4);
        vdp_write(a, buf, 176);
    }
}

void map_restore(void) {
    u8 t, s;
    if (!gMapMode) {
        map_invert();
        return;
    }
    for (t = 0; t < 3; t++)
        for (s = 0; s < nslots[t]; s++)
            if (slotFrame[t][s] != 0xFF)
                slot_load(t, s, slotFrame[t][s]);
}

void init_ram_frames(void) {
    memset(ramFrameId, 0xFF, sizeof(ramFrameId));
}

/* ------------------------------------------------------------------ */
/* Text                                                                */

u16 txt_px(u16 x, u16 y, u8 *row, u8 *pitch) {
    if (gTextLayout) {
        if (x >= 24) {
            *row = y;
            *pitch = 5;
            /* one pixel in from the map: the glyphs use the left four of
               their five columns, so a line still ends at x 255, and a
               white wall at the map's right edge no longer touches text */
            return 177 + (x - 24) * 5;
        }
        *pitch = 8;
        if (y == 0)
            *row = 22;
        else if (y >= 23)
            *row = 23;
        else
            *row = y - 1;
        return (x ? x - 1 : 0) * 8;
    }
    *row = y;
    *pitch = 6;
    return 8 + x * 6;
}

void glyph_blit(u16 a, const u8 *g, u16 sh, u16 mask);   /* lowlevel.asm */

void glyph_at(u16 px, u16 row, u16 ch, u16 pitch) {
    u16 cx = px >> 3, sh = px & 7;
    u16 a0;
    u16 mask = (pitch == 5 ? 0xF800 : pitch == 6 ? 0xFC00 : 0xFF00) >> sh;
    if (msgRot && row >= 17) {
        if (cx >= 22 && gTextLayout)
            row = msg_row(row);
        else if (!gTextLayout || (cx == 21 && (mask & 0xFF)))
            msg_normalize();    /* not message text, or straddles its edge */
    }
    a0 = (row << 8) + (cx << 3);
    TickCount();
    if (ch < 32 || ch > 127)
        ch = 32;
    if (cx >= 31)
        mask &= 0xFF00;
    glyph_blit(a0, &font[(ch - 32) << 3], sh, mask);
    vdp_fill(a0 + VDP_COL, gTextColor, (mask & 0xFF) ? 16 : 8);
}

void txt_char(u16 x, u16 y, u16 ch) {
    u8 row, pitch;
    u16 px;
    if (x > 39 || y > 23)
        return;
    if (gTextLayout && x >= 24) {
        u16 i = (y << 4) + x - 24;
        TickCount();    /* panel redraws are mostly skipped cells */
        if (shCh[i] == ch && shCol[i] == gTextColor)
            return;
        if (!sPanelOwn && y < 17)
            gPanelGen++;
        shCh[i] = ch;
        shCol[i] = gTextColor;
    } else if (gTextLayout && (y == 0 || y >= 23)) {
        u16 i = (y ? 24 : 0) + (x ? x - 1 : 0);   /* as txt_px places it */
        if (botCh[i] == ch && botCol[i] == gTextColor)
            return;
        botCh[i] = ch;
        botCol[i] = gTextColor;
    } else if (!gTextLayout && y >= 22) {
        bot_dirty(y, y);
    }
    px = txt_px(x, y, &row, &pitch);
    if (px > 255)
        return;
    glyph_at(px, row, ch, pitch);
}

/* n characters of s from (x, y) on, in one call from another bank */
void txt_str(u16 x, u16 y, const u8 *s, u16 n) {
    while (n--)
        txt_char(x++, y, *s++ & 0x7F);
}

/* The same, for the party panel's own text (RenderCharStats), which keeps
   a copy of what it drew; other writes to panel cells bump gPanelGen. */
void txt_panel_str(u16 x, u16 y, const u8 *s, u16 n) {
    sPanelOwn = 1;
    txt_str(x, y, s, n);
    sPanelOwn = 0;
}

void txt_clear(u16 x0, u16 y0, u16 x1, u16 y1) {
    u8 x, y;
    for (y = y0; y < y1; y++)
        for (x = x0; x < x1; x++)
            txt_char(x, y, ' ');
}

void txt_scroll_msg(void) {
    u16 a;
    /* rotate: the old top row becomes the new, cleared, bottom row */
    a = (msg_row(17) << 8) + 22 * 8;
    if (++msgRot == 7)
        msgRot = 0;
    vdp_fill(a, 0, 80);
    vdp_fill(VDP_COL + a, 0xF1, 80);
    msg_names();
    memmove(shCh + 17 * 16, shCh + 18 * 16, 6 * 16);
    memmove(shCol + 17 * 16, shCol + 18 * 16, 6 * 16);
    memset(shCh + 23 * 16, ' ', 16);
    memset(shCol + 23 * 16, 0xF1, 16);
}

/* ------------------------------------------------------------------ */
/* Pixels                                                              */

static u16 pix_addr(u16 x, u16 y) {
    return ((u16)(y >> 3) << 8) + ((x >> 3) << 3) + (y & 7);
}

void pix_plot(u16 x, u16 y) {
    u16 a;
    u8 b;
    if (x > 255 || y > 191)
        return;
    if (y >= 176)
        bot_dirty(22, 23);
    if (msgRot && y >= 136 && x >= 176)
        msg_normalize();
    a = pix_addr(x, y);
    vdp_setr(a);
    b = VDPRD;
    vdp_setw(a);
    VDPWD = b | (0x80 >> (x & 7));
}

void pix_hline(u16 x0, u16 x1, u16 y) {
    u16 x;
    if (x0 > x1) {
        x = x0;
        x0 = x1;
        x1 = x;
    }
    if (x1 > 255)
        x1 = 255;
    shadow_rows(x1 + 1, y >> 3, y >> 3);
    for (x = x0; x <= x1;) {
        if ((x & 7) == 0 && x + 7 <= x1) {
            vdp_setw(pix_addr(x, y));
            VDPWD = 0xFF;
            x += 8;
        } else {
            pix_plot(x, y);
            x++;
        }
    }
}

void pix_vline(u16 x, u16 y0, u16 y1) {
    u8 y;
    if (y0 > y1) {
        y = y0;
        y0 = y1;
        y1 = y;
    }
    for (y = y0; y <= y1; y++) {
        if ((y & 31) == 0)
            TickCount();
        pix_plot(x, y);
    }
}

s16 gClipX = 255, gClipY = 191;

/* When set, pix_line draws into this RAM copy of the top-left 22x22 cells
   (laid out like the pattern table, 176 bytes per character row) instead
   of VDP RAM; pix_flush copies it to the screen. */
static u8 *sPixBuf;

void pix_target(u8 *buf) {
    u16 r;
    sPixBuf = buf;
    if (buf)
        for (r = 0; r < 22; r += 4) {
            TickCount();
            memset(buf + r * 176, 0, (r < 20 ? 4 : 2) * 176);
        }
}

void pix_flush(void) {
    u16 r;
    for (r = 0; r < 22; r++) {
        TickCount();
        vdp_write(r << 8, sPixBuf + r * 176, 176);
    }
    sPixBuf = NULL;
}

/* Lines into sPixBuf.  Byte (x, y) is at (y>>3)*176 + (x&~7) + (y&7);
   the walk keeps the pointer and bit mask up to date step by step. */
static void ram_line(s16 x0, s16 y0, s16 x1, s16 y1) {
    s16 dx, dy, err, e2, sx, sy, t;
    s16 cx = gClipX > 175 ? 175 : gClipX, cy = gClipY > 175 ? 175 : gClipY;
    u8 *p, m, n = 0;
    if (y0 == y1) {                         /* horizontal */
        if ((u16)y0 > (u16)cy)
            return;
        if (x0 > x1) { t = x0; x0 = x1; x1 = t; }
        if (x0 < 0) x0 = 0;
        if (x1 > cx) x1 = cx;
        if (x0 > x1)
            return;
        p = sPixBuf + (u16)(y0 >> 3) * 176 + (y0 & 7) + (x0 & ~7);
        m = 0xFF >> (x0 & 7);
        t = (x1 & ~7) - (x0 & ~7);          /* whole bytes after the first */
        while (t > 0) {
            *p |= m;
            m = 0xFF;
            p += 8;
            t -= 8;
        }
        *p |= m & (u8)(0xFF << (7 - (x1 & 7)));
        return;
    }
    if (x0 == x1) {                         /* vertical */
        if ((u16)x0 > (u16)cx)
            return;
        if (y0 > y1) { t = y0; y0 = y1; y1 = t; }
        if (y0 < 0) y0 = 0;
        if (y1 > cy) y1 = cy;
        p = sPixBuf + (u16)(y0 >> 3) * 176 + (y0 & 7) + (x0 & ~7);
        m = 0x80 >> (x0 & 7);
        t = y0 & 7;
        for (; y0 <= y1; y0++) {
            *p |= m;
            if (++t == 8) {
                t = 0;
                p += 176 - 7;
            } else
                p++;
        }
        return;
    }
    dx = x1 > x0 ? x1 - x0 : x0 - x1;
    dy = y1 > y0 ? y0 - y1 : y1 - y0;
    sx = x0 < x1 ? 1 : -1;
    sy = y0 < y1 ? 1 : -1;
    err = dx + dy;
    p = sPixBuf + (s16)(y0 >> 3) * 176 + (y0 & 7) + (x0 & ~7);
    m = 0x80 >> (x0 & 7);
    while (1) {
        if (++n == 64) {    /* long lines: keep the clock and keys going */
            n = 0;
            TickCount();
        }
        if ((u16)x0 <= (u16)cx && (u16)y0 <= (u16)cy)
            *p |= m;
        if (x0 == x1 && y0 == y1)
            break;
        e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
            if (sx > 0) {
                if (!(m >>= 1)) {
                    m = 0x80;
                    p += 8;
                }
            } else if ((m <<= 1) == 0) {
                m = 0x01;
                p -= 8;
            }
        }
        if (e2 <= dx) {
            err += dx;
            if (sy > 0) {
                if ((++y0 & 7) == 0)
                    p += 176 - 7;
                else
                    p++;
            } else {
                if ((y0-- & 7) == 0)
                    p -= 176 - 7;
                else
                    p--;
            }
        }
    }
}

void pix_line(s16 x0, s16 y0, s16 x1, s16 y1) {
    s16 dx, dy, sx, sy, err, e2;
    u8 n = 0;
    TickCount();     /* keep the clock, sound and keyboard latch going */
    /* wholly off-screen: nothing to plot */
    if ((x0 < 0 && x1 < 0) || (y0 < 0 && y1 < 0) ||
        (x0 > gClipX && x1 > gClipX) || (y0 > gClipY && y1 > gClipY))
        return;
    if (sPixBuf) {
        ram_line(x0, y0, x1, y1);
        return;
    }
    if (y0 == y1) {
        if (y0 >= 0 && y0 <= gClipY) {
            if (x0 > x1) { dx = x0; x0 = x1; x1 = dx; }
            if (x0 < 0) x0 = 0;
            if (x1 > gClipX) x1 = gClipX;
            if (x0 <= x1)
                pix_hline(x0, x1, y0);
        }
        return;
    }
    dx = x1 > x0 ? x1 - x0 : x0 - x1;
    dy = y1 > y0 ? y0 - y1 : y1 - y0;
    sx = x0 < x1 ? 1 : -1;
    sy = y0 < y1 ? 1 : -1;
    err = dx + dy;
    while (1) {
        if (++n == 32) {    /* long lines take a while: keep polling */
            n = 0;
            TickCount();
        }
        if (x0 >= 0 && y0 >= 0 && x0 <= gClipX && y0 <= gClipY)
            pix_plot(x0, y0);
        if (x0 == x1 && y0 == y1)
            break;
        e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

/* Rows y0..y1-1, columns x0..x1-1, byte by byte (edges of a span). */
static void pix_span_slow(u16 x0, u16 y0, u16 x1, u16 y1, u16 set) {
    u16 x, y;
    for (y = y0; y < y1; y++) {
        if ((y & 7) == 0)
            TickCount();
        for (x = x0; x < x1;) {
            u16 a = pix_addr(x, y);
            if ((x & 7) == 0 && x + 8 <= x1) {
                vdp_setw(a);
                VDPWD = set ? 0xFF : 0;
                x += 8;
            } else {
                u8 b, m = 0x80 >> (x & 7);
                vdp_setr(a);
                b = VDPRD;
                vdp_setw(a);
                VDPWD = set ? (b | m) : (b & ~m);
                x++;
            }
        }
    }
}

static void pix_span(u16 x0, u16 y0, u16 x1, u16 y1, u16 set) {
    u16 fx0 = (x0 + 7) & ~7, fx1 = x1 & ~7;
    u16 fy0 = (y0 + 7) & ~7, fy1 = y1 & ~7;
    u16 r;
    if (x1 <= x0 || y1 <= y0)
        return;
    shadow_rows(x1, y0 >> 3, (y1 - 1) >> 3);
    if (fx0 >= fx1 || fy0 >= fy1) {
        pix_span_slow(x0, y0, x1, y1, set);
        return;
    }
    /* whole cells: each character row of them is contiguous in VDP RAM */
    for (r = fy0; r < fy1; r += 8) {
        TickCount();
        vdp_fill((r << 5) + fx0, set ? 0xFF : 0, fx1 - fx0);
    }
    pix_span_slow(x0, y0, x1, fy0, set);            /* top edge */
    pix_span_slow(x0, fy1, x1, y1, set);            /* bottom edge */
    pix_span_slow(x0, fy0, fx0, fy1, set);          /* left edge */
    pix_span_slow(fx1, fy0, x1, fy1, set);          /* right edge */
}

void pix_clear(u16 x0, u16 y0, u16 x1, u16 y1) {
    TickCount();     /* keep the clock, sound and keyboard latch going */
    pix_span(x0, y0, x1, y1, FALSE);
}

void pix_fill(u16 x0, u16 y0, u16 x1, u16 y1) {
    pix_span(x0, y0, x1, y1, TRUE);
}

void cell_color(u16 cx0, u16 cy0, u16 cx1, u16 cy1, u16 color) {
    u8 y;
    if (cy1 > cy0)
        shadow_rows(cx1 << 3, cy0, cy1 - 1);
    for (y = cy0; y < cy1; y++) {
        TickCount();
        vdp_fill(VDP_COL + ((u16)y << 8) + ((u16)cx0 << 3), color, (u16)(cx1 - cx0) << 3);
    }
}

void cell_invert(u16 cx0, u16 cy0, u16 cx1, u16 cy1) {
    u8 buf[80];
    u8 y, i, n;
    n = (cx1 - cx0) * 8;
    if (n > 80)
        n = 80;
    if (cy1 > cy0)
        shadow_rows(cx1 << 3, cy0, cy1 - 1);
    for (y = cy0; y < cy1; y++) {
        u16 a = VDP_COL + ((u16)y << 8) + ((u16)cx0 << 3);
        vdp_read(a, buf, n);
        for (i = 0; i < n; i++)
            buf[i] = (buf[i] << 4) | (buf[i] >> 4);
        vdp_write(a, buf, n);
    }
}

void show_area_pic(u16 which) {
    const RomPic *p = &areaPics[which];
    u8 r;
    map_bitmap_mode();
    for (r = 0; r < 22; r++) {
        rom_to_vdp(p->pbank, p->paddr + r * 176, (u16)r << 8, 176);
        rom_to_vdp(p->cbank, p->caddr + r * 176, VDP_COL + ((u16)r << 8), 176);
    }
}

void show_title_pic(void) {
    txt_shadow_reset();
    if (msgRot) {
        msgRot = 0;
        msg_names();
    }
    rom_to_vdp(PIC_TITLE_PAT_BANK, 0x6000, VDP_PAT, 0x1800);
    rom_to_vdp(PIC_TITLE_COL_BANK, 0x6000, VDP_COL, 0x1800);
}

/* fill the map area with a random colour pair (end game flashes) */
void map_flash(u16 r) {
    u8 c = (u8)(((r >> 8) & 0xF0) | (r & 0x0F));
    cell_color(0, 0, 22, 22, c);
}
