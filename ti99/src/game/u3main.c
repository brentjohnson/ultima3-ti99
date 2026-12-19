#include "u3.h"
//  Ultima III Main Section v1.4  (TI-99/4A port)

unsigned char   careerTable[12];
Rect            myRect;
Boolean         gDone, flag1, gInterrupt;
Boolean         gPaused, gResurrect, gAbort, gAutoCombat;
Boolean         gAutoCombatPref, gNoDiagonals;
unsigned char   gStoreDirect;
unsigned char   gBallTileBackground;
long            gTime[2] = {10,9};
short           gTorch, gTimeNegate, gUpdateWhere, gMonType;
short           gMoon[2] = {12,4}, gMoonDisp[2] = {'4','4'};
short           gChnum, gMouseState, gCurMapID, gCurMapSize;
int             xpos, ypos, xs, ys, dx, dy, ox, oy, tx, ty, wx, wy, demoptr;
long            gMapOffset;
short           twiddleFlag[4] = {0,3,2,1}, animFlag[4] = {0,16,0,5};
unsigned char   value, TileArray[128], offset, offset2, m5BDC;
unsigned char   gCurFrame, Player[21][65], Party[65];
unsigned char   Monsters[256], Talk[256], Dungeon[2048], Macro[32];
char            gMonVarType;
unsigned char   MoonXTable[8], MoonYTable[8], wpnUseTable[12], armUseTable[12];
const char      WhirlXtable[8] = {0,1,1,1,0,-1,-1,-1};
const char      WhirlYtable[8] = {1,1,0,-1,-1,-1,0,1};
char            gKeyPress;
u8              gPendingKey;
char            gWhirlCtr, WhirlDX, WhirlDY;
char            WindDir, WindCtr, YellStat, dungeonLevel;
short           gDemoSong, WhirlX, WhirlY, zp[255], lastCard;
Str255          gString;
char            HeadX[4] = {0,1,0,-1}, HeadY[4] = {-1,0,1,0};
short           heading, gExitDungeon, stx, sty;
unsigned char   CharX[4], CharY[4], CharTile[4], CharShape[4], cHide;
unsigned char   MonsterX[8], MonsterY[8], MonsterTile[8], MonsterHP[8];
unsigned char   LocationX[20], LocationY[20], Experience[17];
Boolean         gShapeSwapped[256], gHorseFacingEast=false;
char            g5521, g56E7;
long            lastSaveNumberOfMoves=0;
short           gSongCurrent, gSongNext, gSongPlaying;
Boolean         gUnusualSize;

// ----------------------------------------------------------------------
// Local prototypes

void MainLoop(void);
void Intro(void);
void Demo(void);
void MainMenu(void);
void Organize(void);
void Examine(void);
void DrawCharacterList(void);
void FormParty(void);
void DisperseParty(void);
void CreateChar(void);
void ShowPoints(short points);
void KillChar(void);
void Game(void);
void StillDownPause(void);
void LetterCommand(short key);
void Pass(void);
void North(void);
void South(void);
void East(void);
void West(void);
void NorthEast(void);
void SouthEast(void);
void NorthWest(void);
void SouthWest(void);
void Attack(void);
void Board(void);
void Descend(void);
void Enter(void);
void Fire(void);
void Klimb(void);
void Look(void);
void PeerGem(void);
void Steal(void);
void Transact(void);
#ifdef PROF
void ProfShow(void);
void DebugWarp(void);
void ProfBench(void);
/* test builds: frames spent per phase of the outdoor/town turn loop
   (0 DrawMap, 1 ShowChars, 2 command, 3 Routine6E35), shown by '=' */
u16 phT, phSum[PH_N], phTurns, phOn;
#endif
void Unlock(void);
void Exit(void);
void What(void);
void WhirlPool(void);
Boolean ValidTrans(short value);
Boolean ValidDir(unsigned short value);
short StatWait(void);

static Boolean sRosterChanged;

// ----------------------------------------------------------------------

int main(void) {
    save_capture_vdp();
    platform_init();
    gfx_init();
    gAutoCombatPref = FALSE;
    DoSplashScreen();
    MainLoop();
    return 0;
}

unsigned short RandNum(unsigned short lowrnd, unsigned short highrnd) {
    unsigned short qdRdm;
    unsigned long rangernd;

    qdRdm = Random();
    rangernd = (highrnd + 1) - lowrnd;
    return ((qdRdm * rangernd) >> 16) + lowrnd;
}

void MainLoop(void) {
    demoptr = 0;
    Intro();
    ClearBottom();
    GetDemoRsrc();
    zp[0xCF] = zp[0x10] = gDemoSong = 0;
    gSongCurrent = 0;
    gSongNext = 0;
    Demo();
    MainMenu();
}

void Intro(void) {
    gUpdateWhere = 1;
    DrawFrame(3);
    FadeOnExodusUltima();
    WriteLordBritish();
    FightScene();
    if (!gInterrupt) {
        CenterMessage(54, 23);
        WaitKeyMouse();
    }
    SeedRandom(TickCount() ^ 0x5A5A);
}

void Demo(void) {
    DrawFrame(2);
    gUpdateWhere = 2;
    DrawDemoScreen();
    while (!GetKeyMouse(2)) {
        DemoUpdate(demoptr);
        demoptr++;
        if (demoptr > 511)
            demoptr = 0;
    }
    gSongCurrent = gSongNext;
}

void MainMenu(void) {
    char theChar = 0;

    while (1) {
        gDone = FALSE;
        if (theChar != '\n') {
            ClearBottom();
            DrawFrame(3);
            gUpdateWhere = 5;
            DrawMenu();
        }
        gSongCurrent = gSongNext = 0;
        tx = 24;
        ty = 15;
        theChar = WaitKeyMouse();
        if (theChar > 95)
            theChar -= 32;
        switch (theChar) {
            case 'R':
                ClearBottom();
                Demo();
                break;
            case 'J':
                ClearBottom();
                CenterMessage(1, 15);
                Delay(45, nil);
                if (!Party[7]) {
                    CenterMessage(2, 18);
                    ShowClickMessage();
                    WaitKeyMouse();
                    break;
                }
                Game();
                gDone = FALSE;
                break;
            case 'O': Organize(); break;
            case 'A': OptionsMenu(); break;
            default: theChar = '\n'; break;
        }
    }
}

void Organize(void) {
    char theChar=0;
    Boolean OrgDone;

    sRosterChanged = FALSE;
    OrgDone = FALSE;
    while (!OrgDone) {
        if (theChar != '\n') {
            ClearBottom();
            DrawOrganizeMenu();
        }
        tx = 24;
        ty = 13;
        gUpdateWhere = 6;
        theChar = WaitKeyMouse();
        gUpdateWhere = 0;
        if (theChar > 95)
            theChar -= 32;
        switch (theChar) {
            case 'E':    // Examine
                gUpdateWhere = 7;
                Examine();
                break;
            case 'C':    // Create
                gUpdateWhere = 7;
                CreateChar();
                break;
            case 'F':    // Form
                gUpdateWhere = 7;
                FormParty();
                break;
            case 'D':    // Disperse
                gUpdateWhere = 7;
                DisperseParty();
                break;
            case 'T':    // Terminate
                gUpdateWhere = 7;
                KillChar();
                break;
            case 27:     // esc
            case 'B':    // Back
            case 'M':    // Main Menu
                OrgDone = TRUE;
                break;
            default: theChar = '\n'; break;
        }
    }
    if (sRosterChanged) {
        ClearBottom();
        UPrint("\026" "  Saving the roster...", 9, 15);
        if (!save_game(FALSE)) {
            UPrint("\031" "No disk: roster not saved", 7, 17);
            ShowClickMessage();
            WaitKeyMouse();
        }
    }
}

void DrawOrganizeMenu(void) {
    if (Party[7] == 0) {   // none should belong to a party
        short i;
        for (i = 1; i < 21; i++) {
            Player[i][16] = 0;
        }
    }
    CenterMessage(33, 11);
    CenterMessage(40, 13);
    Message(34, 10, 15);
    Message(35, 10, 16);
    Message(36, 10, 17);
    Message(37, 10, 18);
    Message(38, 10, 19);
    Message(39, 10, 20);
}

void Examine(void) {
    ClearBottom();
    DrawCharacterList();
    ShowClickMessage();
    WaitKeyMouse();
}

void DrawCharacterList(void) {
    char slot, byte;
    CenterMessage(3, 10);
    for (slot = 1; slot < 21; slot++) {
        ty = slot + 11 + ((slot > 10) * -10);
        tx = 1 + (slot < 10) + ((slot > 10) * 20);
        UPrintNum(slot, tx, ty);
        if (Player[slot][0] != 0) {
            if (Player[slot][16] != 0) {
                UPrintChar('*', tx, ty);
            } else {
                UPrintChar('-', tx, ty);
            }
            UPrintChar(Player[slot][24], tx, ty);
            UPrintChar(Player[slot][22], tx, ty);
            UPrintChar(Player[slot][23], tx, ty);
            UPrintChar(Player[slot][17], tx, ty);
            tx++;
            for (byte = 0; byte < 13; byte++) {
                if (Player[slot][byte] != 0) {
                    UPrintChar(Player[slot][byte], tx, ty);
                }
            }
        } else {
            UPrint("\002" "--", tx + 1, ty);
        }
    }
}

void FormParty(void) {
    short input, byte;
    Boolean valid;
    ClearBottom();
    CenterMessage(4, 11);
    if (Party[7] != 0) {
        CenterMessage(5, 14);
        ShowClickMessage();
        WaitKeyMouse();
        return;
    }
    DrawCharacterList();
    for (byte = 0; byte < 64; byte++) {
        Party[byte] = 0;
    }
    ClearBottom();
    CenterMessage(4, 11);
    Message(6, 15, 14);
    Message(7, 15, 15);
    Message(8, 15, 16);
    Message(9, 15, 17);
    for (byte = 1; byte < 5; byte++) {
        valid = TRUE;
        input = UInputNum(24, 13 + byte);
        if (byte > 1 && input == 0)
            goto form1;
        if (input < 1 || input > 20 || Player[input][0] == 0) {
            CenterMessage(10, 20);
            valid = FALSE;
        } else if (Player[input][16] != 0) {
            CenterMessage(41, 20);
            valid = FALSE;
        }
        if (valid == TRUE) {
            Party[2] = byte;
            Party[byte + 6] = input;
            Player[input][16] = 255;
        } else {
            ShowClickMessage();
            WaitKeyMouse();
            for (byte = 0; byte < 17; byte++) {
                Party[byte] = 0;
            }
            for (byte = 1; byte < 21; byte++) {
                Player[byte][16] = 0;
            }
            return;
        }
    }
form1:
    for (byte = 1; byte <= Party[2]; byte++) {
        Player[Party[byte + 6]][16] = 255;
    }
    Party[3] = 0;
    Party[1] = 0x7E;
    Party[6] = 255;
    xpos = 42;
    ypos = 20;
    Party[4] = xpos;
    Party[5] = ypos;
    ResetSosaria();
    GetMiscStuff(0);
    sRosterChanged = TRUE;
    CenterMessage(12, 20);
    ShowClickMessage();
    WaitKeyMouse();
}

void DisperseParty(void) {
    char byte;
    ClearBottom();
    CenterMessage(13, 13);
    for (byte = 1; byte < 21; byte++) {
        Player[byte][16] = 0;
    }
    if (Party[7] == 0) {
        CenterMessage(14, 16);
    } else {
        for (byte = 0; byte < 17; byte++) {
            Party[byte] = 0;
        }
        sRosterChanged = TRUE;
        CenterMessage(15, 16);
    }
    ShowClickMessage();
    WaitKeyMouse();
}

