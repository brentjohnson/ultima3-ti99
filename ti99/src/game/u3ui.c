#include "u3.h"
// TI-99/4A replacements for the Mac interface pieces of u3new.c and
// u3macif.c: party stats panel, Ztats screen, macros, options, splash.

static void ZPrint(short col, short row, const unsigned char *s) {
    short i;
    for (i = 1; i <= s[0] && col < 29; i++, col++)
        glyph_at(col * 6 + 2, row, s[i], 6);
}

static void ZNum(short col, short row, long n) {
    Str32 s;
    NumToString(n, s);
    ZPrint(col, row, s);
}

static void ZLabelNum(short col, short row, short label, long n) {
    Str255 s;
    GetPascalStringFromArrayByIndex(s, STR_MOREMESSAGES, label);
    ZPrint(col, row, s);
    ZNum(col + s[0] + 1, row, n);
}

void DoAutoHeal(void) {
    short clss, c, maxhp, hp, lowest, whoToHeal = -1, whoToCast = -1;
    Boolean whoToCastHealIsMulti = FALSE, isMulti, isCler;

    if (PREF_NOAUTOHEAL)
        return;
    lowest = PREF_HEALTHRESHOLD;
    for (c = 0; c <= 3; c++) {
        hp = Player[Party[7 + c]][26] * 256 + Player[Party[7 + c]][27];
        maxhp = Player[Party[7 + c]][28] * 256 + Player[Party[7 + c]][29];
        if (hp < lowest && hp <= (maxhp - 25)) {
            if (CheckAlive(c)) {
                lowest = hp;
                whoToHeal = c;
            }
        }
    }
    if (whoToHeal > -1) {
        for (c = 0; c <= 3; c++) {
            if (CheckAlive(c)) {
                clss = Player[Party[7 + c]][23];
                isMulti = (clss == careerTable[8] || clss == careerTable[10]);
                isCler = (clss == careerTable[1] || clss == careerTable[4] || clss == careerTable[7] || isMulti);
                if ((isCler || isMulti) && Player[Party[7 + c]][25] >= 10) {
                    whoToCast = c;
                    whoToCastHealIsMulti = isMulti;
                }
            }
        }
        if (whoToCast > -1) {
            AddMacro('1' + whoToHeal);
            if (whoToCastHealIsMulti)
                AddMacro('C');
            AddMacro('C');
            AddMacro('1' + whoToCast);
            AddMacro('C');
        }
    }
}

static void PadNum(Str255 str, short num, short digits) {
    Str32 numStr;
    NumToString(num, numStr);
    while (digits > numStr[0]) {
        str[++str[0]] = '0';
        digits--;
    }
    BlockMove(numStr + 1, str + str[0] + 1, numStr[0]);
    str[0] += numStr[0];
}

/* Classic 15x3 stat block; rect is in the 40x24 grid. */
static void PutNum(char *at, unsigned short value, short digits) {
    while (digits-- > 0) {
        at[digits] = '0' + value % 10;
        value /= 10;
    }
}

/* Three 15 character lines per party member.  Every cell is written (the
   side panel only redraws cells whose character changed). */
static char sShown[4][3][15];
static u16 sShownGen[4] = {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF};

void RenderCharStats(short ch, const Rect *rect) {
    short ros, i, n, x = rect->left, y = rect->top;
    char line[3][15];

    memset(line, ' ', sizeof(line));
    ros = Party[ch + 7];
    if (Player[ros][0]) {
        n = 0;
        while (n < 13 && Player[ros][n] != 0)
            n++;
        for (i = 0; i < n; i++)
            line[0][7 - n / 2 + i] = Player[ros][i] & 0x7F;
        line[0][14] = Player[ros][17];
        line[1][1] = Player[ros][24];
        line[1][2] = Player[ros][22];
        line[1][3] = Player[ros][23];
        line[1][5] = 'M'; line[1][6] = ':';
        PutNum(&line[1][7], Player[ros][25], 2);
        line[1][10] = 'L'; line[1][11] = ':';
        PutNum(&line[1][12], Player[ros][30] + 1, 2);
        line[2][1] = 'H'; line[2][2] = ':';
        PutNum(&line[2][3], Player[ros][26] * 256 + Player[ros][27], 4);
        line[2][8] = 'F'; line[2][9] = ':';
        PutNum(&line[2][10], Player[ros][32] * 100 + Player[ros][33], 4);
    }
    /* only lines that changed since this slot was last drawn; txt_char
       itself skips the unchanged cells of those */
    for (n = 0; n < 3; n++) {
        if (memcmp(sShown[ch][n], line[n], 15) || sShownGen[ch] != gPanelGen) {
            memcpy(sShown[ch][n], line[n], 15);
            txt_panel_str(x, y + n, (const u8 *)line[n], 15);
        }
    }
    sShownGen[ch] = gPanelGen;
}

