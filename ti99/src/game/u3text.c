#include "u3.h"
// Text & text input routines (TI-99/4A version: fixed character grid,
// "classic appearance" only)

void ShowClickMessage(void) {
    if (gTextLayout == 1)
        UPrint("\024" "Press any key...    ", 24, 23);
    else
        UPrint("\031" "Press any key to continue", 7, 23);
}

void ClearUpdatePort(void) {
    txt_clear(24, 17, 40, 24);
}

void UTextScroll(void) {
    if (gCurFrame == 1)
        txt_scroll_msg();
}

void UPrintWinEncode(Str255 gString) {
    short low, high, byte;
    byte = 1;
    while (byte <= gString[0]) {
        low = gString[byte] & 0x0F;
        high = (gString[byte] >> 4) & 0x0F;
        gString[byte] = (low << 4) + high;
        byte++;
    }
    UPrintWin(gString);
}

void UPrintMessage(short msgNum) {
    GetPascalStringFromArrayByIndex(gString, STR_MESSAGES, msgNum - 1);
    UPrintWin(gString);
}

void UPrintMessageRewrapped(short msgNum) {
    UPrintMessage(msgNum);
}

void UPrintWin(Str255 gString) {
    if (gDone)
        return;
    tx = wx;
    ty = wy;
    UPrint(gString, tx, ty);
    wx = tx;
    wy = ty;
}

void UIncTx(void) {
    tx++;
}

void UIncTy(void) {
    ty++;
    if (ty > 23) {
        ty = 23;
        UTextScroll();
    }
}

void UPrintNum(short number, short x, short y) {
    Str255 gString;
    NumToString(number, gString);
    UPrint(gString, x, y);
}

void UPrintNumPad(short number, short pad) {
    char offset;
    Str255 gString;
    NumToString(number, gString);
    while (gString[0] < pad) {
        for (offset = gString[0]; offset > 0; offset--) {
            gString[offset + 1] = gString[offset];
        }
        gString[1] = '0';
        gString[0]++;
    }
    UPrint(gString, tx, ty);
}

void UPrintChar(short ch, short x, short y) {
    Str255 gString;
    gString[0] = 1;
    gString[1] = ch;
    UPrint(gString, x, y);
}

void CenterMessage(short which, short y) {
    GetPascalStringFromArrayByIndex(gString, STR_MOREMESSAGES, which - 1);
    UPrint(gString, 20 - (gString[0] / 2), y);
}

void Message(short which, short x, short y) {
    GetPascalStringFromArrayByIndex(gString, STR_MOREMESSAGES, which - 1);
    UPrint(gString, x, y);
}

short PixelsWideString(Str255 gString) {
    return gString[0];
}

void UCenterAt(Str255 gString, short x, short y) {
    UPrint(gString, x, y);
}

void UPrint(Str255 gString, short x, short y) {
    unsigned char length, pos, ch;
    Boolean inMsgArea;
    tx = x;
    ty = y;
    inMsgArea = (gCurFrame == 1 && x > 23 && y > 15);
    length = gString[0];
    pos = 1;
    while (length > 0) {
        ch = gString[pos];
        if (IsNewline(ch)) {
            UIncTy();
            tx = 24;
        } else if (ch >= ' ') {
            unsigned char n = 1;
            if (inMsgArea && tx > 39) {     // wrap long lines in the message area
                UIncTy();
                tx = 24;
            }
            /* a run of plain characters on this line, drawn in one call */
            while (n < length) {
                ch = gString[pos + n];
                if (ch < ' ' || IsNewline(ch) || (inMsgArea && tx + n > 39))
                    break;
                n++;
            }
            txt_str(tx, ty, gString + pos, n);
            tx += n;
            pos += n;
            length -= n;
            continue;
        }
        pos++;
        length--;
    }
}

void UPrint2(Str255 gString, short y) {
    UPrint(gString, 12 - gString[0] / 2, (short)y);
}