static Boolean PickFromList(short arr, short count, short x, short y, unsigned char *out, const unsigned char *keys) {
    // show the list, let the player press the first letter of an entry
    Str255 s;
    short i;
    char k;
    for (i = 0; i < count; i++) {
        GetPascalStringFromArrayByIndex(s, arr, i);
        UPrint(s, x + (i / 6) * 11, y + (i % 6));
    }
    while (1) {
        k = WaitKeyMouse();
        if (k == 27)
            return FALSE;
        if (k >= 'a' && k <= 'z')
            k -= 32;
        for (i = 0; i < count; i++) {
            GetPascalStringFromArrayByIndex(s, arr, i);
            if ((keys ? keys[i] : s[1]) == k) {
                *out = k;
                return TRUE;
            }
        }
    }
}

void CreateChar(void) {
    short byte, player, input, points, i;
    Str255 tempStr;
    unsigned char ch;

    ClearBottom();
    CenterMessage(16, 11);
    Message(17, 14, 13);
    player = UInputNum(21, 13);
    if (player < 1 || player > 20) {
        CenterMessage(18, 16);
        ShowClickMessage();
        WaitKeyMouse();
        return;
    }
    if (Player[player][0] != 0) {
        CenterMessage(19, 16);
        ShowClickMessage();
        WaitKeyMouse();
        return;
    }
    for (byte = 0; byte < 64; byte++)
        Player[player][byte] = 0;

    // Name
    ClearBottom();
    CenterMessage(16, 11);
    UPrint("\005" "Name:", 4, 13);
    UInputText(10, 13, tempStr, 13, FALSE);
    if (tempStr[0] == 0)
        goto aborted;
    for (i = 0; i < tempStr[0]; i++)
        Player[player][i] = tempStr[i + 1];
    UPrint(tempStr, 10, 13);

    // Sex
    UPrint("\004" "Sex:", 4, 14);
    UPrint("\024" "(M)ale (F)emale (O)ther", 10, 15);
    while (1) {
        ch = WaitKeyMouse();
        if (ch >= 'a') ch -= 32;
        if (ch == 27) goto aborted;
        if (ch == 'M' || ch == 'F' || ch == 'O') break;
    }
    txt_clear(10, 15, 40, 16);
    Player[player][24] = ch;
    UPrint(ch == 'M' ? "\004" "Male" : ch == 'F' ? "\006" "Female" : "\005" "Other", 10, 14);

    // Race
    UPrint("\005" "Race:", 4, 16);
    if (!PickFromList(STR_RACES, 5, 10, 17, &ch, NULL))
        goto aborted;
    txt_clear(10, 17, 40, 23);
    Player[player][22] = ch;
    for (i = 0; i < 5; i++) {
        GetPascalStringFromArrayByIndex(tempStr, STR_RACES, i);
        if (tempStr[1] == ch)
            UPrint(tempStr, 10, 16);
    }

    // Class (careerTable holds the key letters)
    UPrint("\005" "Type:", 4, 17);
    if (!PickFromList(STR_CLASSES, 11, 10, 18, &ch, careerTable))
        goto aborted;
    txt_clear(10, 18, 40, 24);
    Player[player][23] = ch;
    for (i = 0; i < 11; i++) {
        if (careerTable[i] == ch) {
            GetPascalStringFromArrayByIndex(tempStr, STR_CLASSES, i);
            UPrint(tempStr, 10, 17);
        }
    }

    // Attributes: 50 points, 5..25 each
statsAgain:
    points = 50;
    UPrint("\020" "Strength........", 4, 18);
    UPrint("\020" "Dexterity.......", 4, 19);
    UPrint("\020" "Intelligence....", 4, 20);
    UPrint("\020" "Wisdom..........", 4, 21);
    txt_clear(20, 18, 40, 23);
    UPrint("\011" "Points:50", 28, 13);
    for (i = 0; i < 4; i++) {
        input = UInputNum(20, 18 + i);
        if (input > 25 || input < 5 || input > points ||
            (i == 3 && input != points)) {
            UPrint("\026" "5-25 each, 50 in total", 9, 22);
            Delay(90, nil);
            txt_clear(1, 22, 39, 23);
            goto statsAgain;
        }
        UPrintNum(input, 20, 18 + i);
        points -= input;
        Player[player][18 + i] = input;
        ShowPoints(points);
    }
    UPrint("\006" "O.K.? ", 4, 22);
    while (1) {
        ch = WaitKeyMouse();
        if (ch >= 'a') ch -= 32;
        if (ch == 'Y') break;
        if (ch == 'N' || ch == 27) goto aborted;
    }

    Player[player][17] = 'G';    // Good Health
    Player[player][27] = 100;    // Current Hit Points
    Player[player][29] = 100;    // Max Hit Points
    Player[player][32] = 1;
    Player[player][33] = 50;     // Food
    Player[player][36] = 150;    // Gold Pieces
    Player[player][41] = 1;      // Cloth
    Player[player][40] = 1;      // pre-readied
    Player[player][49] = 1;      // Dagger
    Player[player][48] = 1;      // pre-readied
    sRosterChanged = TRUE;
    ClearBottom();
    CenterMessage(21, 16);
    ShowClickMessage();
    WaitKeyMouse();
    return;

aborted:
    for (byte = 0; byte < 64; byte++)
        Player[player][byte] = 0;
    ClearBottom();
    CenterMessage(20, 16);
    ShowClickMessage();
    WaitKeyMouse();
}

void ShowPoints(short points) {
    UPrint("\003" "   ", 35, 13);
    UPrintNum(points, 35, 13);
}

void KillChar(void) {
    short input;
    char byte;
    ClearBottom();
    DrawCharacterList();
    Message(22, 1, 23);
    input = UInputNum(12, 23);
    ClearBottom();
    CenterMessage(22, 13);
    if ((input < 1) || (input > 20)) {
        CenterMessage(18, 16);
    } else if (Player[input][0] == 0) {
        CenterMessage(23, 16);
    } else if (Player[input][16] != 0) {
        CenterMessage(24, 16);
    } else {
        for (byte = 0; byte < 64; byte++) {
            Player[input][byte] = 0;
        }
        sRosterChanged = TRUE;
        CenterMessage(25, 16);
    }
    ShowClickMessage();
    WaitKeyMouse();
}

void Game(void) {
    Boolean key;
    int count;
    long time;

    ClearScreen();
    lastCard = 0x1E;
    GetSosaria();
    gUpdateWhere = 3;
    DrawFrame(1);
    ClearUpdatePort();
    ox = xpos - 1;
    oy = ypos - 1;
    gTimeNegate = 0;
    gSongPlaying = 0;
    gSongCurrent = gSongNext = 1;
    LWEnableMenuItem(gFileMenu, ABORTID);
    InitCursor();
    ShowChars(true);
    while (!gDone) {
        //      if (gUpdateWhere==3) gSongNext = 1;
        PH_START();
        DrawMap(xpos, ypos);
        PH_END(0);
        gResurrect = FALSE;
        ShowChars(false);
        PH_END(1);
        PH_STOP();
        CheckAllDead();
        DrawPrompt();
        gMouseState = 1;
        count = 60; /* SUPPOSED TO BE 0x25! */
        Boolean allowDiagonal = !(PREF_NODIAGONALS);
        while (count > 0) {
            if (!kb_ready())    /* typed ahead: the turn comes first */
                WhirlPool();
            //FullUpdate();
            key = GetKeyMouse(0);
            if (key)
                count = 0;
            count--;
            if (count == 40)
                DoAutoHeal();
        }
        if (gDone)
            return;
        if (!key)
            gKeyPress = ' ';
        if (gKeyPress > 95)
            gKeyPress -= 32;
        PH_START();
        if ((gKeyPress >= 'A') && (gKeyPress <= 'Z')) {
            LetterCommand(gKeyPress);
            PH_END(2);
            Routine6E35();
            PH_END(3);
            PH_STOP();
        } else {
            switch (gKeyPress) {
                case ' ': Pass(); break;
                case 28: West(); break;
                case 29: East(); break;
                case 30: North(); break;
                case 31: South(); break;
#ifdef PROF
                case '=': ProfShow(); break;
                case '.': DebugWarp(); break;
                case ',': ProfBench(); break;
#endif
                case '4': West(); break;
                case '6': East(); break;
                case '8': North(); break;
                case '2': South(); break;
                case '1':
                    if (allowDiagonal)
                        SouthWest();
                    break;
                case '3':
                    if (allowDiagonal)
                        SouthEast();
                    break;
                case '7':
                    if (allowDiagonal)
                        NorthWest();
                    break;
                case '9':
                    if (allowDiagonal)
                        NorthEast();
                    break;
                default: break;
            }
            PH_END(2);
            Routine6E35();
            PH_END(3);
            PH_STOP();
        }
    }
}

#ifdef PROF
extern u16 profMax, profFrom, profFromBank, profTo, profToBank;
void prof_reset(void);
static char *PutHex(char *p, u16 v) {
    short i;
    for (i = 12; i >= 0; i -= 4) {
        u16 n = (v >> i) & 15;
        *p++ = n < 10 ? '0' + n : 'A' + n - 10;
    }
    return p;
}
/* test builds only: '.' then four digits XXYY moves the party there */
void DebugWarp(void) {
    short i, v[4];
    for (i = 0; i < 4; i++) {
        v[i] = WaitKeyMouse() - '0';
        if (v[i] < 0 || v[i] > 9)
            return;
    }
    if (v[0] + v[1] + v[2] + v[3] == 36) {    /* 9999: clear the map's monsters */
        for (i = 0; i < 32; i++) {
            if (Monsters[i]) {
                PutXYVal(Monsters[i + TILEON], Monsters[i + XMON], Monsters[i + YMON]);
                Monsters[i] = Monsters[i + HPMON] = 0;
            }
        }
        UPrintWin("\011" "\nCleared\n");
        return;
    }
    if (Party[3] == 1 && v[0] == 9 && v[1] == 8) {    /* .980N: dungeon level N */
        if (v[3] >= 1 && v[3] <= 8)
            dungeonLevel = v[3] - 1;
        UPrintWin("\006" "\nWarp\n");
        return;
    }
    xpos = v[0] * 10 + v[1];
    ypos = v[2] * 10 + v[3];
    UPrintWin("\006" "\nWarp\n");
}
u8 kbLog[16], kbLogN;
u16 profLoads;
void ProfBench(void) {
    /* frames for 16 of each: message window scroll, a 5-letter message,
       DrawMap of an unchanged view, DrawMoonGateStuff, a message line */
    u16 t[6], i;
    char buf[40], *p = buf + 1;
    t[0] = TickCount();
    for (i = 0; i < 16; i++)
        txt_scroll_msg();
    t[1] = TickCount();
    for (i = 0; i < 16; i++)
        UPrintWin("\005" "South");
    t[2] = TickCount();
    for (i = 0; i < 16; i++)
        DrawMap(xpos, ypos);
    t[3] = TickCount();
    for (i = 0; i < 16; i++)
        DrawMoonGateStuff();
    t[4] = TickCount();
    for (i = 0; i < 16; i++)
        UPrintMessage(25);
    t[5] = TickCount();
    for (i = 0; i < 5; i++) {
        p = PutHex(p, t[i + 1] - t[i]);
        *p++ = ' ';
    }
    buf[0] = p - buf - 1;
    UPrintWin(buf);
}

void ProfShow(void) {
    /* six lines, all that fits in the message window:
       phase frames three to a line (0-11, or 12-15 in a dungeon), then
       frames since the last '=', the longest poll gap and where it ended
       (bank:address), then the last 16 keys read */
    char buf[200], *p = buf + 1;
    short i, n = 0;
    *p++ = '\n';
    for (i = (Party[3] == 1) ? 12 : 0; i < ((Party[3] == 1) ? PH_N : 12); i++) {
        p = PutHex(p, phSum[i]);
        phSum[i] = 0;
        *p++ = (++n % 3) ? ' ' : '\n';
    }
    if (n % 3)
        p[-1] = '\n';
    {
        static u16 lastShow;
        u16 now = TickCount();
        p = PutHex(p, now - lastShow);   /* frames since the last '=' */
        lastShow = now;
    }
    *p++ = ' ';
    p = PutHex(p, profMax);
    *p++ = '\n';
    p = PutHex(p, profLoads);        /* tile pattern loads */
    profLoads = 0;
    *p++ = ' ';
    p = PutHex(p, profToBank);
    *p++ = ':';
    p = PutHex(p, profTo);           /* where the longest gap ended */
    *p++ = '\n';
    for (i = 0; i < 16; i++) {    /* the last keys read, oldest first */
        u8 c = kbLog[(kbLogN + i) & 15];
        *p++ = (c >= ' ' && c < 127) ? c : '?';
    }
    buf[0] = p - buf - 1;
    UPrintWin(buf);
    prof_reset();
}
#endif

