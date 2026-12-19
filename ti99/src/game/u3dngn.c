#include "u3.h"
// Dungeon routines


/* which locations are side faces (the Mac's masked shapes) */
const Boolean   dMask[37]={  0,   1,   1,   0,   0,   0,   1,   1,   1,   1,   0,   0,   0,   0,   0,   1,   1,   1,   1,   1,   1,   0,   0,   0,   0,   0,   0,   0,   1,   1,   1,   1};

/*                          0   1   2   3   4   5   6   7   8   9  10  11  12  13  14  15  16  17  18  19  20  21  22  23  24  25  26  27  28  29  30  31  32  33  34  35 */
/*                 0   1   2   3   4   5   6   7   8   9  10  11  12  13  14  15  16  17  18  19  20 */

#define PASSTIME 360          // 6 seconds

// ____________________________________________________________________
// Local prototypes

void dPass(void);
void Forward(void);
void Retreat(void);
void Right(void);
void Left(void);
void dDescend(void);
void dKlimb(void);
void dPeer(void);
void NotDngCmd(void);
void InvalCmd(void);
void DrawDungeonBackGround(void);
short DungeonBlock(short location);
void DrawSecretMessage(void);
Boolean ShowSecret(short which);
void DimDungeon(void);
short DrawWall(short location);
void DrawLadder(short location, short direction);
void DrawChest(short location);
void DrawDoor(short location);

/* set when the current command has just drawn the view, so the redraw
   at the top of the turn can be skipped (it would draw the same view) */
static Boolean sFreshView, sDrawnDim;

// ____________________________________________________________________

