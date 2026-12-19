#include "u3.h"
// A lot of miscellaneous Ultima routines


unsigned char           Map[4096];
static unsigned char    pushMap[4096 + 256 + 5];
static Boolean          sPushed;
const char              MonTypes[14] = {24,23,25,20,26,27,13,28,22,14,15,29,30,24};
const char              MonBegin[13] = {4,4,4,4,4,4,0,4,4,0,0,4,4};

// ----------------------------------------------------------------------
// Local prototypes

short Clerical(short rosNum, short cost);
void EatFood(short member, short amount);
void GetMonsterDir(short monNum);
void MoonGateUpdate(void);
void HandleMoonStep(void);
short ShrineRace(short race);
void SpellNoize(short opnum);
void WeaponList(short lastitem);
void ArmourList(short lastitem);
Boolean GuildPay(short rosNum, short cost);
void GuildGive(short rosNum, short item, short amount);

// ----------------------------------------------------------------------

void GetDirection(short mode) {   // $7D73? mode=1 means accept space (combat)
    short dirgot, direct, oldMouseState;
    dirgot = 0;
    oldMouseState = gMouseState;
    gMouseState = 3;
    while (dirgot == 0) {
        if (gDone == 1)
            dirgot = 1;
        direct = WaitKeyMouse();
        if (direct == '4')
            direct = 28;
        if (direct == '6')
            direct = 29;
        if (direct == '8')
            direct = 30;
        if (direct == '2')
            direct = 31;
        Boolean allowDiagonal = (!PREF_NODIAGONALS);
        switch (direct) {
            case '1':
                if (allowDiagonal) {
                    dirgot = 1;
                    xs = xpos - 1;
                    ys = ypos + 1;
                    dx = -1;
                    dy = 1;
                    UPrintMessage(250);
                }
                break;
            case '3':
                if (allowDiagonal) {
                    dirgot = 1;
                    xs = xpos + 1;
                    ys = ypos + 1;
                    dx = 1;
                    dy = 1;
                    UPrintMessage(251);
                }
                break;
            case '7':
                if (allowDiagonal) {
                    dirgot = 1;
                    xs = xpos - 1;
                    ys = ypos - 1;
                    dx = -1;
                    dy = -1;
                    UPrintMessage(252);
                }
                break;
            case '9':
                if (allowDiagonal) {
                    dirgot = 1;
                    xs = xpos + 1;
                    ys = ypos - 1;
                    dx = 1;
                    dy = -1;
                    UPrintMessage(253);
                }
                break;
            case 28:
                dirgot = 1;
                xs = xpos - 1;
                ys = ypos;
                dx = -1;
                dy = 0;
                UPrintMessage(27);
                break;
            case 29:
                dirgot = 1;
                xs = xpos + 1;
                ys = ypos;
                dx = 1;
                dy = 0;
                UPrintMessage(26);
                break;
            case 30:
                dirgot = 1;
                xs = xpos;
                ys = ypos - 1;
                dx = 0;
                dy = -1;
                UPrintMessage(24);
                break;
            case 31:
                dirgot = 1;
                xs = xpos;
                ys = ypos + 1;
                dx = 0;
                dy = 1;
                UPrintMessage(25);
                break;
            case ' ':
                if (mode == 1) {
                    dirgot = 1;
                    xs = xpos;
                    ys = ypos;
                    dx = 0;
                    dy = 0;
                    UPrintMessage(173);
                    break;
                }
            default: break;
        }
    }
    gMouseState = oldMouseState;
}

static void LoadRes(const RomRes *r, void *dst, u16 off, u16 len) {
    rom_read(r->bank, r->addr + off, dst, len);
}

/* id 0 = the original tables from ROM.  (The current Moon/Location
   tables live in RAM and are written to disk by save_game.) */
void GetMiscStuff(short id) {
    if (id != 0)
        return;
    LoadRes(&resMISC[0], MoonXTable, 0, 8);
    LoadRes(&resMISC[0], MoonYTable, 8, 8);
    LoadRes(&resMISC[1], careerTable, 0, 12);
    LoadRes(&resMISC[2], wpnUseTable, 0, 12);
    LoadRes(&resMISC[3], armUseTable, 0, 12);
    LoadRes(&resMISC[4], LocationX, 0, 20);
    LoadRes(&resMISC[4], LocationY, 32, 20);
    LoadRes(&resMISC[5], Experience, 0, 17);
}

void PutMiscStuff(void) {
}

unsigned char ValidMonsterDir(short tile, short montype) { /* $7C0C */
    if (montype > 0x28 && montype < 0x40) {   // pirate/sea monster
        return (tile == 0) ? 0 : 255;
    } else {
        if (tile == 4 || tile == 8 || tile == 12 || tile == 32)
            return 0;
        else
            return 255;
    }
}

void GetMonsterDir(short monNum) { /* $7C37 */
    if (Party[3] != 0) {
        zp[0xF5] = xpos - Monsters[monNum + XMON];
        dx = GetHeading(zp[0xF5]);
        xs = MapConstrain(dx + Monsters[monNum + XMON]);
        zp[0xF6] = ypos - Monsters[monNum + YMON];
        dy = GetHeading(zp[0xF6]);
        ys = MapConstrain(dy + Monsters[monNum + YMON]);
    } else {
        zp[0xF5] = xpos - Monsters[monNum + XMON];
        dx = GetHeading(zp[0xF5] * 4);
        xs = MapConstrain(dx + Monsters[monNum + XMON]);
        zp[0xF6] = ypos - Monsters[monNum + YMON];
        dy = GetHeading(zp[0xF6] * 4);
        ys = MapConstrain(dy + Monsters[monNum + YMON]);
    }
    zp[0xFB] = Absolute(zp[0xF5]);
    zp[0xFB] += Absolute(zp[0xF6]);
}

void ShowMonsterList(void) {
}

short MonsterHere(short x, short y) { /* $7CA4 */
    short count;
    count = 32;
monhere:
    count--;
    if (count < 0) {
        return 255;
    }
    if (Monsters[count] == 0)
        goto monhere;
    if (Monsters[count + XMON] == x && Monsters[count + YMON] == y)
        return count;
    goto monhere;
}

char GetHeading(short value) { /* $7DFC */
    if (value == 0)
        return 0;
    if (value < 0)
        return -1;
    if (value > 127)
        return -1;
    return 1;
}

short Absolute(short value) { /* $7E0D */
    if (value > 127)
        value = (255 - value) + 1;
    if (value < 0)
        value = (-value);
    return value;
}

short GetXY(short x, short y) { /* $7E18 */
    return TileArray[y * 11 + x];
}

void PutXY(short a, short x, short y) {
    TileArray[y * 11 + x] = a;
}

void AddExp(short chnum, short amount) { /* $7091 */
    short rosNum, experience;
    rosNum = Party[6 + chnum];
    experience = (Player[rosNum][30] * 100) + Player[rosNum][31];
    int oldLvl = (experience / 100);
    experience += amount;
    if (experience > 9899)
        experience = 9899;
    int newLvl = (experience / 100);
    if (oldLvl < newLvl)
        PlaySfx(SFX_EXPLEVELUP);
    Player[rosNum][30] = experience / 100;
    Player[rosNum][31] = experience - (Player[rosNum][30] * 100);
    ShowChars(false);
}

Boolean AddGold(short rosNum, short gold, short overflow) { /* $70BB */
    short presentGold;
    Boolean retVal;

    retVal = TRUE;
    presentGold = ((Player[rosNum][35]) * 256) + Player[rosNum][36];
    gold += presentGold;
    if (gold > 9999) {
        if (overflow == FALSE)
            return FALSE;
        retVal = FALSE;
        gold = 9999;
    }
    Player[rosNum][35] = gold / 256;
    Player[rosNum][36] = gold - (Player[rosNum][35] * 256);
    return retVal;
}

void AddItem(short rosNum, short item, short amount) { /* $7145 */
    Player[rosNum][item] += amount;
    if (Player[rosNum][item] > 99)
        Player[rosNum][item] = 99;
}