void StillDownPause(void) {
    long time = TickCount() + 1;

    Routine6E35();
    if (PREF_SPEEDUNCONSTRAIN)
        return;
    IdleUntil(time);
    //time = TickCount()+2;
    //while (TickCount()<time) { }
}

void LetterCommand(short key) {
    switch (key) {
        case 'A': Attack(); break;
        case 'B': Board(); break;
        case 'C': Cast(0, 0); break;
        case 'D': Descend(); break;
        case 'E': Enter(); break;
        case 'F': Fire(); break;
        case 'G': GetChest(0, 0); break;
        case 'H': HandEquip(0, 0, 0, 0, 0); break;
        case 'I': Ignite(); break;
        case 'J': JoinGold(0); break;
        case 'K': Klimb(); break;
        case 'L': Look(); break;
        case 'M': ModifyOrder(); break;
        case 'N': NegateTime(0, 0); break;
        case 'O': OtherCommand(0); break;
        case 'P': PeerGem(); break;
        case 'Q': QuitSave(0); break;
        case 'R': ReadyWeapon(0, 0); break;
        case 'S': Steal(); break;
        case 'T': Transact(); break;
        case 'U': Unlock(); break;
        case 'V': Volume(); break;
        case 'W': WearArmour(0, 0); break;
        case 'X': Exit(); break;
        case 'Y': Yell(0); break;
        case 'Z': Stats(0, 0); break;
    }
}

/* ------------------- Run-time game code begins here ------------------------ */

void Pass(void) {
    UPrintMessage(23);
}

void North(void) {
    UPrintMessage(24);
    if (ValidTrans(1) == 0) {
        NoGo();
    } else {
        if (ValidDir(GetXYVal(xpos, ypos - 1)) == 0) {
            NoGo();
        } else {
            ypos--;
            ypos = MapConstrain(ypos);
        }
    }
}

void South(void) {
    UPrintMessage(25);
    if (ValidTrans(3) == 0) {
        NoGo();
    } else {
        if (ValidDir(GetXYVal(xpos, ypos + 1)) == 0) {
            NoGo();
        } else {
            ypos++;
            ypos = MapConstrain(ypos);
        }
    }
}

void East(void) {
    gHorseFacingEast = true;
    UPrintMessage(26);
    PH_END(8);
    if (ValidTrans(2) == 0) {
        NoGo();
    } else {
        if (ValidDir(GetXYVal(xpos + 1, ypos)) == 0) {
            NoGo();
        } else {
            xpos++;
            xpos = MapConstrain(xpos);
        }
    }
}

void West(void) {
    gHorseFacingEast = false;
    UPrintMessage(27);
    PH_END(8);
    if (ValidTrans(4) == 0) {
        NoGo();
    } else {
        if (ValidDir(GetXYVal(xpos - 1, ypos)) == 0) {
            NoGo();
        } else {
            xpos--;
            xpos = MapConstrain(xpos);
        }
    }
}

void SouthEast(void) {
    gHorseFacingEast = true;
    UPrintMessage(251);
    if ((ValidTrans(2) == 0) || (ValidTrans(3) == 0)) {
        NoGo();
    } else {
        if (ValidDir(GetXYVal(xpos + 1, ypos + 1)) == 0) {
            NoGo();
        } else {
            ypos++;
            ypos = MapConstrain(ypos);
            xpos++;
            xpos = MapConstrain(xpos);
        }
    }
}

void SouthWest(void) {
    gHorseFacingEast = false;
    UPrintMessage(250);
    if ((ValidTrans(3) == 0) || (ValidTrans(4) == 0)) {
        NoGo();
    } else {
        if (ValidDir(GetXYVal(xpos - 1, ypos + 1)) == 0) {
            NoGo();
        } else {
            ypos++;
            ypos = MapConstrain(ypos);
            xpos--;
            xpos = MapConstrain(xpos);
        }
    }
}

void NorthEast(void) {
    gHorseFacingEast = true;
    UPrintMessage(253);
    if ((ValidTrans(1) == 0) || (ValidTrans(2) == 0)) {
        NoGo();
    } else {
        if (ValidDir(GetXYVal(xpos + 1, ypos - 1)) == 0) {
            NoGo();
        } else {
            ypos--;
            ypos = MapConstrain(ypos);
            xpos++;
            xpos = MapConstrain(xpos);
        }
    }
}

void NorthWest(void) {
    gHorseFacingEast = false;
    UPrintMessage(252);
    if ((ValidTrans(1) == 0) || (ValidTrans(4) == 0)) {
        NoGo();
    } else {
        if (ValidDir(GetXYVal(xpos - 1, ypos - 1)) == 0) {
            NoGo();
        } else {
            ypos--;
            ypos = MapConstrain(ypos);
            xpos--;
            xpos = MapConstrain(xpos);
        }
    }
}

void Attack(void) {
    short monNum;

    UPrintMessage(28);
    GetDirection(0);
    monNum = MonsterHere(xs, ys);
    if (monNum == 255) {
        NotHere();
        return;
    }
    AttackCode(monNum);
}

void AttackCode(short whichMon) { /* $52B3 */
    short tileon;
    DrawMap(xpos, ypos);
    xs = Monsters[whichMon + XMON];
    ys = Monsters[whichMon + YMON];
    tileon = Monsters[whichMon + TILEON];
    if (tileon != 0) {
        tileon = ((tileon / 4) & 0x03) + 0x24;
    }
    PutXYVal(tileon, xs, ys);
    gMonType = Monsters[whichMon] / 2;
    gMonVarType = Monsters[VARMON + whichMon];
    Monsters[whichMon] = 0;
    if (gMonType == 0x1E) { /* Pirate */
        if (Party[1] != 0x16)
            PutXYVal(0x2C, xs, ys);
    }
    Combat();
}

void Board(void) {
    short tileOn;
    if (Party[1] != 0x7E) { /* Not 'Ranger' shape? */
        UPrintMessage(29); /*Board*/
        What2();
    } else {
        tileOn = GetXYVal(xpos, ypos);
        if (tileOn == 0x28) { /* horse */
            PutXYVal(0x04, xpos, ypos); /* replace with grass */
            Party[1] = 0x14;
            UPrintMessage(30);
            PlaySfx(SFX_MOUNTHORSE);    // was 0xDB
        } else if (tileOn == 0x2C)                       /* ship */
        {
            PutXYVal(0x00, xpos, ypos); /* replace with water */
            Party[1] = 0x16;
            UPrintMessage(31);
        } else {
            UPrintMessage(29); /*Board*/
            What2();
        }
    }
}

/* See UltimaSpellCombat.c for Cast() */

void Descend(void) {
    if (Party[16] == 0) {
        UPrintMessage(32);
        What2();
        return;
    }
    NotHere();
}

void Enter(void) {
    short x, placeNum, tile, newval, chnum;
    Str255 str, addStr;

    //  UPrintMessage(33);
    if (Party[3] != 0xFF && Party[3] != 00) {
        UPrintMessage(33);
        What();
        return;
    }
    if (Party[3] == 00) {
        Party[4] = xpos;
        Party[5] = ypos;
        placeNum = 666;
        for (x = 0; x < 20; x++) {   // LocationX/Y hold 20 entries
            if (xpos == LocationX[x] && ypos == LocationY[x])
                placeNum = x;
        }
        if (placeNum == 666) {
            UPrintMessage(33);
            What2();
            return;
        }
        zp[0xE3] = xpos;
        zp[0xE4] = ypos;
        tile = GetXYVal(xpos, ypos) / 2;
        if (tile == 0x0A) { /* Dungeon */
            GetPascalStringFromArrayByIndex(str, STR_MESSAGES, 32);
            GetPascalStringFromArrayByIndex(addStr, STR_MESSAGES, 33);
            AddString(str, addStr);
            UPrintWin(str);
            newval = 1;
            dungeonLevel = 0;
            xpos = 1;
            ypos = 1;
            heading = 1;
            goto enterdone;
        }
        if (tile == 0x0C) { /* Town */
            GetPascalStringFromArrayByIndex(str, STR_MESSAGES, 32);
            GetPascalStringFromArrayByIndex(addStr, STR_MESSAGES, 34);
            AddString(str, addStr);
            UPrintWin(str);
            newval = 2;
            ypos = 32;
            xpos = 1;
            heading = 2;
            goto enterdone;
        }
        if (tile == 0x0E) { /* Castle */
            GetPascalStringFromArrayByIndex(str, STR_MESSAGES, 32);
            GetPascalStringFromArrayByIndex(addStr, STR_MESSAGES, 35);
            AddString(str, addStr);
            UPrintWin(str);
            newval = 3;
            xpos = 32;
            ypos = 62;
            zp[0x0F] = 2;
            goto enterdone;
        }
        What2();
        return;
    }
    if (Party[3] == 0xFF) {   // Ambrosia
        if (GetXYVal(xpos, ypos) != 0xF8) {
            UPrintMessage(33);
            What2();
            return;
        }
        //      UPrintMessage(37);
        GetPascalStringFromArrayByIndex(str, STR_MESSAGES, 32);
        GetPascalStringFromArrayByIndex(addStr, STR_MESSAGES, 36);
        AddString(str, addStr);
        UPrintWin(str);
        chnum = GetChar();
        if (chnum < 1 || chnum > 4) {
            PlaySfx(SFX_ERROR1);
            return;
        }
        if (CheckAlive(chnum - 1) == FALSE) {
            Incap();
            return;
        }
        gSongCurrent = gSongNext = 0x0A;
        Shrine(chnum);
        gSongNext = 0x0B;
        return;
    }
enterdone: /* $59C9 */
    gSongCurrent = gSongNext = 0;
    if (PREF_AUTOSAVE) {
        PutRoster();
        PutParty();
        PutSosaria();
    } else
        PushSosaria();

    if (placeNum > 18) {
        LoadUltimaMap(BASERES + placeNum + 3);
    } else {
        LoadUltimaMap(BASERES + placeNum);
    }
    Party[3] = newval;
    if (Party[3] == 1) {   // Dungeon
        gSongNext = 1;
        DungeonStart(0);
        Routine6E6B();
        return;
    }
    if (Party[3] == 2) {   // Town
        gSongNext = 2;
        return;
    }
    if (placeNum != 1) {
        gSongNext = 3;
        return;
    }
    if (Party[16] == 1) {
        SafeExodus();
    }
    gSongCurrent = 0;
    gSongNext = 7;
    return;
}

void Fire(void) {
    short x, value, store;
    UPrintMessage(38);
    if (Party[1] != 0x16) {
        What2();
    } else {
        UPrintMessage(39);
        GetDirection(0);
        PlaySfx(SFX_SHOOT);    // was 0xEA
        xs = xpos;
        ys = ypos;
        x = 4;
    fireloop:
        x--;
        if (x < 1) {
            DrawMap(xpos, ypos);
            return;
        }
        xs = MapConstrain(xs + dx);
        ys = MapConstrain(ys + dy);
        store = MonsterHere(xs, ys);
        if (store < 128)
            goto firehit;
        store = GetXYVal(xs, ys);
        if (store >= 0x24 && store < 0x28)
            gBallTileBackground = (store & 0x3) * 2;    // It's a chest, use whatever tile the chest is on.
        else
            gBallTileBackground = store / 2;
        PutXYVal(0xF4, xs, ys);
        DrawMap(xpos, ypos);
        DrawMapPause();
        PutXYVal(store, xs, ys);
        ScrollThings();
        goto fireloop;
    firehit:
        value = GetXYVal(xs, ys);
        short monster = MonsterHere(xs, ys);
        gBallTileBackground = (monster == 255) ? value : Monsters[monster + TILEON] / 2;
        PutXYVal(0xF4, xs, ys);
        DrawMap(xpos, ypos);
        PlaySfx(SFX_HIT);    // was 0xF7
        if (Monsters[store] == 0x3C && RandNum(0, 255) < 128) {
            PutXYVal(value, xs, ys);
            DrawTiles();
            return;
        }
        if (RandNum(0, 255) < 128) {
            PutXYVal(value, xs, ys);
            DrawTiles();
            return;
        } else {
            ShowHit(xs - xpos + 5, ys - ypos + 5, 0x7A, Monsters[store + TILEON] / 2);
            PrintMonster(Monsters[store] / 2, true, Monsters[store + VARMON]);
            UPrintMessage(117);
            PutXYVal(Monsters[store + TILEON], xs, ys);
            Monsters[store] = 0;
        }
    }
}