void DungeonStart(short mode) { /* $8CE9 */
    short value, chnum, rosNum;
    char bits[8] = {1, 2, 4, 8, 16, 32, 64, 128};
    long nextPassTime;

    gUpdateWhere = 4;
    if (mode == 1)
        goto dungeonmech;    /* the caller has just drawn the view */
    sFreshView = FALSE;
    gSongCurrent = gSongNext = 0;
    gTorch = 0;
    DrawDungeon();
    gSongCurrent = gSongNext = 4;
    gExitDungeon = 0;
dungstart: /* $8D13 */
    if (gExitDungeon == 1)
        return;
    CheckAllDead();
    DngInfo();
    wx = 0x18;
    wy = 0x17;
    if (gTorch == 0) {
        UPrintMessage(150);
        ClearTiles();
    }
    if (!sFreshView || gTorch < 1 || (gTorch < 3) != sDrawnDim)
        DrawDungeon();
    sFreshView = FALSE;
    UPrintWin("\001" " ");
    DrawPrompt();
    gMouseState = 2;
    nextPassTime = TickCount() + PASSTIME;
    zp[0xD1] = zp[0xD2] = 0;
    zp[0x12] = 5;
dungkeystart: /* $8D4A */
    if (zp[0xD1] == -2000)
        DoAutoHeal();
    zp[0xD1]--;
    if (TickCount() < nextPassTime)
        goto dungkey;
    //if (zp[0xD1]>-5000) goto dungkey;
    gKeyPress = ' ';
    goto dungkeygot;
dungkey: /* $8D59 */
    if (gResurrect)
        return;
    if (!GetKeyMouse(0))
        goto dungkeystart;
dungkeygot:
    sFreshView = FALSE;
    if (gDone)
        return;
    if (gKeyPress > 95)
        gKeyPress -= 32;
    if (gKeyPress >= 'A' && gKeyPress <= 'Z') {
        switch (gKeyPress) {
            case 'A': NotDngCmd(); break;
            case 'B': NotDngCmd(); break;
            case 'C': Cast(0, 0); break;
            case 'D': dDescend(); break;
            case 'E': NotDngCmd(); break;
            case 'F': NotDngCmd(); break;
            case 'G': GetChest(0, 0); break;
            case 'H': HandEquip(0, 0, 0, 0, 0); break;
            case 'I': Ignite(); break;
            case 'J': JoinGold(0); break;
            case 'K': dKlimb(); break;
            case 'L': NotDngCmd(); break;
            case 'M': ModifyOrder(); break;
            case 'N': NegateTime(0, 0); break;
            case 'O': OtherCommand(0); break;
            case 'P': dPeer(); break;
            case 'Q': NotDngCmd(); break;
            case 'R': ReadyWeapon(0, 0); break;
            case 'S': NotDngCmd(); break;
            case 'T': NotDngCmd(); break;
            case 'U': NotDngCmd(); break;
            case 'V': Volume(); break;
            case 'W': WearArmour(0, 0); break;
            case 'X': NotDngCmd(); break;
            case 'Y': Yell(0); break;
            case 'Z': Stats(0, 0); break;
        }
        goto dungeonmech;
        return;
    }
    if (gKeyPress == '4')
        gKeyPress = 28;
    if (gKeyPress == '6')
        gKeyPress = 29;
    if (gKeyPress == '8')
        gKeyPress = 30;
    if (gKeyPress == '2')
        gKeyPress = 31;
    switch (gKeyPress) {
        case ' ': dPass(); break;
        case 28: Left(); break;
        case 29: Right(); break;
        case 30: Forward(); break;
        case 31: Retreat(); break;
#ifdef PROF
        case '=': { void ProfShow(void); ProfShow(); } goto dungkey;    /* not a turn */
        case '.': { void DebugWarp(void); DebugWarp(); } break;
#endif
        default:
            if (!gDone)
                What2();
            break;
    }
dungeonmech: /* $8FC2 */
    if (dungeonLevel < 0) {
        gExitDungeon = true;
        goto dungstart;
    }
    AgeChars();
    ShowChars(false);
    wx = 0x18;
    wy = 0x17;
    if (gTorch > 0)
        gTorch--;
    xs = xpos;
    ys = ypos;
    value = GetXYDng(xs, ys);
    if (value != 0)
        goto dngnotcombat;
    if (RandNum(0, 0x82 + dungeonLevel) < 128)
        goto dungstart;
    value = RandNum(0, dungeonLevel + 2);
    if (value > 6)
        value = 6;
    value += 0x18;
    gMonType = value * 2;
    sFreshView = FALSE;
    PutXYDng(0x40, xpos, ypos);
    Combat();
    ClearTiles();
    goto dungstart;
    return;
dngnotcombat: /* $9014 */
    /* ladders, chests and the like: the view just drawn still stands */
    switch (value) {
        case 1: /* $9076 time lord */
            sFreshView = FALSE;
            ImageDisplay(8, TRUE);
            gSongCurrent = gSongNext = 10;
            UPrintMessage(151);
        timelord:
            WaitKeyMouse();
            ImageGoAway();
            UPrintWin("\001" "\n");
            DrawDungeon();
            gSongNext = 4;
            break;
        case 2: /* $9174 fountain */
            sFreshView = FALSE;
            ImageDisplay(5, TRUE);
            gSongCurrent = gSongNext = 10;
        fountain:
            wx = 0x18;
            wy = 0x17;
            UPrintMessage(152);
            chnum = GetChar();
            if (chnum < 1 || chnum > 4) {
                gSongCurrent = gSongNext = 4;
                ImageGoAway();
                goto dungstart;
            }
            if (CheckAlive(chnum - 1) == FALSE) {
                UPrintMessage(153);
                PlaySfx(SFX_ERROR1);
                goto fountain;
            }
            rosNum = Party[6 + chnum];
            switch (xpos & 0x03) {
                case 0:    // Poison fountain
                    Player[rosNum][17] = 'P';
                    UPrintMessage(154);
                    InverseChar(chnum - 1);
                    PlaySfx(SFX_HIT);    // was 0xF7
                    InverseChar(chnum - 1);
                    ShowChars(false);
                    goto fountain;
                    break;
                case 1:    // Heal fountain
                    Player[rosNum][26] = Player[rosNum][28];
                    Player[rosNum][27] = Player[rosNum][29];
                    UPrintMessage(155);
                    ShowChars(false);
                    goto fountain;
                    break;
                case 2:    // Damage fountain
                    UPrintMessage(156);
                    HPSubtract(rosNum, 25);
                    InverseTiles();
                    InverseChar(chnum - 1);
                    PlaySfx(SFX_HIT);    // was 0xF7
                    InverseTiles();
                    InverseChar(chnum - 1);
                    ShowChars(false);
                    goto fountain;
                    break;
                case 3:    // Cure poison fountain
                    UPrintMessage(157);
                    if (Player[rosNum][17] == 'P')
                        Player[rosNum][17] = 'G';
                    ShowChars(false);
                    goto fountain;
                    break;
            }
            break;
        case 3: /* $92C1 strange wind */
            UPrintMessage(158);
            gTorch = 0;
            goto dungstart;
            break;
        case 4: /* $9135 trap */
            sFreshView = FALSE;
            PutXYDng(0, xs, ys);
            UPrintMessage(159);
            PlaySfx(SFX_STEP);    // was 0xF6, TRUE
            if (StealDisarmFail(Party[7])) {
                UPrintMessage(160);
                goto dungstart;
            }
            BombTrap();
            break;
        case 5: /* $931C brand */
            sFreshView = FALSE;
            ImageDisplay(6, TRUE);
            gSongCurrent = gSongNext = 0;
            gSongCurrent = gSongNext = 10;
            wx = 0x18;
            wy = 0x17;
            UPrintMessage(161);
            chnum = GetChar();
            if (chnum < 1 || chnum > 4) {
            mark:
                ImageGoAway();
                ShowChars(false);
                gSongCurrent = gSongNext = 4;
                goto dungstart;
            }
            rosNum = Party[6 + chnum];
            Player[rosNum][14] = Player[rosNum][14] | bits[(xpos & 3) + 4];
            InverseChar(chnum - 1);
            PlaySfx(SFX_HIT);    // was 0xF7
            InverseChar(chnum - 1);
            HPSubtract(rosNum, 50);
            UPrintMessage(162);
            goto mark;
            break;
        case 6: /* $92DA gremlins */
            PutXYDng(0, xs, ys);
            chnum = RandNum(0, Party[2] - 1);
            if (CheckAlive(chnum) == FALSE)
                goto dungstart;
            rosNum = Party[7 + chnum];
            if (Player[rosNum][32] < 1) {
                Player[rosNum][32] = 0;
            } else {
                Player[rosNum][32]--;
            }
            PlaySfx(SFX_OUCH);    // was 0xFA
            UPrintMessage(163);
            ShowChars(false);
            break;
        case 8: /* $9053 writing */
            UPrintMessage(164);
            Speak(dungeonLevel + 1, 23);
            UPrintWin("\001" "\n");
            break;
    }
    if (gExitDungeon == 0)
        goto dungstart;
}