Boolean StealDisarmFail(short rosNum) { /* $75CF - result TRUE = failed */
    short classType, factor;
    Boolean result;
    factor = Player[rosNum][19];
    classType = Player[rosNum][23];
    if (classType == careerTable[3])
        factor += 0x80;    // thief
    // Barbarian, Illusionist, Ranger
    if (classType == careerTable[5] || classType == careerTable[7] || classType == careerTable[10])
        factor += 0x40;

    // Alchemists now get steal&disarm bonus also. Apple II version does not.
    if (classType == careerTable[9])
        factor += 0x40;

    result = FALSE;
    if (RandNum(0, 255) > factor)
        result = TRUE;
    return result;
}

void IncMoves(void) { /* $3AF */
    Party[11] += Party[2];
    if (Party[11] > 99) {
        Party[11] -= 100;
        Party[12]++;
        if (Party[12] > 99) {
            Party[12] -= 100;
            Party[13]++;
            if (Party[13] > 99) {
                Party[13] -= 100;
                Party[14]++;
                if (Party[14] > 99) {
                    Party[11] = Party[12] = Party[13] = Party[14] = 99;
                }
            }
        }
    }
}

void GetDemoRsrc(void) {
    LoadRes(&resDEMO[0], TileArray, 1024, 127);
}

void OpenRstr(void) {
}

/* Roster/party: the live arrays are what gets saved (see u3save.c). */
void GetRoster(void) {
    short player;
    if (gHaveSave)
        return;
    for (player = 0; player < 20; player++)
        LoadRes(&resROST[0], Player[player + 1], player * 64, 64);
}

void PutRoster(void) {
}

void GetParty(void) {
    if (!gHaveSave)
        LoadRes(&resPRTY[0], Party + 1, 0, 64);
    xpos = Party[4];
    ypos = Party[5];
}

void PutParty(void) {
    if (Party[3] == 0)
        save_note_party();
}

void ResetSosaria(void) {
    gSosFromSave = FALSE;
}

void GetSosaria(void) {
    LoadUltimaMap(BASERES + 19);
    BlockExodus();
}

void BlockExodus(void) {
    if (Party[3] != 0 || gUpdateWhere != 3)
        return;    // if not Sosaria
    if (GetXYVal(0x0A, 0x35) == 0x1C && GetXYVal(0x0B, 0x36) == 0x00 && GetXYVal(0x0C, 0x35) == 0x10) {
        if (PREF_NODIAGONALS) {
            PutXYVal(0x84, 0x09, 0x35);
            PutXYVal(0x84, 0x0B, 0x35);
        } else {
            PutXYVal(0x10, 0x09, 0x35);
            PutXYVal(0x10, 0x0B, 0x35);
        }
    }
}

/* Writes the whole game (Sosaria map included) to disk. */
void PutSosaria(void) {
    if (Party[3] != 0)
        return;
    save_game(TRUE);
}

void LoadUltimaMap(short resid) {
    u16 mapLength;
    const RomRes *r;

    gCurMapID = resid;
    if (resid > 411 && resid < 419) {
        LoadRes(&resMAPS[resid - 400], Dungeon, 0, 2048);
    } else {
        if (resid == BASERES + 19 && gSosFromSave && save_load_sosaria()) {
            // map, whirlpool and monsters came from disk
        } else {
            u8 sz;
            short id = (resid == BASERES + 19) ? BASERES + 20 : resid;
            r = &resMAPS[id - 400];
            sz = rom_byte(r->bank, r->addr);
            gCurMapSize = sz ? sz : 256;
            if (gCurMapSize > 64)
                gCurMapSize = 64;
            mapLength = gCurMapSize * gCurMapSize;
            LoadRes(r, Map, 1, mapLength);
            LoadRes(&resMONS[id - 400], Monsters, 0, 256);
            if (resid == BASERES + 19) {
                WhirlX = rom_byte(r->bank, r->addr + mapLength + 1);
                WhirlY = rom_byte(r->bank, r->addr + mapLength + 2);
                WhirlDX = rom_byte(r->bank, r->addr + mapLength + 3);
                WhirlDY = rom_byte(r->bank, r->addr + mapLength + 4);
            }
        }
    }
    if (resid < 419 || resid == 421)
        LoadRes(&resTLKS[resid - 400], Talk, 0, 256);
}

void PushSosaria(void) {
    u16 mapLength = gCurMapSize * gCurMapSize;

    pushMap[0] = (unsigned char)gCurMapSize;
    memcpy(pushMap + 1, Map, mapLength);
    memcpy(pushMap + 1 + mapLength, Monsters, 256);
    pushMap[mapLength + 257] = (unsigned char)(WhirlX & 0xFF);
    pushMap[mapLength + 258] = (unsigned char)(WhirlY & 0xFF);
    pushMap[mapLength + 259] = (unsigned char)(WhirlDX & 0xFF);
    pushMap[mapLength + 260] = (unsigned char)(WhirlDY & 0xFF);
    sPushed = TRUE;
}

void PullSosaria(void) {
    u16 mapLength;

    if (!sPushed) {   // was never pushed!
        GetSosaria();
    } else {
        gCurMapSize = pushMap[0];
        mapLength = gCurMapSize * gCurMapSize;
        memcpy(Map, pushMap + 1, mapLength);
        memcpy(Monsters, pushMap + 1 + mapLength, 256);
        WhirlX = pushMap[mapLength + 257];
        WhirlY = pushMap[mapLength + 258];
        WhirlDX = (char)pushMap[mapLength + 259];
        WhirlDY = (char)pushMap[mapLength + 260];
        sPushed = FALSE;
        gCurMapID = BASERES + 19;
    }

    // If Exodus has been defeated, make land creatures placid.
    if (Party[16] == 1) {
        int i;
        for (i = 0; i < 32; i++) {
            if (Monsters[i] >= 0x40)
                Monsters[i + HPMON] = 0x40;
        }
    }
}

unsigned char GetXYVal(int x, int y) {
    unsigned char value;
    gMapOffset = (MapConstrain(y) * gCurMapSize);
    gMapOffset += MapConstrain(x);
    value = Map[gMapOffset];
    if (Party[3] != 0) {
        if (x < 0 || x >= gCurMapSize || y < 0 || y >= gCurMapSize)
            value = 0x04;
    }
    return value;
}

void PutXYVal(unsigned short value, unsigned short x, unsigned short y) {
    gMapOffset = (MapConstrain(y) * gCurMapSize);
    gMapOffset += MapConstrain(x);
    Map[gMapOffset] = value;
}

void Shrine(short chnum) { /* $9400 */
    short shtype = xpos & 0x03;
    short voiceTile=0;    // correspond to class which ability is most apropos for
    short rosNum, maxval, statnum=0, race, key=0, gold;
    short shMax[22] = {75, 75, 99, 75, 25, 75, 99, 75, 50, 99, 75, 50, 75, 99, 75, 75, 75, 50, 75, 99};
    rosNum = Party[6 + chnum];
    Str255 attributeName;

    ImageDisplay(7, TRUE);

    GetPascalStringFromArrayByIndex(attributeName, STR_MESSAGES, 173 + shtype);
    //GetIndString(attributeName, BASERES+12, 174+shtype);
    Boolean classic = PREF_CLASSICAPPEARANCE;
    if (classic) {
        UPrintMessage(235);
        for (key = 0; key < ((16 - attributeName[0]) / 2); key++) {
            UPrintWin("\001" " ");
        }
        UPrintWin(attributeName);
        UPrintWin("\002" "\n\n");
    }

    Str255 msg;
    GetPascalStringFromArrayByIndex(gString, STR_MESSAGES, 258);
    //GetIndString(gString, BASERES+12, 259);
    BlockMove(gString, msg, gString[0] + 1);
    BlockMove(attributeName + 1, gString + gString[0] + 1, attributeName[0] + 1);
    gString[0] += attributeName[0];
    RewrapString(gString, false);
    gString[++gString[0]] = '\n';
    gString[++gString[0]] = '\n';
    if (!classic)
        UPrintWin(gString);

    race = Player[rosNum][22];
    switch (shtype) {
        case 0:
            maxval = shMax[ShrineRace(race)];
            statnum = 18;
            voiceTile = 20;
            break;
        case 1:
            maxval = shMax[ShrineRace(race) + 5];
            statnum = 19;
            voiceTile = 23;
            break;
        case 2:
            maxval = shMax[ShrineRace(race) + 15];
            statnum = 20;
            voiceTile = 22;
            break;
        case 3:
            maxval = shMax[ShrineRace(race) + 10];
            statnum = 21;
            voiceTile = 21;
            break;
    }

    Speech(gString, voiceTile);
    UPrintMessage(178);
    while ((key < '0' || key > '9') && (gDone == FALSE)) {
        GetKeyMouse(0);
        key = gKeyPress;
    }
    UPrintChar(key, tx, ty);
    key -= '0';
    if (key == 0) {
        UPrintMessage(179);
        ImageGoAway();
        return;
    }
    gold = ((Player[rosNum][35]) * 256) + Player[rosNum][36];
    if (gold - (key * 100) < 0) {
        UPrintMessage(180);
        PlaySfx(SFX_ERROR1);
        ImageGoAway();
        return;
    }
    gold -= (key * 100);
    Player[rosNum][35] = gold / 256;
    Player[rosNum][36] = gold - (Player[rosNum][35] * 256);
    UPrintMessage(181);
    InverseChar(chnum - 1);
    InverseTiles();
    PlaySfx(SFX_SHRINE);    // was 0xF0
    InverseTiles();
    InverseChar(chnum - 1);
    if (statnum>0) {
        Player[rosNum][statnum] += key;
        if (Player[rosNum][statnum] > 99)
            Player[rosNum][statnum] = 99;
        if ((Player[rosNum][statnum] > maxval) && (Party[16] == 0))
            Player[rosNum][statnum] = maxval;
    }
    ShowChars(TRUE);
    ImageGoAway();
    return;
}

