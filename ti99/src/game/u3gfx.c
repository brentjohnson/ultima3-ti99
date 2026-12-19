#include "u3.h"
// Graphics routines (TI-99/4A version).  The Mac drew into offscreen
// GWorlds; here everything goes straight to the VDP through tigfx.c.

unsigned char maskRestoreArray[128], maskArray[128];
static short sUpdateStore;
static Boolean sImageUp;

/* frame id (0..191) for a TileArray value */
void xlat(u8 *dst, const u8 *src, const u8 *tab, u16 n);   /* lowlevel.asm */

/* TileFrame for every tile value, kept up to date by SwapShape */
static u8 sFrameTab[256];
static Boolean sFrameTabOk;
static void FrameTabInit(void);

static u8 TileFrame(u8 tile) {
    u8 shape;
    if (tile == 0x5D)
        return 46 * 2 + 1;              // door: the 'I' shape's other frame
    shape = tile >> 1;
    if (shape > 95)
        shape = 95;
    return (shape << 1) + (gShapeSwapped[shape] ? 1 : 0);
}

void ClearBottom(void) {
    pix_clear(0, 80, 256, 192);
    cell_color(0, 10, 32, 24, 0xF1);
}

void ClearScreen(void) {
    gfx_cls();
}

void DrawFrame(short which)
/* 1=Game frame, 2=Intro frame, 3=Plain square */
{
    short x;
    Str32 str;
    gCurFrame = which;
    if (gDone)
        return;
    if (which == 1) {
        gfx_cls();
        gTextLayout = 1;
        map_tile_mode();
        for (x = 0; x < 5; x++)
            pix_hline(176, 255, x * 32 + 3);
        for (x = 0; x < 4; x++) {
            str[0] = 1;
            str[1] = '1' + x;
            UPrint(str, 31, x * 4);
        }
        DrawMoonGateStuff();
    } else {
        gTextLayout = 0;
        if (gMapMode) {
            gfx_cls();
        }
    }
}

/* Only a few frame pieces matter on the TI: lines in the side panel and
   clearing the status rows under the map. */
void DrawFramePiece(short which, short x, short y) {
    u8 row, pitch;
    u16 px;
    if (gDone)
        return;
    if (gCurFrame == 1) {
        if (x == 0 || x == 23 || x >= 39)
            return;
        if (x < 24 && y != 0 && y != 23)
            return;
    }
    if (gCurFrame == 1 && x < 24) {
        txt_char(x, y, ' ');    /* a status row cell: skipped if already blank */
        return;
    }
    px = txt_px(x, y, &row, &pitch);
    pix_clear(px, row * 8, px + pitch, row * 8 + 8);
    if (which == 10 && gCurFrame == 1 && x >= 24)
        pix_hline(px, px + pitch - 1, row * 8 + 3);
}

void DrawFramePieceScroll(short which, short x, short y) {
    DrawFramePiece(which, x, y);
}

void ClearTiles(void) {
    map_bitmap_mode();
}

void ScrollShape(short shape, short amount) { /* $48D9 */
    frame_scroll(TileFrame(shape & 0xFE), amount);
}

void ExodusLights(void) {
    static unsigned char exoduslitez = 0;
    animFlag[2]++;
    if (animFlag[2] > 1) {
        animFlag[2] = 0;
        return;
    }
    exoduslitez--;
    exoduslitez = exoduslitez & 0x03;
    // the Mac copies tile column 5 row (lite) onto column 2 row 15
    frame_override(31 * 2, (32 + exoduslitez) * 2 + 1);
}

void SwapShape(unsigned short shape) {
    u16 s = shape / 2, t;
    gShapeSwapped[s] = !gShapeSwapped[s];
    if (!sFrameTabOk || s > 95)
        return;
    if (s == 95) {
        for (t = 190; t < 256; t++)
            sFrameTab[t] = TileFrame(t);
    } else {
        sFrameTab[s * 2] = TileFrame(s * 2);
        sFrameTab[s * 2 + 1] = TileFrame(s * 2 + 1);
    }
}