void dPass(void) { /* $8DE6 */
    UPrintMessage(23);
}

void Forward(void) { /* $8DF2 */
    UPrintMessage(165);
    xs = HeadX[heading] + xpos & 0x0F;
    if (xs < 0)
        xs += 16;
    ys = HeadY[heading] + ypos & 0x0F;
    if (ys < 0)
        ys += 16;
    if (GetXYDng(xs, ys) == 0x80) {
        NoGo();
        return;
    }
    xpos = xs;
    ypos = ys;
    DrawDungeon();
}

void Retreat(void) { /* $8E2C */
    UPrintMessage(166);
    xs = HeadX[(heading + 2) & 3] + xpos & 0x0F;
    if (xs < 0)
        xs += 16;
    ys = HeadY[(heading + 2) & 3] + ypos & 0x0F;
    if (ys < 0)
        ys += 16;
    if (GetXYDng(xs, ys) == 0x80) {
        NoGo();
        return;
    }
    xpos = xs;
    ypos = ys;
    DrawDungeon();
}

void Right(void) { /* $8E67 */
    UPrintMessage(167);
    xs = xpos;
    ys = ypos;
    if (GetXYDng(xs, ys) >= 0xA0) {
        NoGo();
        return;
    }
    heading++;
    if (heading > 3)
        heading -= 4;
    DrawDungeon();
}