short ShrineRace(short race) {
    short byte, result;
    Str255 tempStr;

    result = 0;
    for (byte = 0; byte < 5; byte++) {
        GetPascalStringFromArrayByIndex(tempStr, STR_RACES, byte);
        if (race == tempStr[1])
            result = byte;
    }
    return result;
}

void FinishAll(void) { /* $79DD */
    tx = 0x18;
    ty = 0x17;
    if (Party[1] == 0x14 || Party[1] == 0x16) {
        zp[0xCD] = 255 - zp[0xCD];
        if (zp[0xCD] < 128)
            return;
    }
    if (gTimeNegate != 0) {
        gTimeNegate--;
        return;
    }
    SpawnMonster();
    MoveMonsters();
}

void SpawnUntilFull(void) {
    Boolean foundEmptySpot = true;
    while (foundEmptySpot) {
        foundEmptySpot = false;
        int offset = 31;
        while (!foundEmptySpot && offset >= 0) {
            foundEmptySpot = (Monsters[offset--] == 0);
        }
        if (foundEmptySpot)
            SpawnMonster();
    }
}

void SpawnMonster(void) { /* $7A0C */
    Boolean allFirst;
    long hpmax;
    short offset, type, chnum;
    if (Party[3] != 0)
        return;
    if (RandNum(0, 134) < 128)
        return;
    offset = 32;
spawn:
    offset--;
    if (offset < 0)
        return;
    if (Monsters[offset] != 0)
        goto spawn;
    allFirst = TRUE;
    for (chnum = 0; chnum < 4; chnum++) {   // is everyone hpmax = 150?
        hpmax = Player[Party[chnum + 7]][28] * 256 + Player[Party[chnum + 7]][29];
        if (hpmax > 150)
            allFirst = FALSE;
    }
    type = RandNum(0, 12) & RandNum(0, 12);
    if (allFirst)
        type = RandNum(0, 2);    // then only thiefs/orx/skeletons
    Monsters[offset] = MonTypes[type] * 4;
    Monsters[offset + TILEON] = MonBegin[type];
    Monsters[offset + XMON] = RandNum(0, gCurMapSize - 1);
    if (Monsters[offset + XMON] == xpos) {
        Monsters[offset] = 0;
        goto spawn;
    }
    Monsters[offset + YMON] = RandNum(0, gCurMapSize - 1);
    if (Monsters[offset + YMON] == ypos) {
        Monsters[offset] = 0;
        goto spawn;
    }
    if (GetXYVal(Monsters[offset + XMON], Monsters[offset + YMON]) != Monsters[offset + TILEON]) {
        Monsters[offset] = 0;
        goto spawn;
    }
    Monsters[offset + HPMON] = 0xC0;
    char var = 0;
    if (RandNum(0, 1))
        var = RandNum(1, 2);
    Monsters[offset + VARMON] = var;
    if (Party[16] != 0 && Monsters[offset] != 0x3C)
        Monsters[offset + HPMON] = 0x40;
    PutXYVal(Monsters[offset], Monsters[offset + XMON], Monsters[offset + YMON]);
}

void MoveMonsters(void) { /* $7A81 */
    short offset, value, expnum1, expnum2;
    offset = 32;
movemon: /* $7A85 */
    TickCount();    /* keep the keyboard polled during the monster pass */
    offset--;
    if (offset < 0)
        return;
    if (Monsters[offset] == 0)
        goto movemon;
    if (Party[3] == 0 && Party[16] == 0) {    // Player hasn't beaten Exodus.
    moveoutside:
        GetMonsterDir(offset);
        if (xpos == xs && ypos == ys) {
            AttackCode(offset);
            return;
        }
    move7AAA:
        // check if this is a valid place for the monster to walk on.
        value = ValidMonsterDir(GetXYVal(xs, ys), Monsters[offset]);
        if (value == 0 && MonsterHere(xs, ys) != 255)
            value = 255;
        if (value != 0) {
            xs = Monsters[offset + XMON];
            value = ValidMonsterDir(GetXYVal(xs, ys), Monsters[offset]);
            if (value == 0 && MonsterHere(xs, ys) != 255)
                value = 255;
            if (value != 0) {
                xs = MapConstrain(Monsters[offset + XMON] + dx);
                ys = MapConstrain(Monsters[offset + YMON]);    // no +dy!?
                value = ValidMonsterDir(GetXYVal(xs, ys), Monsters[offset]);
                if (value == 0 && MonsterHere(xs, ys) != 255)
                    value = 255;
                if (value != 0) {
                    if (Monsters[offset] == 0x3C || Monsters[offset] == 0x74)
                        goto moveshoot;
                    goto movemon;
                }
            }
        }
        if (xpos == xs && ypos == ys)
            goto movemon;
        PutXYVal(Monsters[offset + TILEON], Monsters[offset + XMON], Monsters[offset + YMON]);
        Monsters[offset + XMON] = xs;
        Monsters[offset + YMON] = ys;
        Monsters[offset + TILEON] = GetXYVal(Monsters[offset + XMON], Monsters[offset + YMON]);
        unsigned char monsterTile = Monsters[offset];
        if (Monsters[offset + VARMON]) {
            monsterTile += Monsters[offset + VARMON];
        }
        PutXYVal(monsterTile, Monsters[offset + XMON], Monsters[offset + YMON]);
        //PutXYVal(Monsters[offset],Monsters[offset+XMON],Monsters[offset+YMON]);
        if (Monsters[offset] == 0x3C || Monsters[offset] == 0x74)
            goto moveshoot;
        goto movemon;
    moveshoot: /* $7B36 */
        if (RandNum(0, 255) > 127)
            goto movemon;
        GetMonsterDir(offset);
        xs = 5 - zp[0xF5];
        if (xs > 10 || xs < 0)
            goto movemon;
        ys = 5 - zp[0xF6];
        if (ys > 10 || ys < 0)
            goto movemon;
        DrawMap(xpos, ypos);
        PlaySfx(SFX_SHOOT);    // was 0xEA
        zp[0xFB] = 3;
    moveshoot2: /* $7B60 */
        xs += dx;
        if (xs > 10 || xs < 0)
            goto movemon;
        ys += dy;
        if (ys > 10 || ys < 0)
            goto movemon;
        value = GetXY(xs, ys);
        if (value == 0x08 || value == 0x46 || value == 0x48)
            goto movemon;
        gBallTileBackground = value;
        PutXY(0x7A, xs, ys);
        DrawTiles();
        DrawMapPause();
        PutXY(value, xs, ys);
        if (xs == 5 && ys == 5) {
            BombTrap();
            goto movemon;
        }
        zp[0xFB]--;
        if (zp[0xFB] > 0)
            goto moveshoot2;
        goto movemon;
    } else {
        value = Monsters[offset + 128];
        value = value & 0xC0;
        if (value == 0)
            goto movemon;
        if (value == 0x40) {
            if (RandNum(0, 255) < 128)
                goto movemon;
            xs = MapConstrain(Monsters[offset + XMON] + GetHeading(RandNum(0, 255)));
            if (xs == 0)
                goto movemon;
            ys = MapConstrain(Monsters[offset + YMON] + GetHeading(RandNum(0, 255)));
            if (ys == 0)
                goto movemon;

            // Sosaria, and user has already defeated Exodus.  Handle monsters running into one another.
            if (Party[16] != 0 && Party[3] == 0) {
                value = GetXYVal(xs, ys);
                if (value > 0x27) {
                    value = MonsterHere(xs, ys);
                    if (value != 255 && Monsters[offset] != Monsters[value]) {
                        if (xs > (xpos - 6) && ys > (ypos - 6) && xs < (xpos + 6) && ys < (ypos + 6)) {
                            gBallTileBackground = Monsters[value + TILEON] / 2;
                            PutXYVal(0xF4, xs, ys);
                            DrawMap(xpos, ypos);
                            PlaySfx(SFX_HIT);    // was 0xF7
                            PutXYVal(Monsters[value], xs, ys);
                            DrawMap(xpos, ypos);
                        }
                        expnum1 = (Experience[Monsters[offset] / 4 & 0x0F]);
                        expnum2 = (Experience[Monsters[value] / 4 & 0x0F]);
                        if (expnum1 >= expnum2) {
                            Monsters[value] = 0;
                            PutXYVal(Monsters[value + TILEON], xs, ys);
                            DrawMap(xpos, ypos);
                        }
                    }
                }
            }

            goto move7AAA;
        }
        if (value == 0x80) {
            GetMonsterDir(offset);
            goto move7AAA;
        }
        if (value != 0x40 && value != 0x80)
            goto moveoutside;
    }
}