short MaxMana(short rosNum) {
    short value, tempNum;

    value = Player[rosNum][23];
    tempNum = 0;
    if (value == careerTable[2])
        tempNum = Player[rosNum][20];    // Wizard
    else if (value == careerTable[1])
        tempNum = Player[rosNum][21];    // Cleric
    else if ((value == careerTable[6]) || (value == careerTable[9])) {    // Lark Alchemist
        tempNum = Player[rosNum][20] / 2;
    } else if ((value == careerTable[4]) || (value == careerTable[7])) {  // Paladin Illus
        tempNum = Player[rosNum][21] / 2;
    } else if (value == careerTable[8]) {    // Druid (greater of both halves)
        tempNum = Player[rosNum][20] / 2;
        if ((Player[rosNum][21] / 2) > tempNum)
            tempNum = Player[rosNum][21] / 2;
    } else if (value == careerTable[10]) {    // Ranger (lesser of both halves)
        tempNum = Player[rosNum][20] / 2;
        if ((Player[rosNum][21] / 2) < tempNum)
            tempNum = Player[rosNum][21] / 2;
    }
    return tempNum;
}

void InitMacro(void) {
    memset(Macro, 0, 32);
}

void DecMacro(void) {
    memmove(Macro, Macro + 1, 31);
    Macro[31] = 0;
}

void AddMacro(short whut) {
    memmove(Macro + 1, Macro, 31);
    Macro[0] = whut;
}

/* ------------------------------------------------------------------ */
/* Ztats: a text page drawn over the map area (29x22 cells of 6px).    */

static short sStatsCh;

void DrawFancyRecord(short centered) {
    static const char charRaces[5] = {'H', 'E', 'D', 'B', 'F'};
    short value, rosNum, row, col, n;
    long tempNum;
    Str255 s, t;

    (void)centered;
    rosNum = Party[6 + sStatsCh];
    map_bitmap_mode();
    pix_clear(0, 0, 176, 176);
    cell_color(0, 0, 22, 22, 0xF1);

    // name
    s[0] = 0;
    for (value = 0; value < 13 && Player[rosNum][value]; value++)
        s[++s[0]] = Player[rosNum][value];
    ZPrint(14 - s[0] / 2, 0, s);
    cell_color(0, 0, 22, 1, 0xB1);
    // level and class
    GetPascalStringFromArrayByIndex(s, STR_MOREMESSAGES, 61);
    NumToString(Player[rosNum][30] + 1, t);
    AddString(s, t);
    s[++s[0]] = ' ';
    for (value = 0; value < 11; value++) {
        if (Player[rosNum][23] == careerTable[value]) {
            GetPascalStringFromArrayByIndex(t, STR_CLASSES, value);
            AddString(s, t);
        }
    }
    ZPrint(1, 1, s);
    // race, sex, health
    s[0] = 0;
    for (value = 0; value < 5; value++) {
        if (Player[rosNum][22] == charRaces[value])
            GetPascalStringFromArrayByIndex(s, STR_RACES, value);
    }
    s[++s[0]] = ' ';
    value = (Player[rosNum][24] == 'F') ? 0 : (Player[rosNum][24] == 'M') ? 1 : 2;
    GetPascalStringFromArrayByIndex(t, STR_MOREMESSAGES, 66 + value);
    AddString(s, t);
    ZPrint(1, 2, s);
    switch (Player[rosNum][17]) {
        case 'P': value = 1; break;
        case 'D': value = 2; break;
        case 'A': value = 3; break;
        default: value = 0; break;
    }
    GetPascalStringFromArrayByIndex(s, STR_MOREMESSAGES, 62 + value);
    ZPrint(1, 3, s);

    // ratings
    for (value = 0; value < 4; value++) {
        GetPascalStringFromArrayByIndex(s, STR_MESSAGES, 173 + value);
        s[0] = 3;    // STR, DEX, INT, WIS
        ZPrint(1, 5 + value, s);
        ZNum(5, 5 + value, Player[rosNum][18 + value]);
    }
    // values
    s[0] = 0;
    NumToString(Player[rosNum][25], s);
    s[++s[0]] = '/';
    tempNum = MaxMana(rosNum);
    NumToString(tempNum, t);
    AddString(s, t);
    ZPrint(9, 5, "\003" "MP:");
    ZPrint(13, 5, s);
    NumToString(Player[rosNum][26] * 256 + Player[rosNum][27], s);
    s[++s[0]] = '/';
    NumToString(Player[rosNum][28] * 256 + Player[rosNum][29], t);
    AddString(s, t);
    ZPrint(9, 6, "\003" "HP:");
    ZPrint(13, 6, s);
    ZPrint(9, 7, "\003" "EX:");
    ZNum(13, 7, Player[rosNum][30] * 100 + Player[rosNum][31]);
    ZPrint(9, 8, "\003" "FD:");
    ZNum(13, 8, Player[rosNum][32] * 100 + Player[rosNum][33]);
    ZPrint(20, 7, "\003" "GP:");
    ZNum(24, 7, Player[rosNum][35] * 256 + Player[rosNum][36]);

    // stuff
    row = 10;
    ZPrint(1, row, "\003" "Tor");  ZNum(5, row, Player[rosNum][15]);
    ZPrint(8, row, "\003" "Gem");  ZNum(12, row, Player[rosNum][37]);
    ZPrint(15, row, "\003" "Key"); ZNum(19, row, Player[rosNum][38]);
    ZPrint(22, row, "\003" "Pow"); ZNum(26, row, Player[rosNum][39]);
    row++;
    s[0] = 0;
    {
        static const unsigned char bits[8] = {0x08, 0x02, 0x01, 0x04, 0x10, 0x20, 0x40, 0x80};
        static const char *names[8] = {"Dth", "Sol", "Lov", "Mns", "Frc", "Fir", "Snk", "Kng"};
        col = 1;
        for (value = 0; value < 8; value++) {
            if (Player[rosNum][14] & bits[value]) {
                t[0] = 3;
                memcpy(t + 1, names[value], 3);
                ZPrint(col, row, t);
                col += 4;
            }
        }
        if (col > 1)
            cell_color(0, row, 22, row + 1, 0xA1);
    }

    // weapons, two columns
    row = 12;
    GetPascalStringFromArrayByIndex(s, STR_MOREMESSAGES, 89);
    ZPrint(1, row, s);
    cell_color(0, row, 22, row + 1, 0x71);
    n = 0;
    for (value = 0; value < 16; value++) {
        tempNum = value ? Player[rosNum][48 + value] : 2;
        if (!tempNum)
            continue;
        if (n >= 12)
            break;
        s[0] = 2;
        s[1] = (value == Player[rosNum][48]) ? '*' : ' ';
        s[2] = 'A' + value;
        GetPascalStringFromArrayByIndex(t, STR_WEAPONSARMOUR, value);
        if (t[0] > 9)
            t[0] = 9;
        s[++s[0]] = ' ';
        AddString(s, t);
        ZPrint((n & 1) ? 15 : 0, row + 1 + n / 2, s);
        ZNum((n & 1) ? 27 : 12, row + 1 + n / 2, tempNum);
        n++;
    }
    // armour
    row = row + 1 + (n + 1) / 2;
    if (row > 18)
        row = 18;
    GetPascalStringFromArrayByIndex(s, STR_MOREMESSAGES, 90);
    ZPrint(1, row, s);
    cell_color(0, row, 22, row + 1, 0x71);
    n = 0;
    for (value = 0; value < 8; value++) {
        tempNum = value ? Player[rosNum][40 + value] : 1;
        if (!tempNum)
            continue;
        if (row + 1 + n / 2 > 21)
            break;
        s[0] = 2;
        s[1] = (value == Player[rosNum][40]) ? '*' : ' ';
        s[2] = 'A' + value;
        GetPascalStringFromArrayByIndex(t, STR_WEAPONSARMOUR, value + 16);
        if (t[0] > 9)
            t[0] = 9;
        s[++s[0]] = ' ';
        AddString(s, t);
        ZPrint((n & 1) ? 15 : 0, row + 1 + n / 2, s);
        ZNum((n & 1) ? 27 : 12, row + 1 + n / 2, tempNum);
        n++;
    }
}