void Left(void) { /* $8E93 */
    UPrintMessage(168);
    xs = xpos;
    ys = ypos;
    if (GetXYDng(xs, ys) >= 0xA0) {
        NoGo();
        return;
    }
    heading--;
    if (heading < 0)
        heading += 4;
    DrawDungeon();
}

void dDescend(void) { /* $8F0C */
    UPrintMessage(169);
    if (GetXYDng(xpos, ypos) > 127) {
        InvalCmd();
        return;
    }
    if ((GetXYDng(xpos, ypos) & 0x20) == 0) {
        InvalCmd();
        return;
    }
    dungeonLevel++;
    DrawDungeon();
}

void dKlimb(void) { /* $8F37 */
    UPrintMessage(170);
    if ((GetXYDng(xpos, ypos) & 0x10) == 0) {
        InvalCmd();
        return;
    }
    dungeonLevel--;
    if (dungeonLevel >= 0 && dungeonLevel < 8) {
        DrawDungeon();
        return;
    }
    dungeonLevel = 0;
    gExitDungeon = 1;
    return;
}

void dPeer(void) { /* $8F60 */
    short chnum, rosNum;
    UPrintMessage(75);
    chnum = GetChar();
    if (chnum < 1 || chnum > 4)
        return;
    rosNum = Party[6 + chnum];
    if (Player[rosNum][37] < 1) {
        UPrintMessage(67);
        return;
    }
    Player[rosNum][37]--;
    DrawMiniDng(0);
    ClearTiles();
}

void DngInfo(void) { /* $7CC6 */
    Str32 str;

    DrawFramePiece(12, 8, 0);
    DrawFramePiece(13, 15, 0);
    DrawFramePiece(12, 6, 23);
    DrawFramePiece(13, 17, 23);
    DrawFramePiece(10, 5, 23);
    DrawFramePiece(10, 7, 0);
    DrawFramePiece(10, 16, 0);
    //  Message(48,9,0);
    //  UPrintNumPad(dungeonLevel+1,1);
    GetPascalStringFromArrayByIndex(str, STR_MOREMESSAGES, 47);    //GetIndString(str, BASERES+14, 48);
    str[++str[0]] = '1' + dungeonLevel;
    UCenterAt(str, 9, 0);
    //  Message(49,7,23);
    GetPascalStringFromArrayByIndex(str, STR_MOREMESSAGES, 48);    //GetIndString(str, BASERES+14, 49);
    UCenterAt(str, 7, 23);

    if (heading == 0)
        GetPascalStringFromArrayByIndex(str, STR_MOREMESSAGES, 49);    //GetIndString(str, BASERES+14, 50);
    if (heading == 1)
        GetPascalStringFromArrayByIndex(str, STR_MOREMESSAGES, 50);    //GetIndString(str, BASERES+14, 51);
    if (heading == 2)
        GetPascalStringFromArrayByIndex(str, STR_MOREMESSAGES, 51);    //GetIndString(str, BASERES+14, 52);
    if (heading == 3)
        GetPascalStringFromArrayByIndex(str, STR_MOREMESSAGES, 52);    //GetIndString(str, BASERES+14, 53);
    UCenterAt(str, 12, 23);
    return;
}

void InvalCmd(void) { /* $8ED8 */
    UPrintMessage(171);
    PlaySfx(SFX_ERROR1);
}

void NotDngCmd(void) { /* $8EF1 */
    UPrintMessage(172);
    PlaySfx(SFX_ERROR1);
}