void Routine6E6B(void) {
    if (!gDone) {
        xpos = zp[0xE3];
        ypos = zp[0xE4];
        Party[3] = 0;    // back to surface
        gSongCurrent = gSongNext = 0;
        if (!gResurrect)
            UPrintMessage(182);
        //      UPrintWin("\017" "PLEASE WAIT...\n");
        Party[4] = xpos;
        Party[5] = ypos;
        if (PREF_AUTOSAVE) {
            GetSosaria();
            PutRoster();
            PutParty();
            PutSosaria();
        } else
            PullSosaria();

        gUpdateWhere = 3;
        gSongNext = 1;
        ShowWind();
    }
}

void Routine6E35(void) {
    short temp;
    IncMoves();
    MoonGateUpdate();
    if (Party[3] == 1) {
        DrawDungeon();
        DungeonStart(1);
        return;
    }
    /* if $E2=#$80 (combat?), see $6E5C.  Apparently unneccessary
       code, since the combat routines never touch this area while in effect. */
    if (Party[3] > 1) { /* Town or castle, IOW */
        if (xpos == 0 || ypos == 0) {
            Routine6E6B();
        }
    }
    PH_END(9);
    AgeChars();
    PH_END(10);
    ShowChars(false);
    PH_END(11);
    temp = GetXYVal(xpos, ypos);
    if (temp == 136)
        HandleMoonStep();
    if (temp == 48)
        GoWhirlPool();
    if (ExodusCastle() == 0) {
        gTimeNegate = 0;
        xs = RandNum(0, 11);
        ys = RandNum(0, 11);
        gBallTileBackground = GetXYTile(xs, ys);
        if (xs == 5 && ys == 5) {
            PutXYTile(0x7A, xs, ys);
            DrawTiles();
            DrawMapPause();
            BombTrap();
            DrawMap(xpos, ypos);
        } else {
            if (gBallTileBackground == 0x10) {
                PutXYTile(0x7A, xs, ys);
                DrawTiles();
                PlaySfx(SFX_HIT);    // was 0xF7
                DrawMap(xpos, ypos);
            }
        }
    }
    FinishAll();
}

void AgeChars(void) { /* $7470 */
    int x, rosNum, temp;
    char cType;
    if (Party[3] > 0) {
        gTime[0]--;
        if (gTime[0] > 0)
            return;
        gTime[0] = 4;
    }
    gTime[1]--;
    if (gTime[1] < 0)
        gTime[1] = 9;
    for (x = 3; x >= 0; x--) {
        rosNum = Party[x + 7];
        cType = Player[rosNum][23];

        // Wizard, full Int
        if (cType == careerTable[2]) {
            if (Player[rosNum][25] < Player[rosNum][20])
                Player[rosNum][25]++;
        }

        // Cleric, full Wis
        if (cType == careerTable[1]) {
            if (Player[rosNum][25] < Player[rosNum][21])
                Player[rosNum][25]++;
        }

        // Lark Druid Alchemist, half Int
        if ((cType == careerTable[6]) || (cType == careerTable[8]) || (cType == careerTable[9])) {
            if (Player[rosNum][25] < (Player[rosNum][20] / 2))
                Player[rosNum][25]++;
        }

        // Paladin Illusionist Druid, half Wis
        if ((cType == careerTable[4]) || (cType == careerTable[7]) || (cType == careerTable[8])) {
            if (Player[rosNum][25] < (Player[rosNum][21] / 2))
                Player[rosNum][25]++;
        }

        // Ranger lesser of half Wis or half Int
        if (cType == careerTable[10]) {
            temp = Player[rosNum][25];
            if ((temp < (Player[rosNum][20] / 2)) && (temp < (Player[rosNum][21] / 2))) {
                Player[rosNum][25]++;
            }
        }
        temp = Player[rosNum][17];
        if ((temp == 'D') || (temp == 'A') || (temp == 0)) {
        } else {
            EatFood(x, 10);
            if (Player[rosNum][17] == 'P') {
                HPSubtract(rosNum, 1);
                InverseChar(x);
                if (!gDone)
                    UPrintMessage(183);
                InverseChar(x);
            }
            if (gTime[1] == 0)
                HPAdd(rosNum, 1);
        }
    }
    ShowChars(false);
}

void EatFood(short member, short amount) { /* member = 0-3 $761D */
    short rosNum;
    rosNum = Party[7 + member];
    Player[rosNum][34] -= amount;
    if (Player[rosNum][34] > 127) {
        Player[rosNum][34] -= 157;
        Player[rosNum][33] -= 1;
        if (Player[rosNum][33] > 127) {
            Player[rosNum][33] -= 157;
            Player[rosNum][32] -= 1;
            if (Player[rosNum][32] > 127) {
                Player[rosNum][32] = Player[rosNum][33] = Player[rosNum][34] = 0;
                UPrintMessage(184);
                InverseChar(member);
                PlaySfx(SFX_HIT);    // was 0xF7
                InverseChar(member);
                HPSubtract(rosNum, 5);
            }
        }
    }
}

void MoonGateUpdate(void) { /* $6F5D */
    if (Party[3] != 0)
        return; /* only if on surface! */
    gMoon[0]--;
    if (gMoon[0] < 1) {
        gMoon[0] = 12;
        gMoonDisp[0]++;
        if (gMoonDisp[0] > '7')
            gMoonDisp[0] = '0';
    }
    gMoon[1]--;
    if (gMoon[1] < 1) {
        gMoon[1] = 4;
        gMoonDisp[1]++;
        if (gMoonDisp[1] > '7')
            gMoonDisp[1] = '0';
    }
    DrawMoonGateStuff();
}

void DrawMoonGateStuff(void) {
    if (PREF_CLASSICAPPEARANCE) {
        UPrint("\001" "(", 9, 0);
        UPrintChar(gMoonDisp[0], tx, ty);
        UPrint("\002" ")(", 11, 0);
        UPrintChar(gMoonDisp[1], tx, ty);
        UPrint("\001" ")", 14, 0);
        DrawFramePiece(12, 8, 0);
        DrawFramePiece(13, 15, 0);
    }
    if (Party[3] != 0)
        return;
    if ((gMoonDisp[0] == '0') && (gMoonDisp[1] == '0')) {
        PutXYVal(24, LocationX[8], LocationY[8]);
    }    // Towne (Dawn)
    else if (GetXYVal(LocationX[8], LocationY[8]) == 24) {
        PutXYVal(12, LocationX[8], LocationY[8]);
    }    // or forest
    short x;
    for (x = 0; x < 8; x++) {
        PutXYVal(4, MoonXTable[x], MoonYTable[x]);
    }
    x = gMoonDisp[0] - '0';
    PutXYVal(136, MoonXTable[x], MoonYTable[x]);    // put Moongate
}