/* Wait for a key while showing a blinking cursor at (tx, ty). */
char CursorKey(short usePenLoc) {
    u16 t = TickCount();
    Boolean on = FALSE;
    u8 k;
    short cx = tx, cy = ty;
    (void)usePenLoc;
    while (1) {
        if ((s16)(TickCount() - t) >= 0) {
            on = !on;
            txt_char(cx, cy, on ? 127 : ' ');
            t = TickCount() + 15;
        }
        k = kb_get();
        if (k)
            break;
        if (gUpdateWhere == 3 || gUpdateWhere == 8)
            IdleUpdate();
    }
    txt_char(cx, cy, ' ');
    gKeyPress = k;
    return k;
}

void UInputText(short x, short y, Str255 dest, short maxChar, short numOnly) {
    unsigned char ch;
    Boolean done = false;

    dest[0] = 0;
    while (!done) {
        dest[++dest[0]] = ' ';
        dest[++dest[0]] = ' ';
        UPrint(dest, x, y);
        dest[0] -= 2;
        UPrint(dest, x, y);
        ch = CursorKey(true);
        if (gDone)
            ch = 13;
        if (ch >= 'a' && ch <= 'z')
            ch -= 32;
        if (ch == 28)           // FCTN-S (left arrow) erases too
            ch = 8;
        if (numOnly && ch != 3 && ch != 8 && ch != 13 && (ch < '0' || ch > '9'))
            ch = 0;
        switch (ch) {
            case 0: break;
            case 8:
                if (dest[0] > 0)
                    dest[0]--;
                break;
            case 3:
            case 13: done = true; break;
            default:
                if (ch >= ' ' && ch < 127 && dest[0] < maxChar)
                    dest[++dest[0]] = ch;
                break;
        }
    }
}

short UInputNum(short x, short y) {
    Str255 numStr;
    long number;

    UInputText(x, y, numStr, 2, true);
    if (numStr[0] == 0)
        return 0;
    StringToNum(numStr, &number);
    if (number < 0)
        number = Absolute(number);
    return number;
}

long UInputBigNum(short x, short y) {
    Str255 numStr;
    long number;

    UInputText(x, y, numStr, 4, true);
    if (numStr[0] == 0)
        return 0;
    StringToNum(numStr, &number);
    if (number < 0)
        number = -number;
    return number;
}

void DrawPrompt(void) {
    txt_char(24, 23, '>');
    wx = 25;
    wy = 23;
}

void PrintSpell(short spell) {
    GetPascalStringFromArrayByIndex(gString, STR_SPELLS, spell);
    UPrintWin(gString);
}

void PrintWeapon(short weapon) {
    GetPascalStringFromArrayByIndex(gString, STR_WEAPONSARMOUR, weapon);
    UPrintWin(gString);
}

void PrintWeaponList(short weapon) {
    UPrintChar('A' + weapon, wx, wy);
    UPrintChar(':', wx + 1, wy);
    wx += 2;
    GetPascalStringFromArrayByIndex(gString, STR_WEAPONSARMOUR, weapon);
    if (gString[gString[0]] != 's' && gString[0] < 7)
        gString[++gString[0]] = 's';
    UPrintWin(gString);
    GetPascalStringFromArrayByIndex(gString, STR_WEAPONSARMOUR, weapon + 24);
    gString[++gString[0]] = 'g';
    gString[++gString[0]] = 'p';
    UPrint(gString, 40 - gString[0], wy);
    UPrintWin("\001" "\n");
}

void PrintArmour(short armour) {
    Str255 temp;
    GetPascalStringFromArrayByIndex(temp, STR_WEAPONSARMOUR, armour + 16);
    UPrintWin(temp);
}

void PrintArmourList(short armour) {
    UPrintChar('A' + armour, wx, wy);
    UPrintChar(':', wx + 1, wy);
    wx += 2;
    GetPascalStringFromArrayByIndex(gString, STR_WEAPONSARMOUR, armour + 16);
    if (gString[gString[0]] != 's' && gString[0] < 7)
        gString[++gString[0]] = 's';
    UPrintWin(gString);
    GetPascalStringFromArrayByIndex(gString, STR_WEAPONSARMOUR, armour + 40);
    gString[++gString[0]] = 'g';
    gString[++gString[0]] = 'p';
    UPrint(gString, 40 - gString[0], wy);
    UPrintWin("\001" "\n");
}