void DrawSecretMessage(void) {
    if (dungeonLevel == 6 && xpos == 1 && ypos == 1 && heading == 3)
        ShowSecret((gCurMapID - 412) * 3 + 1);
    if (dungeonLevel == 6 && xpos == 1 && ypos == 15 && heading == 2)
        ShowSecret((gCurMapID - 412) * 3 + 2);
    if (dungeonLevel == 7 && xpos == 15 && ypos == 15 && heading == 1)
        ShowSecret((gCurMapID - 412) * 3 + 3);
}

void DimDungeon(void) {
}

/* The secret wall writings, centred in the view (6 pixel font). */
Boolean ShowSecret(short which) {
    Str255 message;
    short i, x;
    GetPascalStringFromArrayByIndex(message, STR_MESSAGES, which - 1);
    if (message[0] == 0)
        return FALSE;
    if (message[0] > 28)
        message[0] = 28;
    x = 88 - message[0] * 3;
    pix_clear(x - 2, 80, x + message[0] * 6 + 2, 96);
    for (i = 1; i <= message[0]; i++)
        glyph_at(x + (i - 1) * 6, 11, message[i], 6);
    return TRUE;
}

/* ------------------------------------------------------------------ */
/* Wireframe view.  Geometry is worked out in the Mac's 300x256 space,  */
/* each step away halving the size, then scaled into the 176x176 view.  */

static const char offsetX[32] = {0,  -1, 1, -1, 0, 1,  -2, -1, 1, 2, -2, -1, 0,  1,  2, -3,
                                 -2, -1, 1, 2,  3, -3, -2, -1, 0, 1, 2,  3,  -2, -1, 1, 2};
static const char offsetY[32] = {0,  0,  0,  -1, -1, -1, -1, -1, -1, -1, -2, -2, -2, -2, -2, -2,
                                 -2, -2, -2, -2, -2, -3, -3, -3, -3, -3, -3, -3, -3, -3, -3, -3};

static s16 SX(s16 x) { return (s16)(((s32)x * 75) >> 7); }
static s16 SY(s16 y) { return (s16)((y * 11) >> 4); }
static void dline(s16 x0, s16 y0, s16 x1, s16 y1) {
    pix_line(SX(x0), SY(y0), SX(x1), SY(y1));
}
/* x of lateral edge e (in half cells) on plane d */
static s16 PX(s16 e, s16 d) { return 150 + e * (150 >> d); }
static s16 PT(s16 d) { return 128 - (128 >> d); }
static s16 PB(s16 d) { return 128 + (128 >> d); }

/* Face corners: near/far x, and top/bottom at each. */
typedef struct { s16 x0, t0, b0, x1, t1, b1; } Face;

static void GetFace(short location, Face *f) {
    s16 c = offsetX[location], d = -offsetY[location];
    if (!dMask[location]) {
        f->x0 = PX(2 * c - 1, d);
        f->x1 = PX(2 * c + 1, d);
        f->t0 = f->t1 = PT(d);
        f->b0 = f->b1 = PB(d);
    } else {
        s16 e = (c < 0) ? 2 * c + 1 : 2 * c - 1;
        f->x0 = PX(e, d);
        f->x1 = PX(e, d + 1);
        f->t0 = PT(d);
        f->b0 = PB(d);
        f->t1 = PT(d + 1);
        f->b1 = PB(d + 1);
    }
}

static void DrawDungeon2(void);
void DrawDungeon(void) {
    /* not after leaving: a resurrection moves the party to the surface
       part way through the dungeon loop, and the view's buffer is Map */
    if (Party[3] != 1)
        return;
#ifdef PROF
    u16 t0 = TickCount();
    DrawDungeon2();
    phSum[12]++;
    phSum[13] += TickCount() - t0;
#else
    DrawDungeon2();
#endif
}