void GetChest(short spell, short chnum) {
    char tile;
    short rosNum, gold, wpn, arm, x;
    Str32 str1, str2;

    if (spell == 2) {
        rosNum = Party[6 + chnum];
        goto GetChestBooty;
    }
    if (spell == 0) {
        m5BDC = 0xFF;
        UPrintMessage(40);
        chnum = GetChar();
        if (chnum < 1 || chnum > 4) {
            UPrintMessage(41);
            PlaySfx(SFX_ERROR1);
            return;
        }
        if (CheckAlive(chnum - 1) == FALSE) {
            Incap();
            return;
        }
    }
    rosNum = Party[6 + chnum];
    xs = xpos;
    ys = ypos;
    if (Party[3] != 1) { /* party not in dungeon */
        tile = GetXYVal(xpos, ypos);
        if ((tile < 0x24) || (tile > 0x27)) { /* izzit not a chest? */
            NotHere();
            return;
        }
        tile = (tile & 0x3) * 4;
        if (tile == 0)
            tile = 0x20;
        PutXYVal(tile, xpos, ypos);
    } else { /* party in dungeon */
        if (GetXYDng(xpos, ypos) != 0x40) {
            NotHere();
            return;
        }
        PutXYDng(0, xpos, ypos);
    }
    if ((m5BDC == 0) || (RandNum(0, 255) > 127))
        goto GetChestBooty;
    switch ((RandNum(0, 255) & RandNum(0, 255)) & 0x03) {
        case 0:
            UPrintMessage(42);
            if (StealDisarmFail(rosNum) == FALSE) {
                UPrintMessage(46);
                PlaySfx(SFX_OUCH);    // was 0xFA
                goto GetChestBooty;
            } else {
                InverseChar(chnum - 1);
                PlaySfx(SFX_HIT);    // was 0xF7
                InverseChar(chnum - 1);
                HPSubtract(rosNum, RandNum(0, 255) & 0x37);
                goto GetChestBooty;
            }
        case 1:
            UPrintMessage(43);
            if (StealDisarmFail(rosNum) == FALSE) {
                UPrintMessage(46);
                PlaySfx(SFX_OUCH);    // was 0xFA
                goto GetChestBooty;
            } else {
                InverseChar(chnum - 1);
                PlaySfx(SFX_HIT);    // was 0xF7
                InverseChar(chnum - 1);
                Player[rosNum][17] = 'P';
                goto GetChestBooty;
            }
        case 2:
            UPrintMessage(44);
            if (StealDisarmFail(rosNum) == FALSE) {
                UPrintMessage(46);
                PlaySfx(SFX_OUCH);    // was 0xFA
                goto GetChestBooty;
            } else {
                BombTrap();
                return;
            }
        case 3:
            UPrintMessage(45);
            if (StealDisarmFail(rosNum) == FALSE) {
                UPrintMessage(46);
                PlaySfx(SFX_OUCH);    // was 0xFA
                goto GetChestBooty;
            } else {
                for (x = 0; x < 4; x++) {
                    if (CheckAlive(x) == TRUE) {
                        InverseChar(x);
                        PlaySfx(SFX_HIT);    // was 0xF7
                        InverseChar(x);
                        Player[Party[7 + x]][17] = 'P';
                    }
                }
                goto GetChestBooty;
            }
    }
GetChestBooty:
    PlaySfx(SFX_CREAK);    // was 0xEB
    GetPascalStringFromArrayByIndex(str1, STR_MESSAGES, 46);
    gold = RandNum(0, 100);
    if (gold < 30)
        gold += 30;
    NumToString(gold, str2);
    AddString(str1, str2);
    str1[++str1[0]] = '\n';
    UPrintWin(str1);
    //  UPrintNumPad(gold,2);
    //  UPrintWin("\001" "\n");
    if (AddGold(rosNum, gold, TRUE) == FALSE) {
        UPrintMessage(48);
        PlaySfx(SFX_ERROR1);
    }
    if (RandNum(0, 255) > 63)
        return;
    wpn = RandNum(0, 255);
    if (wpn < 128) {
        wpn = (RandNum(0, 255) & wpn) & 0x07;
        if (wpn != 0) {
            GetPascalStringFromArrayByIndex(str1, STR_MESSAGES, 48);
            GetPascalStringFromArrayByIndex(str2, STR_WEAPONSARMOUR, wpn);
            AddString(str1, str2);
            str1[++str1[0]] = '\n';
            UPrintWin(str1);
            AddItem(rosNum, 48 + wpn, 1);
            return;
        }
    }
    arm = RandNum(0, 255);
    if (arm < 128) {
        arm = (RandNum(0, 255) & arm) & 0x03;
        if (arm != 0) {
            GetPascalStringFromArrayByIndex(str1, STR_MESSAGES, 49);
            GetPascalStringFromArrayByIndex(str2, STR_WEAPONSARMOUR, arm + 16);
            AddString(str1, str2);
            str1[++str1[0]] = '\n';
            UPrintWin(str1);
            AddItem(rosNum, 40 + arm, 1);
        }
    }
}

void BombTrap(void) { /* $5C63 */
    short chnum;
    for (chnum = 0; chnum < Party[2]; chnum++) {
        if (CheckAlive(chnum) == TRUE) {
            InverseChar(chnum);
            ForceUpdateMain();
            PlaySfx(SFX_HIT);    // was 0xF7
            InverseChar(chnum);
            HPSubtract(Party[7 + chnum], RandNum(0, 255) & 0x77);
            HPSubtract(Party[7 + chnum], (zp[0x13] + 1) * 8);
            ForceUpdateMain();
        }
    }
    ShowChars(false);
}

void HandEquip(short chnum1, short chnum2, short item, short what2, short value) { /* $5D8F */
    Boolean preset;
    short rosNum1, rosNum2, i, toAmount, fromAmount;

    preset = (chnum1 > 0);
    if (!preset) {   // Standard mode, ask for everything
        UPrintMessage(51);
        chnum1 = GetChar();
        if (chnum1 < 1 || chnum1 > 4) {
            UPrintMessage(41);
            PlaySfx(SFX_ERROR1);
            return;
        }
        if (!Player[Party[6 + chnum1]][17]) {
            UPrintMessage(41);
            PlaySfx(SFX_ERROR1);
            return;
        }
        UPrintMessage(52);
        chnum2 = GetChar();
        if (chnum2 < 1 || chnum2 > 4) {
            UPrintMessage(41);
            PlaySfx(SFX_ERROR1);
            return;
        }
        if (!Player[Party[6 + chnum2]][17]) {
            UPrintMessage(41);
            PlaySfx(SFX_ERROR1);
            return;
        }
    }
    if (chnum1 == chnum2) {
        PlaySfx(SFX_ERROR1);
        return;
    }    // hand to-from same char
    rosNum1 = Party[6 + chnum1];
    rosNum2 = Party[6 + chnum2];
    if (!Player[rosNum1][17] || !Player[rosNum2][17]) {
        PlaySfx(SFX_ERROR1);
        return;
    }
    if (!preset) {
        UPrintMessage(53);
        item = GetKey();
    }

    switch (item) {
        case 'F':
            if (!preset) {
                UPrintMessage(54);
                value = UInputBigNum(tx, ty);
                UPrintWin("\001" "\n");
            }
            fromAmount = (Player[rosNum1][32] * 100) + Player[rosNum1][33];
            toAmount = (Player[rosNum2][32] * 100) + Player[rosNum2][33];
            if (value > fromAmount) {
                UPrintMessage(55);
                PlaySfx(SFX_ERROR1);
                return;
            }
            if (toAmount + value > 9999) {
                UPrintMessage(56);
                PlaySfx(SFX_ERROR1);
                return;
            }
            fromAmount -= value;
            toAmount += value;
            Player[rosNum1][32] = fromAmount / 100;
            Player[rosNum1][33] = fromAmount - (Player[rosNum1][32] * 100);
            Player[rosNum2][32] = toAmount / 100;
            Player[rosNum2][33] = toAmount - (Player[rosNum2][32] * 100);
            if (!preset)
                UPrintMessage(57);
            break;
        case 'G':
            if (!preset) {
                UPrintMessage(54);
                value = UInputBigNum(tx, ty);
                UPrintWin("\001" "\n");
            }
            fromAmount = (Player[rosNum1][35] * 256) + Player[rosNum1][36];
            toAmount = (Player[rosNum2][35] * 256) + Player[rosNum2][36];
            if (value > fromAmount) {
                UPrintMessage(55);
                PlaySfx(SFX_ERROR1);
                return;
            }
            if (toAmount + value > 9999) {
                UPrintMessage(56);
                PlaySfx(SFX_ERROR1);
                return;
            }
            fromAmount -= value;
            toAmount += value;
            Player[rosNum1][35] = fromAmount / 256;
            Player[rosNum1][36] = fromAmount - (Player[rosNum1][35] * 256);
            Player[rosNum2][35] = toAmount / 256;
            Player[rosNum2][36] = toAmount - (Player[rosNum2][35] * 256);
            if (!preset)
                UPrintMessage(57);
            break;
        case 'E':
            if (!preset) {
                UPrintMessage(58);
                what2 = GetKey();
            }
            i = 0;
            if (what2 == 'G')
                i = 37;
            if (what2 == 'K')
                i = 38;
            if (what2 == 'P')
                i = 39;
            if (what2 == 'T')
                i = 15;
            if (i == 0) {
                UPrintMessage(59);
                PlaySfx(SFX_ERROR1);
                return;
            }
            if (!preset) {
                UPrintMessage(60);
                value = UInputNum(tx, ty);
                UPrintWin("\001" "\n");
            }
            if (value > Player[rosNum1][i]) {
                UPrintMessage(55);
                PlaySfx(SFX_ERROR1);
                return;
            }
            if (value + Player[rosNum2][i] > 99) {
                UPrintMessage(56);
                PlaySfx(SFX_ERROR1);
                return;
            }
            Player[rosNum1][i] -= value;
            Player[rosNum2][i] += value;
            if (Player[rosNum2][i] > 99)
                Player[rosNum2][i] = 99;
            if (!preset)
                UPrintMessage(57);
            break;
        case 'W':
            if (!preset) {
                UPrintMessage(61);
                what2 = GetKey();
            }
            if (what2 < 'B' || what2 > 'P') {
                if (!preset)
                    UPrintMessage(59);
                PlaySfx(SFX_ERROR1);
                return;
            }
            what2 -= 'A';
            if (Player[rosNum1][48] == what2 && Player[rosNum1][48 + what2] < 2) {
                if (!preset)
                    UPrintMessage(63);
                PlaySfx(SFX_ERROR1);
                return;
            }
            if (Player[rosNum1][48 + what2] == 0) {
                if (!preset)
                    UPrintMessage(59);
                PlaySfx(SFX_ERROR1);
                return;
            }
            Player[rosNum1][48 + what2]--;
            Player[rosNum2][48 + what2]++;
            if (Player[rosNum2][48 + what2] > 99)
                Player[rosNum2][48 + what2] = 99;
            if (!preset)
                UPrintMessage(57);
            break;
        case 'A':
            if (!preset) {
                UPrintMessage(62);
                what2 = GetKey();
            }
            if (what2 < 'B' || what2 > 'H') {
                UPrintMessage(59);
                PlaySfx(SFX_ERROR1);
                return;
            }
            what2 -= 'A';
            if (Player[rosNum1][40] == what2 && Player[rosNum1][40 + what2] < 2) {
                if (!preset)
                    UPrintMessage(63);
                PlaySfx(SFX_ERROR1);
                return;
            }
            if (Player[rosNum1][40 + what2] == 0) {
                if (!preset)
                    UPrintMessage(59);
                PlaySfx(SFX_ERROR1);
                return;
            }
            Player[rosNum1][40 + what2]--;
            Player[rosNum2][40 + what2]++;
            if (Player[rosNum2][40 + what2] > 99)
                Player[rosNum2][40 + what2] = 99;
            if (!preset)
                UPrintMessage(57);
            break;
        default:
            if (!preset)
                UPrintMessage(59);
            PlaySfx(SFX_ERROR1);
            break;
    }
}

