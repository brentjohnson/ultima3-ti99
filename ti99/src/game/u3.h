/* Common header for the TI-99/4A port of Ultima III (LairWare Mac source).
 *
 * The game logic files are adapted copies of the originals in ../Sources.
 * This header replaces the Mac toolbox: types, preferences (constants on
 * the TI), sounds and the drawing primitives the game code still uses.
 */
#ifndef U3_H
#define U3_H

#include "ti.h"
#include "tigfx.h"
#include "assets.h"

/* ------------------------------------------------------------------ */
/* Mac leftovers                                                       */

typedef struct { short top, left, bottom, right; } Rect;
typedef short OSErr;
typedef long Size;
#define noErr 0

#define BASERES 400
#define TILEON 32
#define XMON 64
#define YMON 96
#define HPMON 128
#define VARMON 160

/* All drawing is done on a 40x24 character grid, so a "block" is 1 unit. */
#define blkSiz 1

#define SetRect(r, l, t, rr, b) do { (r)->left = (l); (r)->top = (t); (r)->right = (rr); (r)->bottom = (b); } while (0)

/* things that do nothing on the TI */
#define CursorUpdate()
#define ObscureCursor()
#define InitCursor()
#define ForceUpdateMain()
#define MusicUpdate()
#define DisableMenus()
#define EnableMenus()
#define DrawMenuBar()
#define LWEnableMenuItem(a, b)
#define LWDisableMenuItem(a, b)
#define SaveWideArea()
#define WideAreaUpdate()
#define TextScrollAreaUpdate()
#define SaveScrollArea()
#define Speech(a, b)
#define SpeakMessages(a, b, c)
#define StillDown() 0
#define FlushEvents(a, b) kb_norepeat()
#define Button() 0
#define ShowHideReference()
#define DrawGamePortToMain(x)
#define ForeColor(x)
#define BackColor(x)

/* Preferences: fixed on the TI */
#define PREF_AUTOSAVE           0
#define PREF_CLASSICAPPEARANCE  1
#define PREF_FULLSCREEN         0
#define PREF_INCLUDEWIND        1
#define PREF_MANUALCOMBAT       (!gAutoCombatPref)
#define PREF_MUSICINACTIVE      1
#define PREF_NOAUTOHEAL         1
#define PREF_NODIAGONALS        (gNoDiagonals)
#define PREF_ORIGINALSIZE       1
#define PREF_SOUNDINACTIVE      (!gSoundOn)
#define PREF_SPEECHINACTIVE     1
#define PREF_SPEEDUNCONSTRAIN   0
#define PREF_HEALTHRESHOLD      0
extern Boolean gAutoCombatPref, gNoDiagonals;
#define ErrorTone() PlaySfx(SFX_ERROR1)

/* Sound effects (see sound.c) */
enum {
    SFX_ALARM = 1, SFX_ATTACK, SFX_BIGDEATH, SFX_BUMP, SFX_COMBATSTART, SFX_COMBATVICTORY,
    SFX_CREAK, SFX_DEATHFEMALE, SFX_DEATHMALE, SFX_DOWNWARDS, SFX_ERROR1, SFX_ERROR2,
    SFX_EXPLEVELUP, SFX_FAILEDSPELL, SFX_FORCEFIELD, SFX_HEAL, SFX_HIT, SFX_HORSEWALK,
    SFX_IMMOLATE, SFX_INVOCATION, SFX_LBLEVELRISE, SFX_MISCSPELL, SFX_MONSTERSPELL,
    SFX_MOONGATE, SFX_MOUNTHORSE, SFX_OUCH, SFX_SHOOT, SFX_SHRINE, SFX_SINK, SFX_STEP,
    SFX_SWISH1, SFX_SWISH2, SFX_SWISH3, SFX_SWISH4, SFX_TORCHIGNITE, SFX_UPWARDS,
    SFX_COUNT
};

/* ------------------------------------------------------------------ */
/* Global game state (defined in u3main.c unless noted)                */