static void DrawDungeon2(void) { /* $1800 */
    short value;
    if (gTorch < 1) {
        ClearTiles();
        pix_clear(0, 0, 176, 176);
        return;
    }
#ifdef PROF
    u16 pt = TickCount();
#endif
    DrawDungeonBackGround();
#ifdef PROF
    phSum[14] += TickCount() - pt; pt = TickCount();
#endif
    value = DungeonBlock(0);
    if (value < 0 || value > 127)
        goto dungeondrawdone;
    if (value != 0)
        goto chunk3;
    if (DungeonBlock(1) > 127)
        goto chunk2;
    if (DungeonBlock(3) > 127)
        goto chunk2;
    if (DungeonBlock(6) > 127)
        goto chunk2;
    if (DungeonBlock(10) > 127)
        goto chunk2;
    if (DungeonBlock(15) > 127)
        goto chunk2;
    DungeonBlock(21);
chunk2: /* $183A */
    if (DungeonBlock(2) > 127)
        goto chunk3;
    if (DungeonBlock(5) > 127)
        goto chunk3;
    if (DungeonBlock(9) > 127)
        goto chunk3;
    if (DungeonBlock(14) > 127)
        goto chunk3;
    if (DungeonBlock(20) > 127)
        goto chunk3;
    DungeonBlock(27);
chunk3: /* $1862 */
    if (DungeonBlock(4) != 0)
        goto dungeondrawdone;
    if (DungeonBlock(7) > 127)
        goto chunk4;
    if (DungeonBlock(11) > 127)
        goto chunk4;
    if (DungeonBlock(16) > 127)
        goto chunk4;
    DungeonBlock(22);
chunk4: /* $1884 */
    if (DungeonBlock(8) > 127)
        goto chunk5;
    if (DungeonBlock(13) > 127)
        goto chunk5;
    if (DungeonBlock(19) > 127)
        goto chunk5;
    DungeonBlock(26);
chunk5: /* $189E */
    if (DungeonBlock(12) != 0)
        goto dungeondrawdone;
    if (DungeonBlock(17) > 127)
        goto chunk6;
    if (DungeonBlock(23) > 127)
        goto chunk6;
    DungeonBlock(28);
chunk6: /* $18B9 */
    if (DungeonBlock(18) > 127)
        goto chunk7;
    if (DungeonBlock(25) > 127)
        goto chunk7;
chunk7: /* $18CC */
    if (DungeonBlock(24) > 127)
        goto dungeondrawdone;
    DungeonBlock(29);
    DungeonBlock(30);
dungeondrawdone:
#ifdef PROF
    phSum[15] += TickCount() - pt;
#endif
    pix_flush();
    DrawSecretMessage();
    gClipX = 1000;
    gClipY = 1000;
    if (gTorch < 3)
        cell_color(0, 0, 22, 22, 0xE1);    // dim: grey lines
    sDrawnDim = (gTorch < 3);
    sFreshView = TRUE;
    return;
}

short DungeonBlock(short location) { /* $18DE */
    short dx, dy, misc, swap, tile;
    TickCount();
    dx = offsetX[location];
    dy = offsetY[location];
    misc = heading;
    while (misc > 0) {
        misc--;
        swap = dx;
        dx = (-dy);
        dy = swap;
    }
    xs = (xpos + dx) & 0x0F;
    ys = (ypos + dy) & 0x0F;
    if (xs < 0)
        xs += 16;
    if (ys < 0)
        ys += 16;
    tile = GetXYDng(xs, ys);
    if (tile < 128) {
        if ((tile & 0x10) != 0)
            DrawLadder(location, 0);
        if ((tile & 0x20) != 0)
            DrawLadder(location, 1);
        if ((tile & 0x40) != 0)
            DrawChest(location);
        return 0;
    }
    if (tile < 0xC0) {
        DrawWall(location);
        return 0xFF;
    }
    misc = DrawWall(location);
    misc = DrawWall(misc + 32);
    if (misc == 0x20)
        return 1;
    return 0xFF;
}