/* What MapRow stores for each map value (0xB8, a letter I that may be a
   door, is 0xFF here and fixed up by MapRow) */
static u8 sValTab[256];

static void FrameTabInit(void) {
    u16 t, variant;
    for (t = 0; t < 256; t++) {
        sFrameTab[t] = TileFrame(t);
        variant = t & 0x03;
        if (variant && t >= 92 && t <= 126)
            sValTab[t] = (((t / 4) - 23) * 2 + 79 + variant) * 2;
        else
            sValTab[t] = (t & 0xFC) >> 1;
    }
    sValTab[0xB8] = 0xFF;
    sFrameTabOk = TRUE;
}

/* Line of sight: for each of the 121 map window positions, the positions
   between it and the centre (0x3C), nearest-to-it first.  The original
   steps one row and one column toward the centre per square; that walk
   depends only on the position, so it is worked out once. */
static u8 sLosStart[122], sLosPath[121 * 5];

static void LosInit(void) {
    short pos, n = 0;
    for (pos = 0; pos < 121; pos++) {
        short xt = pos % 11, yt = pos / 11;
        sLosStart[pos] = n;
        for (;;) {
            if (xt < 5) xt++; else if (xt > 5) xt--;
            if (yt < 5) yt++; else if (yt > 5) yt--;
            if (xt == 5 && yt == 5)
                break;
            sLosPath[n++] = yt * 11 + xt;
        }
    }
    sLosStart[121] = n;
}

/* One map row of the window into TileArray.  xm, ym are the original's
   unsigned char coordinates (x - 5 can wrap to 251..255). */
static void MapRow(u8 *dst, u8 xm, u8 ym) {
    short size = gCurMapSize;
    const u8 *row;
    u8 n, val, variant;
    Boolean edge = Party[3] != 0;   /* towns etc.: outside the map is 0x04 */

    if (ym >= size) {
        if (edge) {
            for (n = 0; n < 11; n++)
                dst[n] = 0x04 >> 1;
            return;
        }
        ym = MapConstrain(ym);
    }
    row = Map + (u16)ym * size;
    if ((u16)xm + 11 <= (u16)size) {
        /* the whole row is on the map: translate it in one go */
        xlat(dst, row + xm, sValTab, 11);
        for (n = 0; n < 11; n++, xm++) {
            if (dst[n] != 0xFF)
                continue;
            dst[n] = 0xB8 >> 1;
            if (xm > 0 && xm < size - 1 && ym > 0) {   // letter I or door
                unsigned char left = row[xm - 1];
                if (left < 0x98 || left > 0xE4 || left == 0xB8) {
                    unsigned char right = row[xm + 1];
                    if (right < 0x98 || right > 0xE4 || right == 0xB8) {
                        unsigned char above = row[xm - size];
                        if (above < 0x98 || above > 0xE4)
                            dst[n] = 0x5D;    // 0x5C normally for I
                    }
                }
            }
        }
        return;
    }
    for (n = 0; n < 11; n++, xm++) {
        if (xm < size)
            val = row[xm];
        else if (edge)
            val = 0x04;
        else
            val = row[MapConstrain(xm)];
        variant = val & 0x03;
        if (variant && val >= 92 && val <= 126)
            dst[n] = (((val / 4) - 23) * 2 + 79 + variant) * 2;
        else
            dst[n] = (val & 0xFC) >> 1;
        // if it's an I and not up against the edge of the map,
        if (val == 0xB8 && xm > 0 && xm < size - 1 && ym > 0) {   // letter I or Door
            // and the item left of it is not a letter
            unsigned char left = GetXYVal(xm - 1, ym);
            if (left < 0x98 || left > 0xE4 || left == 0xB8) {
                // and the item right of it is not a letter
                unsigned char right = GetXYVal(xm + 1, ym);
                if (right < 0x98 || right > 0xE4 || right == 0xB8) {
                    // and the item above it is not a letter, turn it into a door.
                    unsigned char above = GetXYVal(xm, ym - 1);
                    if (above < 0x98 || above > 0xE4)
                        dst[n] = 0x5D;    // 0x5C normally for I
                }
            }
        }
    }
}