void DoStats(short chnum) {
    short updateStore = gUpdateWhere;

    if (Party[6 + chnum] == 0 || Player[Party[6 + chnum]][0] == 0) {
        PlaySfx(SFX_ERROR1);
        return;
    }
    gUpdateWhere = 9;
    sStatsCh = chnum;
    DrawFancyRecord(FALSE);
    while (!gDone) {
        GetKeyMouse(1);
        if (gKeyPress)
            break;
    }
    gUpdateWhere = updateStore;
    pix_clear(0, 0, 176, 176);
    ClearTiles();
    if (Party[3] == 1)
        DrawDungeon();
    else if (Party[3] == 0x80)
        DrawTiles();            /* combat: TileArray holds the field */
    else
        DrawMap(xpos, ypos);
}

/* ------------------------------------------------------------------ */

void OptionsMenu(void) {
    char k;
    while (1) {
        ClearBottom();
        CenterMessage(32, 11);
        UPrint("\026" "S) Sound effects:     ", 9, 13);
        UPrint(gSoundOn ? "\003" "ON " : "\003" "OFF", 27, 13);
        UPrint("\026" "U) Music:             ", 9, 15);
        UPrint(gMusicOn ? "\003" "ON " : "\003" "OFF", 27, 15);
        UPrint("\026" "C) Combat:            ", 9, 17);
        UPrint(gAutoCombatPref ? "\006" "AUTO  " : "\006" "MANUAL", 27, 17);
        UPrint("\026" "M) Back to main menu  ", 9, 19);
        k = WaitKeyMouse();
        if (k >= 'a')
            k -= 32;
        if (k == 'S')
            gSoundOn = !gSoundOn;
        else if (k == 'U')
            gMusicOn = !gMusicOn;
        else if (k == 'C')
            gAutoCombatPref = !gAutoCombatPref;
        else if (k == 'M' || k == 27)
            break;
    }
}

void DoSplashScreen(void) {
    save_init();
    GetRoster();
    GetParty();
    GetMiscStuff(0);
}