short DrawWall(short location) { /* $19B4 */
    Face f;
    if (location > 31) {
        DrawDoor(location - 32);
        return location;
    }
    GetFace(location, &f);
    dline(f.x0, f.t0, f.x1, f.t1);
    dline(f.x0, f.b0, f.x1, f.b1);
    dline(f.x0, f.t0, f.x0, f.b0);
    dline(f.x1, f.t1, f.x1, f.b1);
    return location;
}

void DrawDoor(short location) {
    Face f;
    s16 xa, xb, ba, bb, ta, tb;
    GetFace(location, &f);
    xa = f.x0 + (f.x1 - f.x0) / 4;
    xb = f.x0 + (f.x1 - f.x0) * 3 / 4;
    ba = f.b0 + (f.b1 - f.b0) / 4;
    bb = f.b0 + (f.b1 - f.b0) * 3 / 4;
    ta = f.t0 + (f.t1 - f.t0) / 4;
    tb = f.t0 + (f.t1 - f.t0) * 3 / 4;
    ta = ta + (ba - ta) * 3 / 8;
    tb = tb + (bb - tb) * 3 / 8;
    dline(xa, ba, xa, ta);
    dline(xa, ta, xb, tb);
    dline(xb, tb, xb, bb);
}

/* chest/ladder positions (Mac half-size coordinates) */
static const short chL[21]={112,  0,264, 56,131,226,  0, 75,207,272, 66,103,141,188,226, 28, 75,113,179,216,254};
static const short chT[21]={208,208,208,168,168,168,168,168,168,168,148,148,148,148,148,148,148,148,148,148,148};
static const short chR[21]={186, 36,300, 74,169,244, 18, 93,225,300, 74,112,159,197,234, 46, 84,121,187,225,272};
static const short chB[21]={240,240,240,184,184,184,184,184,184,184,156,156,156,156,156,156,156,156,156,156,156};

void DrawChest(short location) { /* $1A5A */
    s16 l, t, r, b, lid;
    if (location > 20)
        return;
    l = chL[location];
    t = chT[location];
    r = chR[location];
    b = chB[location];
    lid = t + (b - t) / 3;
    dline(l, t, r, t);
    dline(l, b, r, b);
    dline(l, t, l, b);
    dline(r, t, r, b);
    dline(l, lid, r, lid);
}

void DrawLadder(short location, short direction) { /* $1AAB */
    s16 l, t, r, b, w, y, step;
    if (location > 20)
        return;
    l = chL[location];
    r = chR[location];
    b = chB[location];
    t = b - (b - chT[location]) * 3 / 2;
    if (direction == 0) {    // up through the ceiling
        s16 sw = 256 - b;
        b = 256 - t;
        t = sw;
    }
    w = (r - l) / 4;
    l += w;
    r -= w;
    // the hole
    y = direction ? b : t;
    dline(l - w, y, r + w, y);
    // rails and rungs
    if (direction) {
        t = PT(-offsetY[location] ) + (b - PT(-offsetY[location])) / 3;
    } else {
        b = PB(-offsetY[location]) - (PB(-offsetY[location]) - t) / 3;
    }
    dline(l, t, l, b);
    dline(r, t, r, b);
    step = (b - t) / 4;
    if (step < 2)
        step = 2;
    for (y = t + step; y < b; y += step)
        dline(l, y, r, y);
}

void DrawDungeonBackGround(void) {
    if (gMapMode)
        map_bitmap_mode();
    /* the lines go into a RAM copy of the view, then to the screen in one
       go: Map, the outdoor map, is free while in a dungeon (it was saved on
       entry and is restored on exit, and combat loads its own) */
    pix_target(Map);
    cell_color(0, 0, 22, 22, 0xF1);
    gClipX = 175;
    gClipY = 175;
}

void GetDungeonGraphics(void) {
}

void DisposeDungeonGraphics(void) {
}