void HandleMoonStep(void) { /* $7961 */
    short value;
    int oldx, oldy;

    oldx = xpos;
    oldy = ypos;
    if (Party[3] == 0) {
        value = gMoonDisp[1] - '0';
        xpos = MoonXTable[value];
        ypos = MoonYTable[value];
    } else {
        value = 0;
        while (value != 0x04) {
            xpos = RandNum(0, gCurMapSize - 1);
            ypos = RandNum(0, gCurMapSize - 1);
            value = GetXYVal(xpos, ypos);
        }
    }
    DrawMap(oldx, oldy);
    InverseTiles();
    ForceUpdateMain();
    PlaySfx(SFX_MOONGATE);    // was 0xF1
    InverseTiles();
    DrawMap(xpos, ypos);
    InverseTiles();
    ForceUpdateMain();
    PlaySfx(SFX_MOONGATE);    // was 0xF1
    InverseTiles();
}

void Shop(short shopNum, short chnum) {
    short rosNum, input, gold, opnum;
    Str255 message, spmessage;
    long amount;

    rosNum = Party[6 + chnum];
    switch (shopNum) {
        case 0:
            UPrintMessageRewrapped(185);
        shop0:
            UPrintMessage(186);
            SpeakMessages(186, 0, 20);
            //Speech("\053" "Here friend, have a drink! It costs 7 gold.",20);
            input = UInputNum(tx, ty);
            UPrintWin("\002" "\n\n");
            if (input < 7) {
                UPrintMessageRewrapped(187);
                SpeakMessages(187, 0, 20);
                //Speech("\030" "Leave my shop! You scum!",20);
                PlaySfx(SFX_ERROR1);
                return;
            }
            gold = (Player[rosNum][35] * 256) + Player[rosNum][36];
            if (gold < input) {
                UPrintMessageRewrapped(188);
                SpeakMessages(188, 0, 20);
                //Speech("\037" "What? Can't pay? Out, you scum!",20);
                PlaySfx(SFX_ERROR1);
                return;
            }
            gold -= input;
            Player[rosNum][35] = gold / 256;
            Player[rosNum][36] = gold - (Player[rosNum][35] * 256);
            GetPascalStringFromArrayByIndex(message, STR_PUB, (input / 10));
            if (!PREF_CLASSICAPPEARANCE)
                RewrapString(message, false);
            UPrintWin(message);
            for (opnum = 0; opnum <= message[0]; opnum++) {
                spmessage[opnum] = message[opnum];
                if (message[opnum] > 'z')
                    spmessage[opnum] = ' ';
            }
            Speech(message, 20);
            UPrintMessage(189);
            //Speech("\016" "Another drink?",20);
            input = CursorKey(false);
            if (input > 95)
                input -= 32;
            if (input != 'Y') {
                UPrintWin("\001" "N");
                UPrintMessageRewrapped(190);
                SpeakMessages(190, 0, 20);
                //Speech("\024" "Its been a pleasure!",20);
                return;
            }
            UPrintWin("\001" "Y");
            goto shop0;
            break;
        case 1:
            UPrintMessage(191);
        shop1:
            UPrintMessage(192);
            SpeakMessages(192, 0, 16);
            //Speech("\055" "Rations 1 gold each, how many would you like?",16);
            input = UInputBigNum(tx, ty);
            if (input == 0) {
                UPrintWin("\002" "\n\n");
                return;
            }
            int existingFood = (Player[rosNum][32] * 100) + Player[rosNum][33];
            if (input > (9999 - existingFood)) {
                UPrintMessageRewrapped(260);
                UPrintWin("\002" "\n\n");
                PlaySfx(SFX_ERROR1);
                goto shop1;
            }
            gold = (Player[rosNum][35] * 256) + Player[rosNum][36];
            if (gold < input) {
                UPrintMessageRewrapped(193);
                SpeakMessages(193, 0, 16);
                //Speech("\037" "What? Can't pay? Out, you scum!",16);
                PlaySfx(SFX_ERROR1);
                return;
            }
            gold -= input;
            Player[rosNum][35] = gold / 256;
            Player[rosNum][36] = gold - (Player[rosNum][35] * 256);
            existingFood += input;
            Player[rosNum][32] = existingFood / 100;
            Player[rosNum][33] = existingFood - (Player[rosNum][32] * 100);
            ShowChars(false);
            UPrintMessageRewrapped(194);
            SpeakMessages(194, 0, 16);
            //Speech("\031" "Thank you, anything else?",16);
            input = CursorKey(false);
            if (input > 95)
                input -= 32;
            if (input != 'Y') {
                UPrintWin("\003" "N\n\n");
                UPrintMessageRewrapped(195);
                SpeakMessages(195, 0, 16);
                //Speech("\026" "Very well, come again!",16);
                return;
            }
            UPrintWin("\003" "Y\n\n");
            goto shop1;
            break;
        case 2:
            UPrintMessage(196);
            UPrintMessage(197);
            SpeakMessages(197, 0, 9);
            //Speech("\013" "Your needs?",9);
            input = 0;
            while ((input < '0' || input > '4') && input != ' ') {
                input = CursorKey(false);
            }
            if (input == ' ') {
                input = 0;
            } else {
                input -= '0';
            }
            switch (input) {
                case 0: UPrintWin("\002" "0\n"); break;
                case 1:
                    UPrintMessage(198);
                    SpeakMessages(198, 0, 9);
                    //Speech("\054" "A curing will cost 100 gold.  Wilt thou pay?",9);
                    if (Clerical(rosNum, 100) == 0) {
                        UPrintMessage(199);
                        opnum = GetChar();
                        UPrintWin("\001" "\n");
                        if (opnum >= 1 && opnum <= 4) {
                            SpellNoize(opnum - 1);
                            if (Player[Party[6 + opnum]][17] == 'P')
                                Player[Party[6 + opnum]][17] = 'G';
                        } else {
                            PlaySfx(SFX_BUMP);
                        }    // was 0xE7
                    }
                    break;
                case 2:
                    UPrintMessage(200);
                    SpeakMessages(200, 0, 9);
                    //Speech("\047" "Healings cost 200 gold.  Wilt thou pay?",9);
                    if (Clerical(rosNum, 200) == 0) {
                        UPrintMessage(201);
                        opnum = GetChar();
                        UPrintWin("\001" "\n");
                        if (opnum >= 1 && opnum <= 4) {
                            SpellNoize(opnum - 1);
                            Player[Party[6 + opnum]][26] = Player[Party[6 + opnum]][28];
                            Player[Party[6 + opnum]][27] = Player[Party[6 + opnum]][29];
                        } else {
                            PlaySfx(SFX_BUMP);
                        }    // was 0xE7
                    }
                    break;
                case 3:
                    UPrintMessage(202);
                    SpeakMessages(202, 0, 9);
                    //Speech("\054" "Resurrections cost 500 gold.  Wilt thou pay?",9);
                    if (Clerical(rosNum, 500) == 0) {
                        UPrintMessage(203);
                        opnum = GetChar();
                        UPrintWin("\001" "\n");
                        if (opnum >= 1 && opnum <= 4) {
                            SpellNoize(opnum - 1);
                            if (Player[Party[6 + opnum]][17] == 'D')
                                Player[Party[6 + opnum]][17] = 'G';
                        } else {
                            PlaySfx(SFX_BUMP);
                        }    // was 0xE7
                    }
                    break;
                case 4:
                    UPrintMessage(204);
                    SpeakMessages(204, 0, 9);
                    //Speech("\051" "Recallings cost 900 gold.  Wilt thou pay?",9);
                    if (Clerical(rosNum, 900) == 0) {
                        UPrintMessage(205);
                        opnum = GetChar();
                        UPrintWin("\001" "\n");
                        if (opnum >= 1 && opnum <= 4) {
                            SpellNoize(opnum - 1);
                            if (Player[Party[6 + opnum]][17] == 'A')
                                Player[Party[6 + opnum]][17] = 'G';
                        } else {
                            PlaySfx(SFX_BUMP);
                        }    // was 0xE7
                    }
                    break;
            }
            return;
            break;
        case 3:
            opnum = 'I';
            if (Party[4] == 37)
                opnum = 'P';    // x location of party on Sosaria
            UPrintMessage(206);
            SpeakMessages(206, 0, 16);
            //Speech("\034" "Welcome to the weapons shop!",16);
            input = CursorKey(false);
            while (input > 95) {
                input -= 32;
            }
            UPrintChar(input, tx, ty);
            if (input == 'Y')
                WeaponList(opnum);
            UPrintMessage(207);
            SpeakMessages(207, 0, 16);
            //Speech("\014" "Buy or sell?",16);
            input = CursorKey(false);
            while (input > 95) {
                input -= 32;
            }
            UPrintChar(input, tx, ty);
        shop3:
            if (input == 'B') {
                UPrintMessage(208);
                input = CursorKey(false);
                while (input > 95) {
                    input -= 32;
                }
                if (input < 'B' || input >= opnum)
                    goto shop3done;
                UPrintChar(input, tx, ty);
                input -= 'B';
                gold = (Player[rosNum][35] * 256) + Player[rosNum][36];
                GetPascalStringFromArrayByIndex(gString, STR_WEAPONSARMOUR, input + 25);
                StringToNum(gString, &amount);
                if (amount > gold) {
                    UPrintMessageRewrapped(209);
                    SpeakMessages(209, 0, 16);
                    //Speech("\051" "I'm very sorry, but you haven't the gold!",16);
                    return;
                }
                if (Player[rosNum][49 + input] > 98) {
                    UPrintMessageRewrapped(260);
                    UPrintWin("\002" "\n\n");
                    PlaySfx(SFX_ERROR1);
                    input += 'B';
                    goto shop3;
                }
                gold -= amount;
                Player[rosNum][35] = gold / 256;
                Player[rosNum][36] = gold - (Player[rosNum][35] * 256);
                Player[rosNum][49 + input]++;
                if (Player[rosNum][49 + input] > 99)
                    Player[rosNum][49 + input] = 99;
                UPrintMessageRewrapped(210);
                SpeakMessages(210, 0, 16);
                //Speech("\044" "Here you are, may it serve you well!",16);
                input = 'B';
                goto shop3;
            } else {
                UPrintMessage(211);
                input = CursorKey(false);
                while (input > 95) {
                    input -= 32;
                }
                if (input < 'A' || input >= opnum)
                    goto shop3done;
                if (input == 'A') {
                    UPrintWin("\026" "\nYou can't sell hands!\n");
                    goto shop3done;
                }
                UPrintChar(input, tx, ty);
                input -= 'B';
                if (Player[rosNum][49 + input] < 1) {
                    UPrintMessageRewrapped(212);
                    SpeakMessages(212, 0, 16);
                    //Speech("\033" "You don't own one of those!",16);
                    return;
                }
                GetPascalStringFromArrayByIndex(gString, STR_WEAPONSARMOUR, input + 25);
                StringToNum(gString, &amount);
                if (AddGold(rosNum, amount, FALSE)) {
                    Player[rosNum][49 + input]--;
                    if (Player[rosNum][49 + input] < 1 && Player[rosNum][48] == input + 1)
                        Player[rosNum][48] = 0;
                    UPrintMessage(213);
                    SpeakMessages(213, 0, 16);
                    //Speech("\012" "Thank you!",16);
                } else {
                    UPrintMessageRewrapped(214);
                    PlaySfx(SFX_ERROR1);
                    return;
                }
                input = 'S';
                goto shop3;
            }
        shop3done:
            UPrintMessageRewrapped(215);
            SpeakMessages(215, 0, 16);
            //Speech("\031" "Oh well, maybe next time!",16);
            return;
            break;
        case 4:
            opnum = 'F';
            if (Party[4] == 37)
                opnum = 'H';
            UPrintMessage(216);
            SpeakMessages(216, 0, 18);
            //Speech("\032" "Welcome to the armor shop!",18);
            input = CursorKey(false);
            while (input > 95) {
                input -= 32;
            }
            UPrintChar(input, tx, ty);
            if (input == 'Y')
                ArmourList(opnum);
            UPrintMessage(207);
            SpeakMessages(207, 0, 18);
            //Speech("\014" "Buy or sell?",18);
            input = CursorKey(false);
            while (input > 95) {
                input -= 32;
            }
            UPrintChar(input, tx, ty);
        shop4:
            if (input == 'B') {
                UPrintMessage(208);
                input = CursorKey(false);
                while (input > 95) {
                    input -= 32;
                }
                if (input < 'B' || input >= opnum)
                    goto shop4done;
                UPrintChar(input, tx, ty);
                input -= 'B';
                gold = (Player[rosNum][35] * 256) + Player[rosNum][36];
                GetPascalStringFromArrayByIndex(gString, STR_WEAPONSARMOUR, input + 41);
                StringToNum(gString, &amount);
                if (amount > gold) {
                    UPrintMessage(209);
                    SpeakMessages(209, 0, 18);
                    //Speech("\051" "I'm very sorry, but you haven't the gold!",18);
                    return;
                }
                if (Player[rosNum][41 + input] > 98) {
                    UPrintMessageRewrapped(260);
                    UPrintWin("\002" "\n\n");
                    PlaySfx(SFX_ERROR1);
                    input = 'B';
                    goto shop4;
                }
                gold -= amount;
                Player[rosNum][35] = gold / 256;
                Player[rosNum][36] = gold - (Player[rosNum][35] * 256);
                Player[rosNum][41 + input]++;
                if (Player[rosNum][41 + input] > 99)
                    Player[rosNum][41 + input] = 99;
                UPrintMessage(210);
                SpeakMessages(210, 0, 18);
                //Speech("\044" "Here you are, may it serve you well!",18);
                input = 'B';
                goto shop4;
            } else {
                UPrintMessage(211);
                input = CursorKey(false);
                while (input > 95) {
                    input -= 32;
                }
                if (input < 'B' || input >= opnum)
                    goto shop4done;
                UPrintChar(input, tx, ty);
                input -= 'B';
                if (Player[rosNum][41 + input] < 1) {
                    UPrintMessage(212);
                    SpeakMessages(212, 0, 18);
                    //Speech("\033" "You don't own one of those!",18);
                    return;
                }
                GetPascalStringFromArrayByIndex(gString, STR_WEAPONSARMOUR, input + 41);
                StringToNum(gString, &amount);
                if (AddGold(rosNum, amount, FALSE)) {
                    Player[rosNum][41 + input]--;
                    if (Player[rosNum][41 + input] < 1 && Player[rosNum][40] == input + 1)
                        Player[rosNum][40] = 0;
                } else {
                    UPrintMessage(214);
                    PlaySfx(SFX_ERROR1);
                    return;
                }
                UPrintMessage(213);
                SpeakMessages(213, 0, 18);
                //Speech("\012" "Thank you!",18);
                input = 'S';
                goto shop4;
            }
        shop4done:
            UPrintMessageRewrapped(215);
            SpeakMessages(215, 0, 18);
            //Speech("\031" "Oh well, maybe next time.",18);
            return;
            break;
        case 5:
            opnum = 0;
        shop5:
            UPrintMessage(217);
            if (opnum == 0) {
                SpeakMessages(217, 261, 23);
                //Speech("\051" "We have keys, torches, powders, and gems.",23);
                opnum = 1;
            }
        shop5a:
            UPrintMessage(261);
            UPrintMessage(218);
            input = CursorKey(false);
            if (input > 95)
                input -= 32;
            short cost = 0, attrib, qty = 1;
            if (input == 'T') {
                cost = 30;
                attrib = 15;
                qty = 5;
            } else if (input == 'K') {
                cost = 50;
                attrib = 38;
            } else if (input == 'P') {
                cost = 90;
                attrib = 39;
            } else if (input == 'G') {
                cost = 75;
                attrib = 37;
            }
            if (cost == 0) {
                UPrintWin("\003" "N\n\n");
                UPrintMessageRewrapped(219);
                SpeakMessages(219, 0, 23);
                //Speech("\026" "Thank you, come again!",23);
                return;
            }
            gString[0] = 1;
            gString[1] = input;
            UPrintWin(gString);
            UPrintWin("\001" "\n");
            if (Player[rosNum][attrib] + qty > 99) {
                UPrintMessageRewrapped(260);
                PlaySfx(SFX_ERROR1);
                goto shop5a;
            }
            if (GuildPay(rosNum, cost) == 0) {
                GuildGive(rosNum, attrib, qty);
            } else {
                return;
            }
            UPrintMessage(220);
            SpeakMessages(220, 0, 23);
            //Speech("\016" "Anything else?",23);
            input = CursorKey(false);
            if (input > 95)
                input -= 32;
            if (input == 'Y')
                goto shop5;
            UPrintWin("\003" "N\n\n");
            UPrintMessage(219);
            SpeakMessages(219, 0, 23);
            //Speech("\026" "Thank you, come again!",23);
            break;
        case 6:
            UPrintMessage(221);
        shop6:
            UPrintMessageRewrapped(222);
            SpeakMessages(222, 0, 16);
            //Speech("\043" "How many 100 gold is your offering?",16);
            input = -1;
            while (gDone != TRUE && (input < 0 || input > 9)) {
                input = CursorKey(false) - '0';
            }
            UPrintChar(input + '0', wx, wy);
            UPrintWin("\002" "\n\n");
            input *= 100;
            gold = (Player[rosNum][35] * 256) + Player[rosNum][36];
            if (input > gold) {
                UPrintMessage(188);
                SpeakMessages(188, 0, 16);
                //Speech("\037" "What? Can't pay? Out, you scum!",16);
                PlaySfx(SFX_ERROR1);
                return;
            }
            gold -= input;
            Player[rosNum][35] = gold / 256;
            Player[rosNum][36] = gold - (Player[rosNum][35] * 256);
            GetPascalStringFromArrayByIndex(message, STR_RADRION, (input / 100));
            if (!PREF_CLASSICAPPEARANCE)
                RewrapString(message, false);
            UPrintWin(message);
            for (opnum = 0; opnum <= message[0]; opnum++) {
                spmessage[opnum] = message[opnum];
                if (message[opnum] > 'z')
                    spmessage[opnum] = ' ';
            }
            Speech(spmessage, 16);
            UPrintMessage(223);
            input = CursorKey(false);
            if (input > 95)
                input -= 32;
            if (input != 'Y') {
                UPrintWin("\002" "N\n");
                UPrintMessageRewrapped(224);
                SpeakMessages(224, 0, 16);
                //Speech("\036" "Fare thee well, and good luck!",16);
                return;
            }
            UPrintWin("\002" "Y\n");
            goto shop6;
            break;
        case 7:
            UPrintMessage(225);
            UPrintNum(Party[2], wx, wy);
            wx++;
            UPrintMessage(226);
            opnum = Party[2] * 200;
            UPrintNum(opnum, wx, wy);
            wx += 3;
            UPrintMessage(227);

            // Build up a string to speak the whole thing
            Str255 theString = "\000" "";
            theString[++theString[0]] = '0' + Party[2];
            GetPascalStringFromArrayByIndex(gString, STR_MESSAGES, 226 - 1);
            AddString(theString, gString);
            NumToString(opnum, gString);
            AddString(theString, gString);
            GetPascalStringFromArrayByIndex(gString, STR_MESSAGES, 227 - 1);
            AddString(theString, gString);
            SearchReplace(theString, "\002" "gp", "\005" " gold");
            Speech(theString, 63);

            input = CursorKey(false);
            if (input > 95)
                input -= 32;
            if (input != 'Y') {
                UPrintWin("\003" "N\n\n");
                UPrintMessageRewrapped(228);
                SpeakMessages(228, 0, 63);
                //Speech("\050" "Ah, too bad. These are the best in town!",63);
                return;
            }
            gold = (Player[rosNum][35] * 256) + Player[rosNum][36];
            if (gold < opnum) {
                UPrintWin("\003" "Y\n\n");
                UPrintMessageRewrapped(229);
                SpeakMessages(229, 0, 63);
                //Speech("\044" "I'm sorry, but you haven't the gold!",63);
                PlaySfx(SFX_ERROR1);
                return;
            }
            gold -= opnum;
            Player[rosNum][35] = gold / 256;
            Player[rosNum][36] = gold - (Player[rosNum][35] * 256);
            UPrintWin("\003" "Y\n\n");
            UPrintMessageRewrapped(230);
            SpeakMessages(230, 0, 63);
            //Speech("\043" "May you ride fast and true, friend!",63);
            Party[1] = 0x14;
            DrawMap(xpos, ypos);
            return;
            break;
    }
}