extern Boolean gDone, flag1, gInterrupt, gPaused, gResurrect, gAbort, gAutoCombat;
extern unsigned char gStoreDirect, gBallTileBackground;
extern long gTime[2];
extern short gTorch, gTimeNegate, gUpdateWhere, gMonType;
extern short gMoon[2], gMoonDisp[2];
extern short gChnum, gMouseState, gCurMapID, gCurMapSize;
extern int xpos, ypos, xs, ys, dx, dy, ox, oy, tx, ty, wx, wy, demoptr;
extern long gMapOffset;
extern short twiddleFlag[4], animFlag[4];
extern unsigned char careerTable[12];
extern unsigned char value, TileArray[128], offset, offset2, m5BDC;
extern unsigned char gCurFrame, Player[21][65], Party[65];
extern unsigned char Monsters[256], Talk[256], Dungeon[2048], Macro[32];
extern char gMonVarType;
extern unsigned char MoonXTable[8], MoonYTable[8], wpnUseTable[12], armUseTable[12];
extern const char WhirlXtable[8], WhirlYtable[8];
extern char gKeyPress;
extern u8 gPendingKey;       /* a key seen while busy, for the next GetKeyMouse */
extern char gWhirlCtr, WhirlDX, WhirlDY;
extern char WindDir, WindCtr, YellStat, dungeonLevel;
extern short gDemoSong, WhirlX, WhirlY, zp[255], lastCard;
extern Str255 gString;
extern char HeadX[4], HeadY[4];
extern short heading, gExitDungeon;
extern short stx, sty;
extern unsigned char CharX[4], CharY[4], CharTile[4], CharShape[4], cHide;
extern unsigned char MonsterX[8], MonsterY[8], MonsterTile[8], MonsterHP[8];
extern unsigned char LocationX[20], LocationY[20], Experience[17];
extern Boolean gShapeSwapped[256], gHorseFacingEast;
extern char g5521, g56E7;
extern long lastSaveNumberOfMoves;
extern short gSongCurrent, gSongNext, gSongPlaying;
extern Boolean gUnusualSize;
extern unsigned char maskRestoreArray[128], maskArray[128];

/* u3misc.c */
extern unsigned char Map[4096];
extern const char MonTypes[14], MonBegin[13];
/* u3spell.c */
extern char g835D, g835E, g835F;
extern short spellnum;
extern char MonsterVariants[];
/* u3auto.c */
extern unsigned char futureMonX[8], futureMonY[8];

/* ------------------------------------------------------------------ */
/* u3main.c */
int Ultima3_main(void);
void DrawOrganizeMenu(void);
void AttackCode(short whichMon);
void BombTrap(void);
void GetChest(short spell, short chnum);
void HandEquip(short chnum1, short chnum2, short item, short what2, short value);
void Ignite(void);
void JoinGold(short chnum);
void ModifyOrder(void);
void NegateTime(short mode, short chnum);
Boolean QuitSave(short mode);
void ReadyWeapon(short chnum, short weapon);
void CheckAllDead(void);
Boolean CheckAlive(short member);
void ShowChars(short force);
void Volume(void);
void WearArmour(short chnum, short armour);
void Yell(short mode);
void Stats(short mode, short chnum);
void What2(void);
void NotHere(void);
void NoGo(void);
void GoWhirlPool(void);
void InverseTiles(void);
void ShowWind(void);
void ScrollThings(void);
void AnimateTiles(void);
void TwiddleFlags(void);
void InverseChnum(short which);
void UnInverseChnum(short which);
void HPAdd(short member, short amount);
Boolean HPSubtract(short rosNum, short amount);
Boolean GetKeyMouse(short mode);
short WaitKeyMouse(void);
void IdleUntil(long endTime);
void DrawMapPause(void);
void InverseChar(short which);
unsigned short RandNum(unsigned short lowrnd, unsigned short highrnd);
void FullUpdate(void);
void IdleUpdate(void);
void ClearChar(short which);

/* u3misc.c */
void GetDirection(short mode);
void GetMiscStuff(short id);
void PutMiscStuff(void);
unsigned char ValidMonsterDir(short tile, short montype);
void ShowMonsterList(void);
short MonsterHere(short x, short y);
char GetHeading(short value);
short Absolute(short value);
short MapConstrain(short value);
void LoadUltimaMap(short resid);
void BlockExodus(void);
void SpawnMonster(void);
void SpawnUntilFull(void);
void MoveMonsters(void);
void AgeChars(void);
void DrawMoonGateStuff(void);
void AddExp(short chnum, short amount);
void SafeExodus(void);
void NoEffect(void);
void GetParty(void);
void PutParty(void);
void GetRoster(void);
void PutRoster(void);
void OpenRstr(void);
void GetSosaria(void);
void PutSosaria(void);
void PushSosaria(void);
void PullSosaria(void);
void ResetSosaria(void);
void GetDemoRsrc(void);
void OtherCommand(short yell);
Boolean StealDisarmFail(short rosNum);
void AddItem(short rosNum, short item, short amount);
void Shop(short shopNum, short chnum);
void Routine6E35(void);
void Routine6E6B(void);
void Shrine(short chnum);
Boolean AddGold(short rosNum, short gold, short overflow);
short GetXY(short x, short y);
void PutXY(short a, short x, short y);
unsigned char GetXYVal(int x, int y);
void PutXYVal(unsigned short value, unsigned short x, unsigned short y);
unsigned char GetXYTile(short x, short y);
void PutXYTile(short value, short x, short y);
void IncMoves(void);