void DrawMap(unsigned short x, unsigned short y) {
    u8 n, pos, i, end, t;

#ifdef PROF
    if (phOn)
        phSum[15]++;
#endif
    if (!sLosStart[121])
        LosInit();
    if (!sFrameTabOk)
        FrameTabInit();
    for (n = 0; n < 11; n++) {
        TickCount();    /* keep the keyboard polled */
        MapRow(TileArray + n * 11, x - 5, y - 5 + n);
    }
    PH_END(4);
    /* a square is hidden (void) if anything between it and the party is
       water, mountains or forest-blocking (tile 6, 8, 0x46, 0x48) */
    for (pos = 0; pos < 121; pos++) {
        end = sLosStart[pos + 1];
        for (i = sLosStart[pos]; i < end; i++) {
            t = TileArray[sLosPath[i]];
            if (t == 6 || t == 8 || t == 0x46 || t == 0x48) {
                TileArray[pos] = 0x48; /* Void */
                break;
            }
        }
    }
    stx = x - 5;
    sty = y - 5;
    PH_END(5);
    DrawTiles();
}

void DrawTiles(void) {
    u8 frames[121];
    u8 i, t;
    short mon;

    if (gDone || sImageUp || Party[3] == 1)
        return;
#ifdef PROF
    if (phOn)
        phSum[15]++;
#endif
    if (!gMapMode)
        map_tile_mode();
    if (!sFrameTabOk)
        FrameTabInit();
    xlat(frames, TileArray, sFrameTab, 121);
    if (Party[3] != 0x80) {
        t = TileArray[0x3C];
        if (t < 120 || t > 122) {
            t = Party[1];
            frames[0x3C] = TileFrame(t);
            if (t == 0x14 && gHorseFacingEast)
                frames[0x3C] = (t / 2) * 2 + 1;
        }
    } else {
        for (mon = 0; mon < 8; mon++) {
            if (MonsterHP[mon] > 0 && MonsterX[mon] < 11 && MonsterY[mon] < 11) {
                i = MonsterY[mon] * 11 + MonsterX[mon];
                if (TileArray[i] == gMonType && gMonVarType && gMonType >= 46 && gMonType <= 63)
                    frames[i] = TileFrame((((gMonType / 2) - 23) * 2 + 79 + gMonVarType) * 2);
            }
        }
        if (cHide >= 1 && cHide <= 4) {
            mon = cHide - 1;
            if (CharX[mon] < 11 && CharY[mon] < 11)
                frames[CharY[mon] * 11 + CharX[mon]] = TileFrame(CharTile[mon]);
        }
    }
    PH_END(6);
    map_draw_frames(frames);
    PH_END(7);
}

void HideMonsters(void) {
}

void ShowMonsters(void) {
}

void DrawMasked(unsigned short shape, unsigned short x, unsigned short y) {
    if (x < 11 && y < 11)
        map_put_frame(y * 11 + x, TileFrame(shape));
}

/* ---------------------------------------------------------------- */
/* Demo                                                              */

static u8 sDemoShown[96];

void DrawDemo(void) {
    short x, y, i;
    u16 t0;
    u8 f, tile;

    if (gDone)
        return;
    t0 = TickCount();
    ScrollThings();
    AnimateTiles();
    TwiddleFlags();
    // the Mac shows 19x6 tiles; 16 fit across the TI screen
    for (y = 0; y < 6; y++) {
        TickCount();
        for (x = 0; x < 16; x++) {
            i = y * 19 + x + 1;
            tile = TileArray[i];
            if (tile >= 0x28 && tile <= 0x2e)    // use "player" tiles for fighter/cleric/wiz/thief
                tile += 88;
            f = TileFrame(tile);
            if (f != sDemoShown[y * 16 + x] || frame_is_ram(f)) {
                sDemoShown[y * 16 + x] = f;
                tile_blit(x * 2, 11 + y * 2, f);
            }
        }
    }
    while ((s16)(TickCount() - (t0 + 4)) < 0)
        ;
}