void Ignite(void) { /* $5FF1 */
    short chnum, rosNum;
    UPrintMessage(64);
    if (Party[3] != 1) {
        NotHere();
        return;
    }
    UPrintMessage(65);
    chnum = GetChar();
    if (chnum < 1 || chnum > 4)
        return;
    rosNum = Party[6 + chnum];
    if (Player[rosNum][15] < 1) {
        UPrintMessage(67);
        return;
    }
    Player[rosNum][15]--;
    PlaySfx(SFX_TORCHIGNITE);    // was 0xDF
    gTorch = 255;
}

void JoinGold(short chnum) {   // 1-4, 0=ask
    short x, mainRosNum, rosNum, total, gold, transfer;

    if (!chnum) {
        UPrintMessage(66);
        chnum = GetChar();
    }
    if (chnum < 1 || chnum > 4) {
        UPrintMessage(41);
        PlaySfx(SFX_ERROR1);
    } else {
        mainRosNum = Party[6 + chnum];
        total = ((Player[mainRosNum][35]) * 256) + Player[mainRosNum][36];
        for (x = 1; x < 5; x++) {
            if (x != chnum) {
                rosNum = Party[6 + x];
                gold = ((Player[rosNum][35]) * 256) + Player[rosNum][36];
                transfer = gold;
                if (total + transfer > 9999) {
                    transfer = 9999 - total;
                }
                if (transfer > 0) {
                    total += transfer;
                    gold -= transfer;
                    Player[rosNum][35] = gold / 256;
                    Player[rosNum][36] = gold - (Player[rosNum][35] * 256);
                }
            }
        }
        Player[mainRosNum][35] = total / 256;
        Player[mainRosNum][36] = total - (Player[mainRosNum][35] * 256);
    }
}

void Klimb(void) {
    unsigned char keyPressed;

    if (Party[16] != 1 || Party[3] != 0) {
        UPrintMessage(68);
        What2();
        /*      // This code steps through EVERY 'talk' message.
        short person, perNum;
        PushSosaria();
        for (keyPressed=0; keyPressed<19; keyPressed++)
            {
            UPrintWin("\010" "\nPlace #"); UPrintNum(keyPressed, tx, ty); UPrintChar('\n', tx, ty);
            if (keyPressed>18) { LoadUltimaMap(BASERES+keyPressed+3); } else
                             { LoadUltimaMap(BASERES+keyPressed); }
            if (keyPressed>11) // Dungeon
                {
                for (person=1; person<=8; person++)
                    {
                    Speak(person, 23);
                    UPrintWin("\001" "\n");
                    if (CursorKey(false)=='q') person=32;
                    }
                }
            else
                {
                for (person=0; person<32; person++)
                    {
                    perNum = (Monsters[person+HPMON] & 0x0F);
                    if (Monsters[person]>0 && perNum>0)
                        {
                        Speak(perNum,Monsters[person]/4);
                        if (CursorKey(false)=='q') person=32;
                        }
                    }
                }
            UPrintWin("\020" "\n\nEnd of place #"); UPrintNum(keyPressed, tx, ty); UPrintChar('\n', tx, ty);
            if (CursorKey(false)=='q') keyPressed=32;
            }
        PullSosaria();
*/
    } else {
        UPrintWin("\015" "Kreate (Y/N):");
        keyPressed = GetKey();
        if (0) {
            int i;
            for (i = 0; i < 500; i++) {
                SpawnMonster();
            }
        }
    }
}

void Look(void) {
    short temp, mon;
    UPrintMessage(69);
    GetDirection(0);
    UPrintWin("\002" "->");
    temp = (GetXYVal(xs, ys));
    mon = MonsterHere(xs, ys);
    if (mon == 255) {
        PrintTile(temp / 4, false);
        if (temp > 0x30 && temp < 0x7C) {    // try to make it real a la SpawnMonster()
            Boolean madeReal = false;
            int i = 0;
            while (!madeReal && i < 32) {
                if (Monsters[i] == 0) {
                    Monsters[i] = temp;
                    Monsters[i + TILEON] = (temp < 0x40) ? 0x00 : 0x04;
                    Monsters[i + XMON] = xs;
                    Monsters[i + YMON] = ys;
                    Monsters[i + HPMON] = 0x40;    // Wander
                    Monsters[i + VARMON] = 0;
                    madeReal = true;
                }
                ++i;
            }
            if (madeReal)
                PutXYVal(GetXYVal(xs - 1, ys), xs, ys);
        }
    } else {    // plural if not in town or castle.
        PrintMonster(Monsters[mon] / 2, (Party[3] != 2 && Party[3] != 3), Monsters[mon + VARMON]);
    }
    UPrintWin("\001" "\n");
}

void ModifyOrder(void) {
    short chnum1, chnum2, temp;
    UPrintMessage(70);
    chnum1 = GetChar();
    if (chnum1 < 1 || chnum1 > 4) {
        UPrintMessage(71);
    } else {
        UPrintMessage(72);
        chnum2 = GetChar();
        if (chnum2 < 1 || chnum2 > 4 || chnum1 == chnum2) {
            UPrintMessage(71);
        } else {
            temp = Party[6 + chnum1];
            Party[6 + chnum1] = Party[6 + chnum2];
            Party[6 + chnum2] = temp;
            ShowChars(true);
            UPrintMessage(73);
        }
    }
}

void NegateTime(short mode, short chnum) {
    short rosNum;
    if (mode == 0) {
        UPrintMessage(74);
        chnum = GetChar();
        if (chnum < 1 || chnum > 4) {
            UPrintWin("\001" "\n");
            return;
        }
    }
    rosNum = Party[6 + chnum];
    if (Player[rosNum][39] < 1) {
        UPrintMessage(67);
        return;
    }
    Player[rosNum][39]--;
    gTimeNegate = 10;
}

/* OtherCommand() see UltimaMisc */

void PeerGem(void) {
    short chnum, rosnum;
    UPrintMessage(75);
    chnum = GetChar();
    if (chnum < 1 || chnum > 4) {
        UPrintWin("\001" "\n");
        return;
    }
    rosnum = Party[6 + chnum];
    UPrintWin("\001" "\n");
    if (Player[rosnum][37] < 1) {
        UPrintMessage(67);
    } else {
        Player[rosnum][37]--;
        DrawMiniMap();
    }
}

Boolean QuitSave(short mode) {   // 0 = verbose
    Str32 str, str2;

    if (mode == 0)
        UPrintMessage(76);
    if (Party[3] != 0) {
        if (mode == 0)
            UPrintMessage(77);
        if (mode == 0)
            PlaySfx(SFX_ERROR1);
        return FALSE;
    }

    long number = Party[14] * 1000000 + Party[13] * 10000L + Party[12] * 100 + Party[11];
    if (mode == 0) {
        GetPascalStringFromArrayByIndex(str2, STR_MESSAGES, 77);
        //GetIndString(str2, BASERES+12, 78);
        NumToString(number, str);
        AddString(str, str2);
        UPrintWin(str);
    }
    lastSaveNumberOfMoves = number;
    PutRoster();
    Party[4] = xpos;
    Party[5] = ypos;
    PutParty();
    if (!save_game(TRUE)) {
        if (mode == 0)
            UPrintWin("\022" "Disk error, NOT\nsaved!\n");
        return FALSE;
    }
    return TRUE;
}

void ReadyWeapon(short chnum, short weapon) {
    short rosNum, key, typeNum, x;
    Boolean preset = FALSE;

    if (chnum == 0) {
        UPrintMessage(79);
        chnum = GetChar();
    }
    if (chnum < 1 || chnum > 4) {
        UPrintMessage(41);
        PlaySfx(SFX_ERROR1);
        return;
    }
    if (weapon == 0) {
        UPrintMessage(80);
        key = WaitKeyMouse();
        if (key > 96)
            key -= 32;
        UPrintChar(key, wx, wy);
        weapon = key;
    } else {
        preset = TRUE;
    }
    if (weapon < 'A' || weapon > 'P') {
        UPrintMessage(81);
        PlaySfx(SFX_ERROR1);
        return;
    }
    rosNum = Party[6 + chnum];
    typeNum = 0;
    for (x = 0; x < 12; x++) {
        if (Player[rosNum][23] == careerTable[x])
            typeNum = x;
    }
    if (weapon != 'P' && weapon >= wpnUseTable[typeNum]) {
        UPrintMessage(82);
        PlaySfx(SFX_ERROR1);
        return;
    }
    weapon -= 'A';
    if ((weapon > 0) && (Player[rosNum][weapon + 48] < 1)) {
        UPrintMessage(81);
        PlaySfx(SFX_ERROR1);
    } else {
        Player[rosNum][48] = weapon;
        if (!preset) {
            Str255 outStr, readyStr;
            UPrintWin("\001" "\n");
            GetPascalStringFromArrayByIndex(outStr, STR_WEAPONSARMOUR, weapon);
            GetPascalStringFromArrayByIndex(readyStr, STR_MESSAGES, 82);
            //GetIndString(readyStr, BASERES+12, 83);
            AddString(outStr, readyStr);
            UPrintWin(outStr);
        }
    }
}

void Steal(void) { /* $66C5 */
    short chnum, rosNum, byte;
    UPrintMessage(84);
    chnum = GetChar();
    if (chnum < 1 || chnum > 4)
        return;
    if (CheckAlive(chnum - 1) == FALSE) {
        Incap();
        return;
    }
    rosNum = Party[6 + chnum];
    UPrintMessage(85);
    GetDirection(0);
    if (StealDisarmFail(rosNum) == TRUE) {
    fail:
        if ((RandNum(0, 255) & 0x03) != 0) {
            UPrintMessage(86);
            return;
        }
        for (byte = 63; byte >= 0; byte--) {
            if (Monsters[byte] == 0x48)
                Monsters[byte + HPMON] = 0xC0;
        }
        UPrintMessage(87);
        PlaySfx(SFX_OUCH);    // was 0xFA
        PlaySfx(SFX_ALARM);    // was 0xE8
        return;
    } else {
        byte = GetXYVal(xs, ys);
        if (byte < 0x94 || byte > 0xE4)
            goto fail;
        xs = xs + dx + dx;
        ys = ys + dy + dy;
        byte = GetXYVal(xs, ys);
        if (byte != 0x24)
            goto fail;
        PutXYVal(0x20, xs, ys);
        GetChest(2, chnum);
    }
}