Boolean GuildPay(short rosNum, short cost) {
    short gold;
    gold = (Player[rosNum][35] * 256) + Player[rosNum][36];
    if (gold < cost) {
        UPrintMessageRewrapped(231);
        SpeakMessages(231, 0, 23);
        //Speech("\046" "I'm sorry, but you have not the funds!",23);
        return TRUE;
    }
    gold -= cost;
    Player[rosNum][35] = gold / 256;
    Player[rosNum][36] = gold - (Player[rosNum][35] * 256);
    return FALSE;
}

void GuildGive(short rosNum, short item, short amount) {
    Player[rosNum][item] += amount;
    if (Player[rosNum][item] > 99)
        Player[rosNum][item] = 99;
}

short Clerical(short rosNum, short cost) {
    short input, result, gold;
    result = 0;
    input = CursorKey(false);
    if (input > 95)
        input -= 32;
    if (input != 'Y') {
        UPrintWin("\003" "N\n\n");
        UPrintMessageRewrapped(232);
        SpeakMessages(232, 0, 9);
        //Speech("\051" "Without proper offerings, I can not help!",9);
        result = 1;
        return result;
    }
    gold = (Player[rosNum][35] * 256) + Player[rosNum][36];
    if (cost > gold) {
        UPrintWin("\003" "Y\n\n");
        UPrintMessageRewrapped(233);
        SpeakMessages(233, 0, 9);
        //Speech("\051" "I'm sorry, but thou hast not gold enough.",9);
        PlaySfx(SFX_ERROR1);
        result = 1;
        return result;
    }
    gold -= cost;
    Player[rosNum][35] = gold / 256;
    Player[rosNum][36] = gold - (Player[rosNum][35] * 256);
    UPrintWin("\002" "Y\n");
    return result;
}