void DemoUpdate(short ptr) {
    Boolean doUpdate = TRUE;
    unsigned char where = rom_byte(resDEMO[0].bank, resDEMO[0].addr + ptr);
    unsigned char what = rom_byte(resDEMO[0].bank, resDEMO[0].addr + ptr + 512);
    unsigned char repet;
    unsigned char i, j;

    if (gDone)
        return;
    if (where != 255) {
        TileArray[where] = what;
        repet = 1;
        if (what < 16)
            doUpdate = FALSE;
    } else
        repet = what;

    if (doUpdate) {
        for (i = repet; i > 0; i--) {
            for (j = 1; j < 5; j++) {
                DrawDemo();
                if ((gPendingKey = kb_get()) != 0)
                    return;
            }
        }
    }
}

/* ---------------------------------------------------------------- */
/* Title, intro and menus                                            */

void DrawExodusPict(void) {
    rom_to_vdp(PIC_TITLE_PAT_BANK, 0x6000, VDP_PAT, 10 * 256);
    rom_to_vdp(PIC_TITLE_COL_BANK, 0x6000, VDP_COL, 10 * 256);
}

void CheckInterrupted(void) {
    u8 k = kb_get();
    if (k) {
        gInterrupt = TRUE;
        gPendingKey = k;
    }
}

void FadeOnExodusUltima(void) {
    short r, i;
    gInterrupt = FALSE;
    gfx_cls();
    // reveal the title picture a band at a time
    for (r = 0; r < 16 && !gInterrupt; r++) {
        rom_to_vdp(PIC_TITLE_PAT_BANK, 0x6000 + r * 256, VDP_PAT + r * 256, 256);
        rom_to_vdp(PIC_TITLE_COL_BANK, 0x6000 + r * 256, VDP_COL + r * 256, 256);
        if (r == 0)
            PlaySfx(SFX_INVOCATION);
        for (i = 0; i < 6; i++) {
            WaitTick();
            CheckInterrupted();
        }
    }
    show_title_pic();
    cell_color(0, 16, 32, 24, 0xF1);
    pix_clear(0, 128, 256, 192);
}

void WriteLordBritish(void) {
    short i;
    UPrint("\017" "by Lord British", 12, 17);
    CenterMessage(26, 19);
    UPrint("\035" "TI-99/4A cartridge conversion", 5, 21);
    for (i = 0; i < 90 && !gInterrupt; i++) {
        WaitTick();
        CheckInterrupted();
    }
}

void FightScene(void) {
}

void DrawIntro(short shape, short offset) {
    (void)shape;
    (void)offset;
}

void DrawMenu(void) {
    if (gDone)
        return;
    gTextLayout = 0;
    DrawExodusPict();
    CenterMessage(27, 11);    // From the depths of hell
    CenterMessage(28, 12);    // he comes for vengeance!
    CenterMessage(32, 14);    // OPTIONS:
    Message(29, 11, 16);      // Return to the view
    Message(30, 11, 17);      // Organize a party
    Message(31, 11, 18);      // Journey onward
    UPrint("\016" "Adjust options", 11, 19);
    CenterMessage(26, 22);
}

void DrawDemoScreen(void) {
    if (gDone)
        return;
    gTextLayout = 0;
    memset(sDemoShown, 0xFF, sizeof(sDemoShown));
    DrawExodusPict();
    CenterMessage(55, 10);
    DrawDemo();
}

/* ---------------------------------------------------------------- */
/* Mini maps                                                         */

static u8 MiniColor(u8 v) {
    static const u8 col[16] = {
        C_DBLUE, C_MGREEN, C_LGREEN, C_DGREEN, C_GRAY, C_MAGENTA, C_WHITE, C_WHITE,
        C_DRED, C_DYELLOW, C_LRED, C_LRED, C_LBLUE, C_LRED, C_LRED, C_LRED };
    if (v < 16)
        return col[v];
    if (v < 32)
        return C_WHITE;
    switch (v) {
        case 32: return C_MAGENTA;    // force field
        case 33: return C_MRED;       // lava
        case 34: return C_CYAN;       // moongate
        case 35: return C_GRAY;       // wall
        case 36: return C_BLACK;      // void
    }
    return C_GRAY;
}