void PrintTile(short tile, short plural) {
    Str255 theString;
    GetPascalStringFromArrayByIndex(theString, (plural) ? STR_TILESPLURAL : STR_TILES, tile);
    UPrintWin(theString);
}

/* monster name depended upon player's x and y location.
even y locations contain the normal name (Thief, Orc, Skeleton, Giant ...)
odd y locations indicate a variant.
if x is even, it's variant one (Brigand, Goblin, Ghoul, Golem ...)
if x is odd, it's variant two (Cutpurse, Troll, Zombie, Titan ...)
*/
void PrintMonster(short which, short plural, short variant) { /* $8457 */
    if (which > 44 && variant > 0) {
        PrintTile((which - 46) + 63 + variant, plural);
    } else {
        PrintTile(which / 2, plural);
    }
}

short GetChar(void) {
    short chnum;
    chnum = GetKey();
    chnum -= '0';
    return chnum;
}

short GetKey(void) {
    short val;
    while (!GetKeyMouse(0)) {
    }
    val = (unsigned char)gKeyPress;
    while (val > 95) {
        val -= 32;
    }
    UPrintChar(val, wx, wy);
    UPrintWin("\001" "\n");
    return val;
}

void Speak(short perNum, short shnum) { /* $8924 */
    short tlkptr, talk;
    Str255 outStr;

    tlkptr = 0;
    outStr[0] = 0;
    while (perNum > 0 && tlkptr < 256) {
        while (tlkptr < 256 && Talk[tlkptr] != 0)
            tlkptr++;
        perNum--;
        tlkptr++;
    }
    while (tlkptr < 256 && Talk[tlkptr] != 0) {
        talk = Talk[tlkptr];
        if (talk == 0xFF) {
            outStr[++outStr[0]] = '\n';
        } else {
            talk = talk & 0x7F;
            outStr[++outStr[0]] = talk;
        }
        tlkptr++;
    }
    UPrint(outStr, tx, ty);
    (void)shnum;
}

void WinText(short grey) {
    (void)grey;
    UPrint2("\024" "   And so it came to", 2.5);
    UPrint2("\024" "pass  that  on  this", 4.5);
    UPrint2("\024" "day EXODUS,hell-born", 6.5);
    UPrint2("\024" "incarnate  of  evil,", 8.5);
    UPrint2("\024" "was vanquished  from", 10.5);
    UPrint2("\024" "SOSARIA.   What  now", 12.5);
    UPrint2("\024" "lies  ahead  in  the", 14.5);
    UPrint2("\024" "ULTIMA saga can only", 16.5);
    UPrint2("\024" "be pure speculation!", 18.5);
    UPrint2("\024" "Onward to ULTIMA IV!", 20.5);
}

// returns 0 if search string not found.
unsigned char StringLocation(Str255 source, Str255 search) {
    unsigned char i = 1;
    while (i < (source[0] - search[0])) {
        unsigned char j = 0;
        while (j < search[0] && (source[j + i] == search[j + 1])) {
            j++;
        }
        if (j == search[0])
            return i;
        i++;
    }
    return 0;
}

void SearchReplace(Str255 source, Str255 search, Str255 replace) {
    short i = 1;
    short diff = replace[0] - search[0];
    while (i < source[0] - search[0]) {
        Boolean match = true;
        short offset = 0;
        while (match && offset < search[0]) {
            match = (source[i + offset] == search[1 + offset]);
            offset++;
        }
        if (match) {
            if (diff != 0)
                BlockMoveData(source + i + search[0], source + i + replace[0], source[0] - i + diff + 1);
            BlockMoveData(replace + 1, source + i, replace[0]);
            source[0] += diff;
        }
        ++i;
    }
}

bool IsNewline(unsigned short ch) {
    return (ch == 0xB5 || ch == 0x0A);
}

void RewrapString(Str255 str, short withCursor) {
    (void)str;
    (void)withCursor;
}