void SpellNoize(short opnum) {
    InverseTiles();
    InverseChar(opnum);
    PlaySfx(SFX_HEAL);    // was 0xF3, was Whine(0xC0,0x80);
    InverseChar(opnum);
    InverseTiles();
    UPrintMessageRewrapped(234);
    SpeakMessages(234, 0, 9);
    //Speech("\034" "Fare thee well, my children.",9);
}

void WeaponList(short lastitem) {
    UPrintMessage(237);
    PrintWeaponList(1);
    PrintWeaponList(2);
    PrintWeaponList(3);
    PrintWeaponList(4);
    PrintWeaponList(5);
    WaitKeyMouse();
    PrintWeaponList(6);
    PrintWeaponList(7);
    if (lastitem == 'P') {
        PrintWeaponList(8);
        PrintWeaponList(9);
        PrintWeaponList(10);
        PrintWeaponList(11);
        WaitKeyMouse();
        PrintWeaponList(12);
        PrintWeaponList(13);
        PrintWeaponList(14);
    }
    WaitKeyMouse();
}

void ArmourList(short lastitem) {
    UPrintMessage(237);
    PrintArmourList(1);
    PrintArmourList(2);
    PrintArmourList(3);
    PrintArmourList(4);
    WaitKeyMouse();
    if (lastitem == 'H') {
        PrintArmourList(5);
        PrintArmourList(6);
        WaitKeyMouse();
    }
}