static void MiniPlot(short x, short y, short on) {
    // 2x2 pixels at map area offset 24
    u16 px = 24 + x * 2, py = 24 + y * 2;
    if (on) {
        cell_color(px >> 3, py >> 3, (px >> 3) + 1, (py >> 3) + 1, 0xF4);
        pix_fill(px, py, px + 2, py + 2);
    } else
        pix_clear(px, py, px + 2, py + 2);
}

void DrawMiniMap(void) {
    short x, y, k, size, UpdateStore;
    u8 pat, fg, v, c, best;
    u16 a;
    Boolean on = FALSE;
    u16 t;

    size = gCurMapSize;
    if (size > 64)
        size = 64;
#ifdef PROF
    phT = TickCount();
#endif
    map_bitmap_mode();
#ifdef PROF
    phSum[14] = TickCount() - phT;
#endif
    if (size == 64) {
        /* the usual case, done a character cell (4x4 squares) at a time:
           eight pattern and eight colour bytes in one go each */
        u8 lut[64], pb[8], cb[8];
        short cx, cy, r;
        for (k = 0; k < 64; k++)
            lut[k] = MiniColor(k);
        for (cy = 0; cy < 16; cy++) {
            TickCount();
            for (cx = 0; cx < 16; cx++) {
                const u8 *m = Map + (cy * 4) * 64 + cx * 4;
                for (r = 0; r < 4; r++, m += 64) {
                    pat = 0;
                    fg = C_WHITE;
                    best = 0;
                    for (k = 0; k < 4; k++) {
                        v = m[k] >> 2;
                        if (v != 0) {
                            pat |= 0xC0 >> (k * 2);
                            c = lut[v];
                            if (!best || c == C_WHITE) {
                                fg = c;
                                best = 1;
                            }
                        }
                    }
                    pb[r * 2] = pb[r * 2 + 1] = pat;
                    cb[r * 2] = cb[r * 2 + 1] = (fg << 4) | C_DBLUE;
                }
                a = ((u16)(3 + cy) << 8) + ((3 + cx) << 3);
                vdp_write(a, pb, 8);
                vdp_write(a + VDP_COL, cb, 8);
            }
        }
        size = 0;   /* skip the general loop below */
    }
    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x += 4) {
            pat = 0;
            fg = C_WHITE;
            best = 0;
            for (k = 0; k < 4; k++) {
                v = GetXYVal(x + k, y) / 4;
                if (v != 0) {
                    pat |= 0xC0 >> (k * 2);
                    c = MiniColor(v);
                    if (!best || c == C_WHITE) {
                        fg = c;
                        best = 1;
                    }
                }
            }
            for (k = 0; k < 2; k++) {
                u16 py = 24 + y * 2 + k, px = 24 + x * 2;
                a = ((py >> 3) << 8) + ((px >> 3) << 3) + (py & 7);
                vdp_setw(a);
                VDPWD = pat;
                vdp_setw(a + VDP_COL);
                VDPWD = (fg << 4) | C_DBLUE;
            }
        }
    }
#ifdef PROF
    phSum[15] = TickCount() - phT;
#endif
    UpdateStore = gUpdateWhere;
    gUpdateWhere = 20;
    t = TickCount();
    while (!GetKeyMouse(2)) {
        if ((s16)(TickCount() - t) >= 0) {
            on = !on;
            MiniPlot(xpos, ypos, on);
            t = TickCount() + 12;
        }
    }
    gUpdateWhere = UpdateStore;
    map_tile_mode();
}