void Transact(void) {
    short tile, chnum, shopNum, monNum, perNum, rosNum;
    short hpmax, level, storeDir;

    storeDir = 0;
    UPrintMessageRewrapped(88);
    chnum = GetChar();
    if (chnum < 1 || chnum > 4) {
        return;
    }
    rosNum = Party[6 + chnum];
    if (CheckAlive(chnum - 1) == 0) {
        Incap();
        return;
    }
    UPrintMessage(85);
    if (storeDir)
        AddMacro(storeDir);
    GetDirection(0);
    monNum = MonsterHere(xs, ys);
    if (monNum > 127) {
        tile = GetXYVal(xs, ys);
        if (tile < 0x94 || tile >= 0xE8) {
            NotHere();
            return;
        }
        xs = xs + dx;
        ys = ys + dy;
        tile = GetXYVal(xs, ys);
        if (tile != 0x40) { /* merchant */
            NotHere();
            return;
        }
        shopNum = (ypos & 0x07);
        gSongCurrent = gSongNext = 6;
        InverseChnum(chnum - 1);
        Shop(shopNum, chnum);
        UnInverseChnum(chnum - 1);
        gSongNext = Party[3];
        return;
    } else {
        if (Monsters[monNum] != 0x4C) {   // is not Lord British
            perNum = (Monsters[monNum + HPMON] & 0x0F);
            if (perNum == 0) {
                if (Party[16] == 1) {
                    UPrintMessageRewrapped(262);
                    SpeakMessages(262, 0, Monsters[monNum] / 4);
                    //Speech("\022" "Exodus is no more!", Monsters[monNum]/4);
                } else {
                    UPrintMessage(89);
                    SpeakMessages(89, 0, Monsters[monNum] / 4);
                    //Speech("\011" "Good day!", Monsters[monNum]/4);
                }
                return;
            }
            Speak(perNum, Monsters[monNum] / 4);
            return;
        }
        gSongCurrent = 8;
        MusicUpdate();    // is Lord British
        UPrintMessage(90);
        level = Player[rosNum][30];
        hpmax = (Player[rosNum][28] * 256) + Player[rosNum][29];
        if ((hpmax % 100) == 50) {   // old 150/250 etc.
            hpmax -= 50;
        }
        hpmax = hpmax / 100;
        if (level < hpmax) {
            if (Party[16] == 1) {
                UPrintMessageRewrapped(263);
                SpeakMessages(90, 263, 19);
                //Speech("\046" "Welcome, my child. Sosaria thanks you!",19);
            } else {
                UPrintMessage(91);
                SpeakMessages(90, 91, 19);
                //Speech("\043" "Welcome, my child. Experience more!",19);
            }
            return;
        }
        if (hpmax >= 25 && Party[16] == 0) {
            UPrintMessage(92);
            SpeakMessages(90, 92, 19);
            //Speech("\033" "Welcome, my child. No more!",19);
            return;
        }
        if (hpmax > 4 && (Player[rosNum][14] & 0x80) == 0) {
            UPrintMessage(93);
            SpeakMessages(90, 93, 19);
            //Speech("\056" "Welcome, my child. Seek ye, the mark of kings!",19);
            return;
        }
        hpmax = ((Player[rosNum][28] * 256) + Player[rosNum][29]);
        hpmax += 100;
        if (hpmax > 9950)
            hpmax = 9950;
        Player[rosNum][28] = hpmax / 256;
        Player[rosNum][29] = hpmax - (Player[rosNum][28] * 256);
        UPrintMessage(94);
        SpeakMessages(90, 94, 19);
        //Speech("\044" "Welcome, my child. Thou art greater!",19);
        InverseTiles();
        PlaySfx(SFX_LBLEVELRISE);    // was 0xEF
        InverseTiles();
        return;
    }
}

void Unlock(void) {
    short temp, rosNum, chnum;
    UPrintMessage(95);
    Boolean allowDiagonal = !(PREF_NODIAGONALS);
    gNoDiagonals = TRUE;
    GetDirection(0);
    gNoDiagonals = FALSE;
    if ((ys != ypos) && (xs == xpos)) {
        NotHere();
    } else {
        temp = GetXYVal(xs, ys);
        if (temp != 184) { /* not a door */
            NotHere();
        } else {
            UPrintMessage(96);
            chnum = GetChar();
            if (chnum < 1)
                return;
            if (chnum > 4) {
                UPrintMessage(41);
                PlaySfx(SFX_ERROR1);
            } else {
                rosNum = Party[6 + chnum];
                if (Player[rosNum][38] < 1) {
                    UPrintMessage(67);
                } else {
                    Player[rosNum][38]--;
                    PlaySfx(SFX_CREAK);    // was 0xEB
                    // see HideMonsters for visual under-tile choice equivalent
                    int mon = MonsterHere(xs - 1, ys);
                    value = (mon < 255) ? Monsters[mon + TILEON] : GetXYVal(xs - 1, ys);
                    if (value > 0x20)
                        value = 0x04;
                    PutXYVal(value, xs, ys);
                    DrawMap(xpos, ypos);
                }
            }
        }
    }
}

void Volume(void) {
    UPrintMessage(97);
    Boolean newSoundOff = gSoundOn;
    gSoundOn = !gSoundOn;
    if (!newSoundOff)
        UPrintMessage(98);
    else
        UPrintMessage(99);
}

void WearArmour(short chnum, short armour) {
    short rosNum, key, typeNum, x;
    Boolean preset = FALSE;

    if (chnum == 0) {
        UPrintMessage(100);
        chnum = GetChar();
    }
    if (chnum < 1 || chnum > 4) {
        UPrintMessage(41);
        PlaySfx(SFX_ERROR1);
        return;
    }
    if (armour == 0) {
        UPrintMessage(101);
        key = WaitKeyMouse();
        if (key > 96)
            key -= 32;
        UPrintChar(key, wx, wy);
        armour = key;
    } else {
        preset = TRUE;
    }
    if (armour < 'A' || armour > 'H') {
        UPrintMessage(81);
        PlaySfx(SFX_ERROR1);
        return;
    }
    rosNum = Party[6 + chnum];
    typeNum = 0;
    for (x = 0; x < 12; x++) {
        if (Player[rosNum][23] == careerTable[x])
            typeNum = x;
    }
    if (armour != 'H' && armour >= armUseTable[typeNum]) {
        UPrintMessage(82);
        PlaySfx(SFX_ERROR1);
        return;
    }
    armour -= 'A';
    if ((armour > 0) && (Player[rosNum][armour + 40] < 1)) {
        UPrintMessage(81);
        PlaySfx(SFX_ERROR1);
        return;
    }
    Player[rosNum][40] = armour;
    if (!preset) {
        Str255 outStr, readyStr;
        UPrintWin("\001" "\n");
        GetPascalStringFromArrayByIndex(outStr, STR_WEAPONSARMOUR, armour + 16);
        GetPascalStringFromArrayByIndex(readyStr, STR_MESSAGES, 82);
        //GetIndString(readyStr, BASERES+12, 83);
        AddString(outStr, readyStr);
        UPrintWin(outStr);
    }
}

void Exit(void) {
    Str255 outStr, addStr;

    short tileOn;
    if (Party[1] == 0x7E) {
        GetPascalStringFromArrayByIndex(outStr, STR_MESSAGES, 101);
        GetPascalStringFromArrayByIndex(addStr, STR_MESSAGES, 106);
        //GetIndString(outStr, BASERES+12, 102); // X-it
        //GetIndString(addStr, BASERES+12, 107); // <-WHAT?\n
        AddString(outStr, addStr);
        UPrintWin(outStr);
        PlaySfx(SFX_ERROR1);
    } else {
        tileOn = GetXYVal(xpos, ypos);
        if (tileOn > 4) { /* not water or grass */
            UPrintMessage(102);    // X-it
            UPrintWin("\001" "\n");
            UPrintMessage(108);    // Not here!\n
            PlaySfx(SFX_ERROR1);
        } else {
            PutXYVal(Party[1] * 2, xpos, ypos);
            if (Party[1] == 0x14)
                UPrintMessage(17);    // Dismount\n
            else
                UPrintMessage(103);    // X-it craft
            Party[1] = 0x7E;
        }
    }
}

void Yell(short mode) {
    short chnum, rosNum, oy;
    if (mode == 0) {
        YellStat = 0;
        UPrintMessage(104);
        OtherCommand(1);
        return;
    }
    if (YellStat != 0) {
        NoEffect();
        return;
    }
    chnum = mode - 1;
    rosNum = Party[6 + chnum];
    if ((Player[rosNum][14] & 0x40) == 0) {
        NoEffect();
        return;
    }
    oy = ypos;
    if (GetXYVal(xpos, ypos - 1) == 236) {
        oy -= 3;
    }
    if (GetXYVal(xpos, ypos + 1) == 232) {
        oy += 3;
    }
    //  if (Party[3]!=0) { NoEffect(); return; }
    if (ypos == oy) {
        NoEffect();
        return;
    }
    /*  if (xpos!=10) { NoEffect(); return; }
    if (ypos!=59 && ypos!=56) { NoEffect(); return; }
    if (ypos == 56)
        {
        ypos=59;
        }
    else
        {
        ypos=56;
        } */
    ypos = oy;
    ClearTiles();
    ForceUpdateMain();
    PlaySfx(SFX_INVOCATION);    // was 0xF4, and  was Whine(0xC0,0x40)
    ThreadSleepTicks(60);
    DrawMap(xpos, ypos);
}

void Stats(short mode, short chnum) {
    short rosnum, temp, x;

    if (mode == 0) {
        UPrintMessage(105);
        chnum = GetChar();
        if (chnum < 1 || chnum > 4) {
            UPrintWin("\001" "\n");
            return;
        }
    }

    if (1)    /* the full page; the classic one-line-at-a-time text below is kept */
        DoStats(chnum);
    else {
        rosnum = Party[6 + chnum];
        for (x = 0; x < 13; x++) {
            temp = Player[rosnum][x];
            if (temp > 0)
                UPrintChar(temp, tx, ty);
        }
        UPrintWin("\007" "\nSTR...");
        UPrintNumPad(Player[rosnum][18], 2);
        UPrintWin("\007" "\nDEX...");
        UPrintNumPad(Player[rosnum][19], 2);
        UPrintWin("\007" "\nINT...");
        UPrintNumPad(Player[rosnum][20], 2);
        UPrintWin("\007" "\nWIS...");
        UPrintNumPad(Player[rosnum][21], 2);
        temp = StatWait();
        if (temp)
            return;
        UPrintWin("\007" "\nH.P...");
        temp = Player[rosnum][26] * 256 + Player[rosnum][27];
        UPrintNumPad(temp, 4);
        temp = StatWait();
        if (temp)
            return;
        UPrintWin("\007" "\nH.M...");
        temp = Player[rosnum][28] * 256 + Player[rosnum][29];
        UPrintNumPad(temp, 4);
        temp = StatWait();
        if (temp)
            return;
        UPrintWin("\007" "\nGOLD: ");
        temp = Player[rosnum][35] * 256 + Player[rosnum][36];
        UPrintNumPad(temp, 4);
        temp = StatWait();
        if (temp)
            return;
        UPrintWin("\007" "\nEXP...");
        temp = Player[rosnum][30] * 100 + Player[rosnum][31];
        UPrintNumPad(temp, 4);
        temp = StatWait();
        if (temp)
            return;
        UPrintWin("\007" "\nGEMS..");
        UPrintNumPad(Player[rosnum][37], 2);
        temp = StatWait();
        if (temp)
            return;
        UPrintWin("\007" "\nKEYS..");
        UPrintNumPad(Player[rosnum][38], 2);
        temp = StatWait();
        if (temp)
            return;
        UPrintWin("\007" "\nPOWD..");
        UPrintNumPad(Player[rosnum][39], 2);
        temp = StatWait();
        if (temp)
            return;
        UPrintWin("\007" "\nTRCH..");
        UPrintNumPad(Player[rosnum][15], 2);
        temp = StatWait();
        if (temp)
            return;
        value = Player[rosnum][14];
        if (value & 0x08) {
            UPrintWin("\016" "\nCARD OF DEATH");
            temp = StatWait();
            if (temp)
                return;
        }
        if (value & 0x02) {
            UPrintWin("\014" "\nCARD OF SOL");
            temp = StatWait();
            if (temp)
                return;
        }
        if (value & 0x01) {
            UPrintWin("\015" "\nCARD OF LOVE");
            temp = StatWait();
            if (temp)
                return;
        }
        if (value & 0x04) {
            UPrintWin("\016" "\nCARD OF MOONS");
            temp = StatWait();
            if (temp)
                return;
        }
        if (value & 0x10) {
            UPrintWin("\016" "\nMARK OF FORCE");
            temp = StatWait();
            if (temp)
                return;
        }
        if (value & 0x20) {
            UPrintWin("\015" "\nMARK OF FIRE");
            temp = StatWait();
            if (temp)
                return;
        }
        if (value & 0x40) {
            UPrintWin("\016" "\nMARK OF SNAKE");
            temp = StatWait();
            if (temp)
                return;
        }
        if (value & 0x80) {
            UPrintWin("\016" "\nMARK OF KINGS");
            temp = StatWait();
            if (temp)
                return;
        }
        UPrintWin("\010" "\nWEAPON:");
        PrintWeapon(Player[rosnum][48]);
        temp = StatWait();
        if (temp)
            return;
        UPrintWin("\010" "\nARMOUR:");
        PrintArmour(Player[rosnum][40]);
        temp = StatWait();
        if (temp)
            return;
        UPrintWin("\015" "\n**WEAPONS**\n");
        for (x = 15; x >= 0; x--) {
            if (x == 0) {
                UPrintWin("\030" "02-Hands-(A)\n**ARMOUR**\n");
            } else {
                if (Player[rosnum][x + 48]) {
                    UPrintNumPad(Player[rosnum][x + 48], 2);
                    wx += 2;
                    UPrintWin("\001" "-");
                    PrintWeapon(x);
                    UPrintWin("\002" "-(");
                    UPrintChar(x + 65, tx, ty);
                    wx++;
                    UPrintWin("\001" ")");
                    temp = StatWait();
                    if (temp)
                        return;
                    UPrintWin("\001" "\n");
                }
            }
        }
        for (x = 7; x >= 0; x--) {
            if (x == 0) {
                UPrintWin("\014" "01-Skin-(A)\n");
            } else {
                if (Player[rosnum][x + 40]) {
                    UPrintNumPad(Player[rosnum][x + 40], 2);
                    wx += 2;
                    UPrintWin("\001" "-");
                    PrintArmour(x);
                    UPrintWin("\002" "-(");
                    UPrintChar(x + 65, tx, ty);
                    wx++;
                    UPrintWin("\001" ")");
                    temp = StatWait();
                    if (temp)
                        return;
                    UPrintWin("\001" "\n");
                }
            }
        }
    }
}