/* u3text.c */
void UPrint(Str255 gString, short x, short y);
void UPrint2(Str255 gString, short y);
void UPrintNum(short number, short x, short y);
void UPrintNumPad(short number, short pad);
void UPrintChar(short ch, short x, short y);
void UPrintMessage(short msgNum);
void UPrintMessageRewrapped(short msgNum);
void UPrintWin(Str255 gString);
void UPrintWinEncode(Str255 gString);
void PrintSpell(short spell);
void PrintWeapon(short weapon);
void PrintWeaponList(short weapon);
void PrintArmour(short armour);
void PrintArmourList(short armour);
void PrintTile(short tile, short plural);
void PrintMonster(short which, short plural, short variant);
short UInputNum(short x, short y);
long UInputBigNum(short x, short y);
void UInputText(short x, short y, Str255 dest, short maxChar, short numOnly);
short GetChar(void);
short GetKey(void);
void UIncTx(void);
void UIncTy(void);
void CenterMessage(short which, short y);
void Message(short which, short x, short y);
short PixelsWideString(Str255 gString);
void UCenterAt(Str255 gString, short x, short y);
unsigned char StringLocation(Str255 source, Str255 search);
void RewrapString(Str255 str, short withCursor);
void ShowClickMessage(void);
void ClearUpdatePort(void);
void UTextScroll(void);
void WinText(short grey);
void SearchReplace(Str255 source, Str255 search, Str255 replace);
void DrawPrompt(void);
void Speak(short perNum, short shnum);
bool IsNewline(unsigned short ch);
char CursorKey(short usePenLoc);

/* u3gfx.c */
void DrawFramePiece(short which, short x, short y);
void DrawFramePieceScroll(short which, short x, short y);
void DrawTiles(void);
void DrawIntro(short shape, short offset);
void CheckInterrupted(void);
void DrawExodusPict(void);
void DrawMenu(void);
void DrawDemoScreen(void);
void DngPiece(short shape);
void HideMonsters(void);
void ShowMonsters(void);
void ClearBottom(void);
void DrawFrame(short which);
void FadeOnExodusUltima(void);
void WriteLordBritish(void);
void FightScene(void);
void DemoUpdate(short ptr);
void ClearScreen(void);
void DrawMap(unsigned short x, unsigned short y);
void DrawMiniMap(void);
void ClearTiles(void);
void ExodusLights(void);
void ScrollShape(short shape, short amount);
void SwapShape(unsigned short shape);
void DrawDemo(void);
void DrawMiniDng(short mode);
void MyInvertRect(Rect *rect);
void MyInvertFrame(Rect *rect);
void ImageDisplay(short which, short hidePause);
void ImageGoAway(void);
void DrawMasked(unsigned short shape, unsigned short x, unsigned short y);

/* u3spell.c */
Boolean Cast(short mode, short chnum);
void ProcessMagic(short chnum);
short EitherChoose(void);
short ClericChoose(void);
short WizardChoose(void);
void Incap(void);
void Spell(short chnum);
void Projectile(short chnum, short damage);
void BigDeath(short damage, short chnum);
void Necorp(void);
void Heal(short damage);
void Failed(void);
void DownLevel(void);
void UpLevel(void);
unsigned char CombatValidMove(short value);
unsigned char ValidMove(short value);
void GetScreen(short resid);
unsigned char ExodusCastle(void);
unsigned char CombatMonsterHere(short x, short y);
unsigned char CombatCharacterHere(short x, short y);
short Shoot(short x, short y);
void DamageMonster(short which, short damage, short chnum);
unsigned char GetXYDng(short x, short y);
void PutXYDng(unsigned short value, short x, short y);
short BackGround(short montype);
unsigned char HowMany(void);
void HandleMove(short chnum);
void Victory(void);
void Combat(void);
unsigned char DetermineShape(short type);
void CombatAttack(short chnum);
void Missed(void);
short FigureNewMonPosition(short mon);
void Poison(short chnum);
void ShowHit(short x, short y, unsigned short hitType, unsigned short tileUnder);

/* u3dngn.c */
void DungeonStart(short mode);
void DngInfo(void);
void DrawDungeon(void);
void GetDungeonGraphics(void);
void DisposeDungeonGraphics(void);

/* u3auto.c */
void AutoCombat(short chnum);

/* u3ui.c - replacements for the Mac dialogs */
void DoAutoHeal(void);
void RenderCharStats(short ch, const Rect *rect);
short MaxMana(short rosNum);
void InitMacro(void);
void AddMacro(short whut);
void DecMacro(void);
void DoStats(short chnum);
void DrawFancyRecord(short centered);
void OptionsMenu(void);
void DoSplashScreen(void);

/* u3save.c */
void save_capture_vdp(void);
void save_init(void);
Boolean save_game(short withMap);
void save_note_party(void);
Boolean save_load_sosaria(void);
extern Boolean gHaveSave;
extern Boolean gSosFromSave;

/* test builds: frames spent per phase, shown by '=' (see u3main.c) */
#ifdef PROF
#define PH_N 16
extern u16 phT, phSum[PH_N], phTurns, phOn;
#define PH_START() (phT = TickCount(), phOn = 1)
#define PH_STOP() (phOn = 0)
#define PH_END(i) do { if (phOn) { u16 _t = TickCount(); phSum[i] += _t - phT; phT = _t; if ((i) == 3) phTurns++; } } while (0)
#else
#define PH_START() ((void)0)
#define PH_STOP() ((void)0)
#define PH_END(i) ((void)0)
#endif

#endif