void OtherCommand(short yell) {
    short chnum, rosNum, bytes, input, object, gold;
    long time;
    unsigned char bits[8] = {1, 2, 4, 8, 16, 32, 64, 128};
    Str255 str;

    if (yell == 0) {
        YellStat = 0xFF;
        UPrintMessage(236);
    }
    chnum = GetChar();
    if (chnum < 1 || chnum > 4)
        return;
    if (CheckAlive(chnum - 1) == FALSE) {
        UPrintMessage(126);
        PlaySfx(SFX_ERROR1);
        return;
    }
    rosNum = Party[6 + chnum];
    UPrintMessage(238);
    UInputText(tx, ty, str, 8, false);
    UPrintWin("\001" "\n");
    if (EqualString(str, "\005" "PAXUM", 0, 0) && Party[3] != 0) {
        UPrintMessage(254);
        for (chnum = 0; chnum < 32; chnum++) {
            if (Monsters[chnum]) {
                if (Monsters[chnum + XMON] > xpos - 6 && Monsters[chnum + XMON] < xpos + 6 && Monsters[chnum + YMON] > ypos - 6 &&
                    Monsters[chnum + YMON] < ypos + 6 && Monsters[chnum + HPMON] == 0xC0)
                    Monsters[chnum + HPMON] = 0x40;
            }
        }
        return;
    }
    if (EqualString(str, "\006" "SCREAM", 0, 0)) {
        UPrintWin("\013" "\nAIEEEEE!\n\n");
        if (Player[rosNum][24] == 'F')
            PlaySfx(SFX_DEATHFEMALE);
        else
            PlaySfx(SFX_DEATHMALE);
        return;
    }
    if (EqualString(str, "\006" "INSERT", 0, 0)) {
        UPrintMessage(239);
        GetDirection(0);

        if (GetXYVal(xs, ys) != 0x7C) {
            NotHere();
            return;
        }
        UPrintMessage(240);
        input = GetKey();
        object = 0;
        if (input == 'L')
            object = 0x1E;
        if (input == 'S')
            object = 0x1F;
        if (input == 'M')
            object = 0x20;
        if (input == 'D')
            object = 0x21;
        if (object == 0) {
            What2();
            return;
        }
        bytes = bits[object - 0x1E];
        if ((Player[rosNum][14] & bytes) == 0) {
            UPrintMessage(67);
            return;
        }
        if (xs != object || object != lastCard) {
            InverseChar(chnum - 1);
            PlaySfx(SFX_HIT);
            ThreadSleepTicks(15);
            InverseChar(chnum - 1);
            Player[rosNum][26] = 0;
            Player[rosNum][27] = 1;
            HPSubtract(rosNum, 255);
            return;
        }
        lastCard++;
        for (input = 4; input >= 0; input--) {
            gBallTileBackground = 0x3E;    // Exodus
            PutXYVal(0xF0, xs, ys);
            DrawMap(xpos, ypos);
            PlaySfx(SFX_HIT);
            ThreadSleepTicks(15);
            PutXYVal(0x7C, xs, ys);
            DrawMap(xpos, ypos);
            PlaySfx(SFX_HIT);
            ThreadSleepTicks(15);
        }
        PutXYVal(0x20, xs, ys);
        DrawMap(xpos, ypos);
        if (lastCard != 0x22)
            return;
        Party[16] = 1;

        Boolean classic = PREF_CLASSICAPPEARANCE;
        gSongCurrent = gSongNext = 10;
        MusicUpdate();
        //      UPrintMessage(241);
        if (classic)
            GetPascalStringFromArrayByIndex(str, STR_MESSAGES, 240);
        //GetIndString(str, BASERES+12, 241);
        else {
            GetPascalStringFromArrayByIndex(str, STR_MESSAGES, 254);
            // GetIndString(str, BASERES+12, 255);
            RewrapString(str, false);
        }
        UPrintWin(str);
        time = Party[11] + Party[12] * 100 + Party[13] * 10000L + Party[14] * 1000000L;
        NumToString(time, str);
        if (!classic)
            UPrintWin("\001" "\n");
        UPrintWin(str);
        UPrintMessage(242);

        // Build up a string to speak the whole thing
        Str255 theString = "\000" "";
        GetPascalStringFromArrayByIndex(theString, STR_MESSAGES, 254);
        AddString(theString, str);
        GetPascalStringFromArrayByIndex(gString, STR_MESSAGES, 242 - 1);
        AddString(theString, gString);
        SearchReplace(theString, "\001" ":", "\001" ",");    // Exodus: Ultima III
        Speech(theString, 31);

        object = gUpdateWhere;
        gUpdateWhere = 0;
        for (input = 0; input <= 20; input++) {
            map_flash(Random());
            PlaySfx(SFX_HIT);    // was 0xF7
            ThreadSleepTicks(10);
        }
        ClearTiles();
        /* No grey levels on the TI, so no fade: draw the text once, drop
           keys typed during the flashing and wait for a fresh one. */
        WinText(255);
        while (!gDone && GetKeyMouse(2))
            ;
        WaitKeyMouse();
        gUpdateWhere = object;
        SafeExodus();
        DrawMap(xpos, ypos);
        UPrintWin("\001" "\n");
        return;
    }
    if (EqualString(str, "\003" "DIG", 0, 0)) {
        if (Party[3] != 0) {
            NotHere();
            return;
        }
        if ((xpos == 0x21 && ypos == 0x03) || (xpos == 0x13 && ypos == 0x2C)) {
            if (xpos == 0x21)
                Player[rosNum][63] = 1;
            if (xpos == 0x13)
                Player[rosNum][47] = 1;
            UPrintMessage(243);
            return;
        }
        NotHere();
        return;
    }
    if (EqualString(str, "\006" "Search", 0, 0)) {
        if (GetXYVal(xpos, ypos) != 0xF8) {
            NotHere();
            return;
        }
        Player[rosNum][14] = Player[rosNum][14] | bits[xpos & 0x03];
        UPrintMessageRewrapped(244);
        return;
    }
    if (str[0] == 5 && str[str[0]] == 'E') { /* Bribe */
        UPrintMessage(239);
        GetDirection(0);
        object = MonsterHere(xs, ys);
        if (object > 127) {
            NotHere();
            return;
        }
        gold = (Player[rosNum][35] * 256) + Player[rosNum][36];
        if (gold < 100) {
            UPrintMessage(245);
            PlaySfx(SFX_ERROR1);
            return;
        }
        gold -= 100;
        Player[rosNum][35] = gold / 256;
        Player[rosNum][36] = gold - (Player[rosNum][35] * 256);
        if (Monsters[object] != 0x48) { /* Guard */
            NoEffect();
            return;
        }
        PutXYVal(Monsters[object + TILEON], Monsters[object + XMON], Monsters[object + YMON]);
        Monsters[object] = 0;
        return;
    }
    if (str[0] == 4 && str[str[0]] == 'Y') { /* Pray */
        if (Party[3] != 2) {
            NoEffect();
            return;
        }
        if (Party[4] != LocationX[4]) {
            NoEffect();
            return;
        }
        if (xpos != 0x30 || ypos != 0x30) {
            NoEffect();
            return;
        }
        UPrintMessage(246);
        SpeakMessages(246, 0, 31);
        //Speech("\021" "Yell ee voh care!",31);
        return;
    }
    if (str[0] == 7 && str[str[0]] == 'E') { /* Evocare */
        Yell(1 + chnum);
        return;
    }
    if (EqualString(str, "\007" "PISSOFF", 0, 0)) {
        UPrintMessage(247);
        for (chnum = 0; chnum < 32; chnum++) {
            Monsters[chnum + HPMON] = 0xC0;
        }
        return;
    }
    NoEffect();
    return;
}

void SafeExodus(void) {
    short x, y;

    for (x = 0; x < 0x20; x++) {
        if (Monsters[x + HPMON] > 0) {
            PutXYVal(Monsters[x + TILEON], Monsters[x + XMON], Monsters[x + YMON]);
            Monsters[x + HPMON] = 0;
            Monsters[x] = 0;
        }
    }
    for (y = 1; y < 12; y++) {
        for (x = 0x1E; x < 0x22; x++) {
            PutXYVal(0x20, x, y);
        }
    }
}

void NoEffect(void) {
    UPrintMessage(248);
}

unsigned char GetXYTile(short x, short y) {
    if (x < 0 || x > 10 || y < 0 || y > 10)
        return 0;
    return TileArray[y * 11 + x];
}

void PutXYTile(short value, short x, short y) {
    if (x < 0 || x > 10 || y < 0 || y > 10)
        return;
    TileArray[y * 11 + x] = value;
}

short MapConstrain(short value) {
    while (value < 0) {
        value += gCurMapSize;
    }
    while (value >= gCurMapSize) {
        value -= gCurMapSize;
    }
    return value;
}