void What(void) { /* $5135 */
    UPrintMessage(106);
    PlaySfx(SFX_ERROR2);    // was 0xFE
}

void What2(void) { /* $5279 */
    UPrintMessage(107);
    PlaySfx(SFX_ERROR1);
}

void NotHere(void) { /* $5288 */
    UPrintMessage(108);
    PlaySfx(SFX_ERROR1);
}

void CheckAllDead(void) { /* $71B4 */
    short button;
    char byte, rosNum, chNum;
    Boolean alive;
    alive = FALSE;
    for (byte = 0; byte < 4; byte++) {
        if (CheckAlive(byte) == TRUE)
            alive = TRUE;
    }
    if (!alive) {
        wx = 25;
        wy = 23;
        UPrintMessage(109);    // ALL PLAYERS OUT!
        if (PREF_AUTOSAVE) {
            PutParty();
            PutRoster();
            PutSosaria();
        }
        gMouseState = 666;
        gSongCurrent = gSongNext = 0;
        kb_flush();
        WaitKeyMouse();
        UPrintWin("\023" "Resurrect? (Y/N): ");
        do {
            button = WaitKeyMouse();
            if (button >= 'a')
                button -= 32;
        } while (button != 'Y' && button != 'N' && !gDone);
        UPrintChar(button, wx, wy);
        UPrintWin("\001" "\n");
        if (button != 'Y') {
            gDone = TRUE;
            return;
        } else {
            UPrintMessage(249);    // Resurrecting!
            PlaySfx(SFX_BIGDEATH);    // was 0xE0
            map_invert();
            for (chNum = 0; chNum < 4; chNum++) {
                rosNum = Party[chNum + 7];
                for (byte = 35; byte < 64; byte++) {
                    Player[rosNum][byte] = 0;
                }
                Player[rosNum][15] = 0;    // no torches too
                if (Player[rosNum][32] < 1)
                    Player[rosNum][32] = 1;    // Some food
                Player[rosNum][36] = 150;      // Gold Pieces
                Player[rosNum][41] = 1;        // Cloth
                Player[rosNum][40] = 1;        //  in use
                Player[rosNum][49] = 1;        // Dagger
                Player[rosNum][48] = 1;        //  in use
                Player[rosNum][17] = 'G';      // Good Health
                Player[rosNum][27] = 100;      // Current Hit Points
                Player[rosNum][26] = 0;        // Current Hit Points
            }
            Party[3] = 0;
            Party[1] = 0x7E;
            xpos = 42;
            ypos = 20;
            Party[4] = xpos;
            Party[5] = ypos;
            zp[0xE3] = xpos;
            zp[0xE4] = ypos;
            PutParty();
            PutRoster();
            ResetSosaria();
            GetMiscStuff(0);
            PutMiscStuff();
            save_game(FALSE);
            GetSosaria();
            gUpdateWhere = 3;
            ox = xpos - 1;
            oy = ypos - 1;
            gTimeNegate = 0;
            gSongCurrent = gSongNext = 1;
            ShowChars(false);
            ThreadSleepTicks(240);
            map_restore();
            UPrintWin("\010" "\n\n\n\n\n\n\n\n");
            PlaySfx(SFX_BIGDEATH);    // was 0xE0
            gResurrect = TRUE;
        }
    }
}

Boolean CheckAlive(short member) { /* $75BA */
    short rosNum;
    rosNum = Party[member + 7];
    if (Player[rosNum][17] == 'G')
        return TRUE;
    if (Player[rosNum][17] == 'P')
        return TRUE;
    return FALSE;
}

void ShowChars(short force) { /* $7338 methinx */
    Boolean somethingChanged = FALSE;
    short i, num, ros;
    Rect rect;
    static short oldStatus[4], oldHP[4], oldMaxHP[4], oldMana[4], oldFood[4], oldExp[4];

    for (i = 0; i < 4; i++) {
        Boolean thisChanged = FALSE;
        rect.left = 24 * blkSiz;
        rect.right = 39 * blkSiz;
        rect.top = i * (blkSiz * 4) + blkSiz;
        rect.bottom = rect.top + (blkSiz * 3);
        ros = Party[7 + i];

        thisChanged = force;
        num = Player[ros][17];
        if (num != oldStatus[i]) {
            oldStatus[i] = num;
            thisChanged = true;
        }
        num = Player[ros][25];
        if (num != oldMana[i]) {
            oldMana[i] = num;
            thisChanged = true;
        }
        num = Player[ros][26] * 256 + Player[ros][27];    // hp
        if (num != oldHP[i]) {
            oldHP[i] = num;
            thisChanged = true;
        }
        num = Player[ros][28] * 256 + Player[ros][29];    // max hp
        if (num != oldMaxHP[i]) {
            oldMaxHP[i] = num;
            thisChanged = true;
        }
        num = Player[ros][30] * 100 + Player[ros][31];    // exp
        if (num != oldExp[i]) {
            oldExp[i] = num;
            thisChanged = true;
        }
        num = Player[ros][32] * 100 + Player[ros][33];    // food
        if (num != oldFood[i]) {
            oldFood[i] = num;
            thisChanged = true;
        }
        if (thisChanged) {
            RenderCharStats(i, &rect);
            somethingChanged = TRUE;
        }
    }
    if (somethingChanged)
        ForceUpdateMain();
}

void WhirlPool(void) { /* $7665 */
    unsigned char byte;
    int swap, newx, newy;

    gWhirlCtr--;
    if (gWhirlCtr > 0)
        return;

    gWhirlCtr = 4;

    if (Party[3] != 0) {
        DrawMap(xpos, ypos);
        return;
    }

    byte = RandNum(0, 7);
    if (byte == 0)
        goto Whirl1;
    newx = MapConstrain(WhirlX + WhirlDX);
    newy = MapConstrain(WhirlY + WhirlDY);
    byte = GetXYVal(newx, newy);
    if (byte == 0)
        goto Whirl2;
    if (byte != 0x2C)
        goto Whirl1;
    PutXYVal(0x30, newx, newy);
    swap = WhirlX;
    WhirlX = newx;
    newx = swap;
    swap = WhirlY;
    WhirlY = newy;
    newy = swap;
    PutXYVal(0, newx, newy);
    DrawMap(xpos, ypos);
    PlaySfx(SFX_SINK);    // was 0xF5
    UPrintMessageRewrapped(110);
    UPrintWin("\001" "\n");
    DrawPrompt();
    return;
Whirl1: /* $76E6 */
    byte = RandNum(0, 7);
    WhirlDX = WhirlXtable[byte];
    WhirlDY = WhirlYtable[byte];
    goto Whirl3;
Whirl2: /* $76FB */
    PutXYVal(0x30, newx, newy);
    PutXYVal(0, WhirlX, WhirlY);
    WhirlX = newx;
    WhirlY = newy;
    DrawMap(xpos, ypos);
Whirl3:                                         /* $771A */
    if ((WhirlX == xpos) && (WhirlY == ypos)) { /* Whirlpool hit party */
        GoWhirlPool();
    }
}

void GoWhirlPool(void) { /* 772D */
    short temp;
    long time;
    Party[1] = 24; /* Be one with the whirlpool */
    DrawMap(xpos, ypos);
    if (PREF_CLASSICAPPEARANCE)
        UPrintMessage(111);
    else
        UPrintMessageRewrapped(256);

    short saveCurSong = gSongCurrent;
    gSongCurrent = gSongNext = 0;
    MusicUpdate();
    PlaySfx(SFX_SINK);    // was 0xF5
    temp = gUpdateWhere;
    gUpdateWhere = 8;
    CursorUpdate();
    time = TickCount();
    while ((time + 320) > TickCount()) {
        long endTime = TickCount() + 1;
        AnimateTiles();
        //DrawTiles();
        //ForceUpdateMain();
        GetKeyMouse(0);
        IdleUntil(endTime);
    }
    gUpdateWhere = temp;
    if (Party[3] == 0) {
        Party[4] = xpos;
        xs = xpos;
        Party[5] = ypos;
        ys = ypos;
        PutXYVal(0, xpos, ypos);
        WhirlX = 2;
        WhirlY = 0x3E;
        Party[1] = 0x16; /* frigate */
        //gSongCurrent=gSongNext=0;
        PushSosaria();
        if (PREF_AUTOSAVE) {
            PutRoster();
            PutParty();
            PutSosaria();
        }
        ClearTiles();
        Boolean classic = (PREF_CLASSICAPPEARANCE);
        if (classic)
            UPrintMessage(112);
        else
            UPrintMessageRewrapped(257);
        LoadUltimaMap(421);
        temp = gUpdateWhere;
        gUpdateWhere = 0;
        CursorUpdate();
        time = TickCount();
        while ((time + 320) > TickCount()) {
            GetKeyMouse(0);
            AnimateTiles();
            ThreadSleepTicks(10);
        }
        gUpdateWhere = temp;
        gSongNext = 0x0B;
        Party[1] = 0x7E;
        xpos = 32;
        ypos = 54;
        Party[3] = 255;
        if (classic)
            UPrintMessage(113);
        else
            UPrintMessageRewrapped(258);
        DrawMap(xpos, ypos);
        DrawPrompt();
        return;
    } else if (Party[3] == 0xFF) {
        gUpdateWhere = temp;
        //gSongCurrent=gSongNext=0;
        PullSosaria();
        UPrintMessage(114);
        ClearTiles();
        UPrintMessage(115);
        xpos = Party[4];
        ypos = Party[5];
        Party[3] = 0;
        Party[1] = 0x16;
        if (PREF_AUTOSAVE) {
            PutRoster();
            PutParty();
        }
        gSongNext = 1;
    } else if (Party[3] < 128) {
        gUpdateWhere = temp;
        temp = 0xFF;
        while (temp != 0) {
            xpos = RandNum(0, gCurMapSize - 1);
            ypos = RandNum(0, gCurMapSize - 1);
            temp = GetXYVal(xpos, ypos);
        }
        gSongNext = saveCurSong;
        MusicUpdate();
    }
    DrawMap(xpos, ypos);
    DrawPrompt();
}