void DrawMiniDng(short mode) { /* $8F9A */
    unsigned char value, done, chr, under=0;
    short updateStore;

    gSongCurrent = gSongNext = 0;
    ClearTiles();
    for (ys = 0; ys < 16; ys++) {
        for (xs = 0; xs < 16; xs++) {
            value = GetXYDng(xs, ys);
            chr = 7;
            if (value == 0xC0)
                chr = 0;
            if (value == 0xA0)
                chr = 1;
            if (value == 0x80)
                chr = 2;
            if (value == 0x30)
                chr = 3;
            if (value == 0x20)
                chr = 5;
            if (value == 0x10)
                chr = 4;
            if (value == 0x00)
                chr = 6;
            DngPiece(chr);
            if (xs == xpos && ys == ypos)
                under = chr;
        }
    }
    updateStore = gUpdateWhere;
    gUpdateWhere = 20;
    done = 0;
    xs = xpos;
    ys = ypos;
    if (mode == 1) {
        DngPiece(8);
        return;
    }
    while (done == 0) {
        DngPiece(8);
        ThreadSleepTicks(10);
        DngPiece(under);
        ThreadSleepTicks(10);
        done = GetKeyMouse(0);
    }
    gUpdateWhere = updateStore;
    UPrintWin("\001" "\n");
    DrawDungeon();
}

/* One 8x8 cell of the dungeon mini map, at (xs, ys). */
void DngPiece(short shape) {
    static const u8 glyph[9] = {0, '#', '%', 'X', '^', 'v', ' ', '$', '@'};
    static const u8 color[9] = {0xE1, 0xB1, 0xE1, 0x71, 0x71, 0x71, 0xF1, 0xA1, 0xF1};
    u16 cx = xs + 3, cy = ys + 3;
    pix_clear(cx * 8, cy * 8, cx * 8 + 8, cy * 8 + 8);
    cell_color(cx, cy, cx + 1, cy + 1, color[shape]);
    if (shape == 0)
        pix_fill(cx * 8, cy * 8, cx * 8 + 8, cy * 8 + 8);
    else if (shape == 6)
        pix_plot(cx * 8 + 3, cy * 8 + 4);
    else {
        u8 save = gTextColor;
        gTextColor = color[shape];
        glyph_at(cx * 8 + 2, cy, glyph[shape], 6);
        gTextColor = save;
    }
}

/* ---------------------------------------------------------------- */
/* Inversion (rectangles are in character-grid units)               */

void MyInvertRect(Rect *rect) {
    if (gCurFrame == 1 && rect->left < 23) {
        map_invert();
        return;
    }
    if (gCurFrame == 1) {
        u8 l = (rect->left >= 24) ? 22 + ((rect->left - 24) * 5) / 8 : rect->left;
        u8 r = (rect->right >= 24) ? 22 + ((rect->right - 24) * 5 + 7) / 8 : rect->right;
        if (r > 32)
            r = 32;
        cell_invert(l, rect->top, r, rect->bottom);
    } else {
        cell_invert((8 + rect->left * 6) / 8, rect->top, (8 + rect->right * 6 + 7) / 8, rect->bottom);
    }
}

void MyInvertFrame(Rect *rect) {
    MyInvertRect(rect);
}

/* ---------------------------------------------------------------- */
/* Pictures shown in the map area                                    */

void ImageDisplay(short which, short hidePause) {
    (void)hidePause;
    switch (which) {
        case 5: show_area_pic(AREAPIC_FOUNTAIN); break;
        case 6: show_area_pic(AREAPIC_ROD); break;
        case 7: show_area_pic(AREAPIC_SHRINE); break;
        case 8: show_area_pic(AREAPIC_TIMELORD); break;
        default: return;
    }
    sImageUp = TRUE;
    if (gUpdateWhere < 20 && gUpdateWhere != 10) {
        sUpdateStore = gUpdateWhere;
        gUpdateWhere = 19 + which;
    }
}

void ImageGoAway(void) {
    sImageUp = FALSE;
    gUpdateWhere = sUpdateStore;
    ClearTiles();
    if (Party[3] != 1)
        DrawMap(xpos, ypos);
}