void InverseChnum(short which) {
    myRect.top = which * (blkSiz * 4);
    myRect.bottom = myRect.top + blkSiz;
    myRect.left = 31 * blkSiz;
    myRect.right = myRect.left + blkSiz;
    MyInvertRect(&myRect);
}

void UnInverseChnum(short which) {
    Str32 str;

    str[0] = 1;
    str[1] = '1' + which;
    UCenterAt(str, 31, which * 4);
}

void InverseTiles(void) {
    long endTime = TickCount() + 6;

    SetRect(&myRect, blkSiz, blkSiz, blkSiz * 23, blkSiz * 23);
    MyInvertRect(&myRect);
    ForceUpdateMain();
    IdleUntil(endTime);
}

void InverseChar(short which) {
    if (PREF_CLASSICAPPEARANCE) {
        myRect.top = which * (blkSiz * 4) + blkSiz;
        myRect.bottom = myRect.top + (blkSiz * 3);
        myRect.left = blkSiz * 24;
        myRect.right = blkSiz * 39;
        MyInvertRect(&myRect);
    } else {
        myRect.top = which * (blkSiz * 4) + blkSiz;
        myRect.bottom = myRect.top + blkSiz;
        myRect.left = blkSiz * 26;
        myRect.right = blkSiz * 39;
        MyInvertRect(&myRect);
    }
}

void ClearChar(short which) {
    myRect.top = which * (blkSiz * 4) + blkSiz;
    myRect.bottom = myRect.top + (blkSiz * 3);
    txt_clear(24, myRect.top, 39, myRect.bottom);
}

Boolean ValidDir(unsigned short value) { /* $4702 */
    char byte, byte2;
    Boolean GoodPlace;

    GoodPlace = FALSE;
    if (Party[1] == 0x16) { /* Ship */
        if ((value == 00) || (value == 48))
            GoodPlace = TRUE; /* Water or whirlpool OK */
    } else {
        if (value == 128) { /* Forcefield */
            InverseTiles();
            PlaySfx(SFX_FORCEFIELD);    // was 0xFC
            for (byte = 0; byte < 4; byte++) {
                if (!(Player[Party[byte + 7]][14] & 0x10)) {
                    HPSubtract(Party[byte + 7], 99);
                    InverseChar(byte);
                    PlaySfx(SFX_HIT);    // was 0xF7
                    InverseChar(byte);
                    InverseTiles();
                    byte = 5;
                } else {
                    GoodPlace = TRUE;
                }
            }
        }
        if (value == 132) { /* Lava */
            GoodPlace = TRUE;
            PlaySfx(SFX_ATTACK);    // was 0xF8
            for (byte = 0; byte < 4; byte++) {
                byte2 = Party[byte + 7];
                if (!(Player[byte2][14] & 0x20)) {
                    if ((Player[byte2][17] == 'G') || (Player[byte2][17] == 'P')) {
                        HPSubtract(Party[byte + 7], 50);
                        InverseChar(byte);
                        PlaySfx(SFX_HIT);    // was 0xF7
                        InverseChar(byte);
                    }
                }
            }
        }
        if ((value == 136) || (value == 248))
            value = 4;
        if ((value < 48) && (value != 0) && (value != 16)) {
            GoodPlace = TRUE;
            if (Party[1] == 20)
                PlaySfx(SFX_HORSEWALK);    // was 0xEC, TRUE
            else
                PlaySfx(SFX_STEP);    // was 0xF6, TRUE
        }
    }
    return GoodPlace;
}

Boolean ValidTrans(short value) {
    if (Party[16]) {
        return TRUE;
    }
    Boolean cango = true;
    if (Party[1] == 0x16 && (PREF_INCLUDEWIND)) {
        if ((value != WindDir) && (WindDir != 0)) {
            cango = TRUE;
        } else {
            cango = FALSE;
        }
    } else {
        cango = TRUE;
    }
    return cango;
}

void HPAdd(short member, short amount) {
    long hp, maxhp;
    hp = (Player[member][26] * 256 + Player[member][27]);
    maxhp = (Player[member][28] * 256 + Player[member][29]);
    hp += amount;
    if (hp > maxhp)
        hp = maxhp;
    Player[member][26] = hp / 256;
    Player[member][27] = hp - (Player[member][26] * 256);
}

Boolean HPSubtract(short rosNum, short amount) { /* $7181 */
    long originalHP, hp;
    hp = (Player[rosNum][26] * 256 + Player[rosNum][27]);
    originalHP = hp;
    hp -= amount;
    if (hp < 1) {
        Player[rosNum][26] = 0;
        Player[rosNum][27] = 0;
        Player[rosNum][17] = 'D';
        if (PREF_AUTOSAVE) {
            Party[4] = xpos;
            Party[5] = ypos;
            PutParty();
            PutRoster();
        }
        if (originalHP > 0) {
            if (Player[rosNum][24] == 'F')
                PlaySfx(SFX_DEATHFEMALE);    // was 0xE6, TRUE
            else
                PlaySfx(SFX_DEATHMALE);    // was 0xE5, TRUE
        }
        return TRUE;
    }
    Player[rosNum][26] = hp / 256;
    Player[rosNum][27] = hp - (Player[rosNum][26] * 256);
    return FALSE;
}

void NoGo(void) {
    UPrintMessage(116);
    PlaySfx(SFX_BUMP);    // was 0xE7
    kb_norepeat();
}

void DoWind(void) { /* $4C3C */
    unsigned newdir, olddir;
    if (Party[3] == 1)
        return;
    WindCtr--;
    olddir = WindDir;
    if (WindCtr < 0) {
        WindCtr = 32; /* SUPPOSED TO BE 8! */
        newdir = WindDir;
        while (newdir == WindDir) {
            newdir = RandNum(0, 8);
            if (newdir > 4)
                newdir -= 4;
        }
        WindDir = newdir;
    }
    if (olddir != WindDir) {
        ShowWind();
    }
}

void ShowWind(void) {
    Str32 str;
    short x;

    if (Party[3] == 1) {
        DngInfo();
        return;
    }
    if (Party[3] == 0x80 || !PREF_INCLUDEWIND) {
        for (x = 6; x <= 17; x++) {
            DrawFramePiece(10, x, 23);
        }
    } else {
        DrawFramePiece(12, 6, 23);
        DrawFramePiece(13, 17, 23);
        switch (WindDir) {
            case 0:
                GetPascalStringFromArrayByIndex(str, STR_MOREMESSAGES, 42);    //GetIndString(str, BASERES+14, 43);
                UCenterAt(str, 7, 23);
                break;
            case 1:
                GetPascalStringFromArrayByIndex(str, STR_MOREMESSAGES, 43);    //GetIndString(str, BASERES+14, 44);
                UCenterAt(str, 7, 23);
                break;
            case 2:
                GetPascalStringFromArrayByIndex(str, STR_MOREMESSAGES, 44);    //GetIndString(str, BASERES+14, 45);
                UCenterAt(str, 7, 23);
                break;
            case 3:
                GetPascalStringFromArrayByIndex(str, STR_MOREMESSAGES, 45);    //GetIndString(str, BASERES+14, 46);
                UCenterAt(str, 7, 23);
                break;
            case 4:
                GetPascalStringFromArrayByIndex(str, STR_MOREMESSAGES, 46);    //GetIndString(str, BASERES+14, 47);
                UCenterAt(str, 7, 23);
                break;
        }
    }
}

void FullUpdate(void) { /* $4A13 */
    DoWind();
    ScrollThings();
    TwiddleFlags();
    ExodusLights();
    AnimateTiles();
    DrawTiles();
}

void ScrollThings(void) { /* $4A26 */
                          // originally, scroll Forcefield, Moongate every time, and Water and Lava every third time.
                          // now we scroll everything every time, just the water and lava more more slowly.
    int amount = 1;
    if (amount < 1)
        amount = 1;
    ScrollShape(0x40, amount * 2);    // forcefield
    ScrollShape(0x44, amount * 2);    // moongate
    ScrollShape(0x00, amount);        // water
    ScrollShape(0x42, amount);        // lava
}

void TwiddleFlags(void) { /* $4A52-$4AAF */
    twiddleFlag[1]--;
    if (twiddleFlag[1] < 1) {
        twiddleFlag[1] = 3;
        SwapShape(0x0E);
    }    // Castle flag changes every fourth pass
    twiddleFlag[2]--;
    if (twiddleFlag[2] < 1) {
        twiddleFlag[2] = 2;
        SwapShape(0x0C);
    }    // Towne flag changes every third pass
    twiddleFlag[3]--;
    if (twiddleFlag[3] < 1) {
        twiddleFlag[3] = 1;
        SwapShape(0x16);
    }    // Ship flag changes every second pass
}

void AnimateTiles(void) { /* $4B48 */
    short temp;
A4B48:
    animFlag[3]--;
    if (animFlag[3] < 1) {
        animFlag[3] = 5;
        return;
    }
    animFlag[1]--;
    if (animFlag[1] < 0)
        animFlag[1] = 19;             /* from 15 to 19 */
    temp = (animFlag[1] * 2) + 32;    // giving a final range of 0x20-0x46
    if (temp >= 0x44)
        SwapShape(temp - 0x2A);    // also swap Serpent, Man-O-War, and Pirate.
    if (temp == 0x20)
        SwapShape(0x7E);    // also swap party symbol/l/l/l/l / ranger
    if (temp == 62)
        temp = 24;
    if (temp > 62)
        temp += 64; /* added */
    SwapShape(temp);
    if (temp >= 0x2E && temp <= 0x3C) {    // need to swap variants too
        char var = ((temp / 2) - 23) * 2 + 80;
        SwapShape(var++ * 2);
        SwapShape(var * 2);
    }
    goto A4B48;
}

/* ------------------- Run-time game code ends here ------------------------ */

short WaitKeyMouse(void) {
    while (!GetKeyMouse(1)) {
    }
    return gKeyPress;
}

short StatWait(void) {
    short RetOrEsc;
    char key;
    RetOrEsc = 0;
    key = WaitKeyMouse();
    if (gDone)
        key = 27;
    if (key == 27) {
        RetOrEsc = 1;
        UPrintWin("\001" "\n");
    }
    return RetOrEsc;
}

/* Called while waiting for input: keeps the map animated. */
void IdleUpdate(void) {
    static u16 nextTick;
    u16 now = TickCount();
    if ((s16)(now - nextTick) < 0)
        return;
    nextTick = now + 8;
    if (gUpdateWhere == 3)
        FullUpdate();
    else if (gUpdateWhere == 8) {
        ScrollThings();
        DrawTiles();
    }
}

// 0 = return true for keypresses only
// 1 = also return true for mousedowns
// 2 = as 1, but no speed constraints.
// Waits up to about 5 ticks for a key (like WaitNextEvent did).
Boolean GetKeyMouse(short mode) {
    u16 until;
    u8 k;

    gKeyPress = 0;
    if (gPendingKey) {
        gKeyPress = gPendingKey;
        gPendingKey = 0;
        return TRUE;
    }
    if (Macro[0] != 0) {
        gKeyPress = Macro[0];
        DecMacro();
        return TRUE;
    }
    until = TickCount() + ((mode == 2) ? 1 : 5);
    do {
        k = kb_get();
        if (k) {
            gKeyPress = k;
#ifdef PROF
            { extern u8 kbLog[16], kbLogN; kbLog[kbLogN++ & 15] = k; }
#endif
            return TRUE;
        }
        IdleUpdate();
    } while ((s16)(TickCount() - until) < 0);
    return gDone;
}

void IdleUntil(long endTime) {
    if (gDone)
        return;
    while ((s16)((u16)endTime - TickCount()) > 0)
        IdleUpdate();
}

void DrawMapPause(void) {
    ThreadSleepTicks(4);
}


